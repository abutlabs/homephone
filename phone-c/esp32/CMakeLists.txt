# ESP32-S3 firmware for the phone (ESP-IDF 5.5).
#
#   ./fetch-deps.sh                 # libpeer + libsrtp, pinned, into deps/
#   idf.py set-target esp32s3
#   idf.py menuconfig               # Homephone: Wi-Fi, server, pins
#   idf.py build flash monitor
#
# The phone logic is the same core/ as the Raspberry Pi build; this folder
# only adds the ESP32 side: Wi-Fi, the I2S codec, GPIO and the main task.
cmake_minimum_required(VERSION 3.16)
set(EXTRA_COMPONENT_DIRS ${CMAKE_CURRENT_LIST_DIR}/deps)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# The packaged libsrtp passes uint32_t* where it declares unsigned int*. Both
# are 32 bits on the ESP32 (uint32_t is "unsigned long" there), so it is
# harmless, but GCC 14 makes it an error.
idf_build_set_property(COMPILE_OPTIONS "-Wno-error=incompatible-pointer-types" APPEND)
# DTLS certificate: ECDSA P-256 instead of libpeer's default RSA-1024, whose key
# generation (once per call) would take seconds on a microcontroller.
idf_build_set_property(COMPILE_OPTIONS "-DCONFIG_DTLS_USE_ECDSA=1" APPEND)
# libpeer has a switch without a default case (a warning ESP-IDF treats as an error).
idf_build_set_property(COMPILE_OPTIONS "-Wno-error=switch" APPEND)
project(homephone)
