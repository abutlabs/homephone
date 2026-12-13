# homephone-c: the phone program in C.
#
#   cmake -S phone-c -B build-c && cmake --build build-c -j4
#   ./build-c/homephone-c --mock
#
# core/       the phone itself: state machine, line board logic, tones, G.711,
#             device key. Plain C, no OS calls, shared with the ESP32 port.
# posix/      Shared by Linux and the ESP32: the WebSocket client, WebRTC call
#             audio (libpeer), and the audio/line interfaces each platform
#             implements. BSD sockets and pthreads, which ESP-IDF also has.
# linux/      Raspberry Pi / laptop: ALSA sound, GPIO, the main loop.
# esp32/      ESP32-S3 firmware (ESP-IDF): I2S codec, GPIO, Wi-Fi.
# tests/      unit tests for core/ (ctest).
#
# WebRTC comes from libpeer (github.com/sepfy/libpeer, MIT), built here from a
# pinned commit together with its own dependencies (mbedtls, libsrtp, usrsctp,
# cJSON). The first build takes a few minutes; on a Pi 3 about 15.
cmake_minimum_required(VERSION 3.16)
project(homephone_c C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(LIBPEER_REPO "https://github.com/sepfy/libpeer.git" CACHE STRING "libpeer git URL")
set(LIBPEER_TAG "5b849de378545c31d34759a145413846953e1366" CACHE STRING "libpeer commit")
set(LIBPEER_SOURCE "" CACHE PATH "Use this libpeer checkout (with submodules) instead of cloning")
option(HP_WITH_ALSA "Real sound cards through ALSA" ON)
option(HP_BUILD_PHONE "Build the phone program (needs libpeer)" ON)

# ---- core (no dependencies beyond cJSON) ------------------------------------
add_library(monocypher STATIC
  third_party/monocypher/monocypher.c
  third_party/monocypher/monocypher-ed25519.c)
target_include_directories(monocypher PUBLIC third_party/monocypher)

set(CORE_SRCS core/hp_g711.c core/hp_tones.c core/hp_line.c core/hp_ident.c core/hp_phone.c)

include(ExternalProject)
set(PEER_BUILD ${CMAKE_BINARY_DIR}/libpeer)
set(PEER_DIST ${PEER_BUILD}/dist)

if(HP_BUILD_PHONE)
  if(LIBPEER_SOURCE)
    set(PEER_SRC_ARGS SOURCE_DIR ${LIBPEER_SOURCE})
    set(PEER_SRC_DIR ${LIBPEER_SOURCE})
  else()
    set(PEER_SRC_DIR ${CMAKE_BINARY_DIR}/libpeer-src)
    set(PEER_SRC_ARGS
      SOURCE_DIR ${PEER_SRC_DIR}
      GIT_REPOSITORY ${LIBPEER_REPO}
      GIT_TAG ${LIBPEER_TAG}
      GIT_SUBMODULES_RECURSE ON
      GIT_SHALLOW OFF)
  endif()
  set(PEER_LIBS
    ${PEER_BUILD}/src/libpeer.a
    ${PEER_DIST}/lib/libsrtp2.a
    ${PEER_DIST}/lib/libusrsctp.a
    ${PEER_DIST}/lib/libmbedtls.a
    ${PEER_DIST}/lib/libmbedx509.a
    ${PEER_DIST}/lib/libtfpsacrypto.a
    ${PEER_DIST}/lib/libcjson.a)
  ExternalProject_Add(libpeer
    ${PEER_SRC_ARGS}
    BINARY_DIR ${PEER_BUILD}
    # ECDSA P-256 DTLS certificate (made once per call) instead of RSA-1024:
    # quicker to make, and the same setting as the ESP32 build.
    CMAKE_ARGS -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF -DCMAKE_C_FLAGS=-DCONFIG_DTLS_USE_ECDSA=1
    BUILD_COMMAND ${CMAKE_COMMAND} --build ${PEER_BUILD} --target peer
    INSTALL_COMMAND ""
    BUILD_BYPRODUCTS ${PEER_LIBS})
  set(CJSON_INCLUDE ${PEER_DIST}/include/cjson)
else()
  find_path(CJSON_INCLUDE cJSON.h PATH_SUFFIXES cjson REQUIRED)
  find_library(CJSON_LIB cjson REQUIRED)
endif()

# ---- unit tests (core only) -------------------------------------------------
enable_testing()
add_executable(test_core tests/test_core.c ${CORE_SRCS})
target_include_directories(test_core PRIVATE core)
target_link_libraries(test_core PRIVATE monocypher m)
if(HP_BUILD_PHONE)
  add_dependencies(test_core libpeer)
  target_include_directories(test_core PRIVATE ${CJSON_INCLUDE})
  target_link_libraries(test_core PRIVATE ${PEER_DIST}/lib/libcjson.a)
else()
  target_include_directories(test_core PRIVATE ${CJSON_INCLUDE})
  target_link_libraries(test_core PRIVATE ${CJSON_LIB})
endif()
add_test(NAME core COMMAND test_core)

# ---- the phone program for Linux ---------------------------------------------
if(HP_BUILD_PHONE)
  find_package(Threads REQUIRED)
  add_executable(homephone-c
    ${CORE_SRCS}
    linux/main.c linux/events.c linux/audio.c linux/line.c posix/ws.c posix/media.c posix/audio_common.c)
  add_dependencies(homephone-c libpeer)
  target_compile_definitions(homephone-c PRIVATE _GNU_SOURCE)
  target_compile_options(homephone-c PRIVATE -Wall -Wextra)
  target_include_directories(homephone-c PRIVATE core linux posix ${PEER_SRC_DIR}/src ${CJSON_INCLUDE})
  target_link_libraries(homephone-c PRIVATE monocypher ${PEER_LIBS} Threads::Threads m)
  if(HP_WITH_ALSA)
    find_package(ALSA REQUIRED)
    target_compile_definitions(homephone-c PRIVATE HP_HAVE_ALSA)
    target_link_libraries(homephone-c PRIVATE ALSA::ALSA)
  endif()
  install(TARGETS homephone-c RUNTIME DESTINATION bin)
endif()
