#!/bin/sh
# Build the ESP32-S3 firmware in Docker (Espressif's ESP-IDF image): nothing to install but Docker.
#   WIFI_SSID=MyWifi WIFI_PASSWORD=secret SERVER=ws://192.168.1.20:8080/ws scripts/esp32-build.sh
# Optional: PHONE_NAME, HOUSEHOLD (default home), CALL (default laptop),
#   CODEC_INPUT=lin2 if the mic plug's sound doesn't arrive (the codec's other input pins).
# Output: phone-c/esp32/build/homephone-merged.bin, one file to flash at address 0x0
# (scripts/esp32-flash.sh, or Espressif's web flasher in Chrome).
# Your Wi-Fi password goes into phone-c/esp32/sdkconfig.local and the firmware, never into git.
set -e
cd "$(dirname "$0")/../phone-c"
: "${WIFI_SSID:?set WIFI_SSID}" "${SERVER:?set SERVER, e.g. ws://192.168.1.20:8080/ws (your laptop's address)}"
IMAGE=${IDF_IMAGE:-espressif/idf:v5.5.1}
q() { printf '%s' "$1" | sed 's/\\/\\\\/g; s/"/\\"/g'; }
umask 077
cat > esp32/sdkconfig.local <<CFG
CONFIG_HP_WIFI_SSID="$(q "$WIFI_SSID")"
CONFIG_HP_WIFI_PASSWORD="$(q "${WIFI_PASSWORD:-}")"
CONFIG_HP_SERVER="$(q "$SERVER")"
CONFIG_HP_PHONE_NAME="$(q "${PHONE_NAME:-ESP32 phone}")"
CONFIG_HP_HOUSEHOLD="$(q "${HOUSEHOLD:-home}")"
CONFIG_HP_DEFAULT_CALL="$(q "${CALL:-laptop}")"
CFG
[ "${CODEC_INPUT:-}" = lin2 ] && echo "CONFIG_HP_CODEC_INPUT_LIN2=y" >> esp32/sdkconfig.local
[ -d esp32/deps/libpeer ] || sh esp32/fetch-deps.sh
rm -f esp32/sdkconfig
docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -e IDF_COMPONENT_MANAGER=0 \
  -v "$PWD":/p -w /p/esp32 "$IMAGE" sh -c \
  'idf.py -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.local" set-target esp32s3 build &&
   idf.py merge-bin -o homephone-merged.bin'
rm -f esp32/sdkconfig
ls -l esp32/build/homephone.bin esp32/build/homephone-merged.bin
