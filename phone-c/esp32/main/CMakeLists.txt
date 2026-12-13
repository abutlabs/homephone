set(PHONE ${CMAKE_CURRENT_LIST_DIR}/../..)
idf_component_register(
  SRCS
    app_main.c audio_esp.c line_esp.c events_esp.c es8388.c
    ${PHONE}/core/hp_g711.c ${PHONE}/core/hp_tones.c ${PHONE}/core/hp_line.c
    ${PHONE}/core/hp_ident.c ${PHONE}/core/hp_phone.c
    ${PHONE}/posix/ws.c ${PHONE}/posix/media.c ${PHONE}/posix/audio_common.c
    ${PHONE}/third_party/monocypher/monocypher.c
    ${PHONE}/third_party/monocypher/monocypher-ed25519.c
  INCLUDE_DIRS . ${PHONE}/core ${PHONE}/posix ${PHONE}/third_party/monocypher
  REQUIRES libpeer json nvs_flash esp_wifi esp_netif esp_event esp_timer pthread
           esp_driver_i2s esp_driver_i2c esp_driver_gpio
)

if(CONFIG_HP_SELFTEST)
  target_sources(${COMPONENT_LIB} PRIVATE ${PHONE}/tests/test_core.c)
  set_source_files_properties(${PHONE}/tests/test_core.c PROPERTIES COMPILE_DEFINITIONS "main=hp_test_core_main")
endif()
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Wno-unused-parameter)
