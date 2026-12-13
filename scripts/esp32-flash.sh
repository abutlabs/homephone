#!/bin/sh
# Flash the merged firmware onto the DevKitC over its USB cable (the port marked UART or COM).
#   scripts/esp32-flash.sh [/dev/ttyUSB0 | /dev/cu.usbserial-XXXX]
# Needs esptool: pip install esptool. Or skip this script and use Espressif's web flasher
# (https://espressif.github.io/esptool-js/ in Chrome): file build/homephone-merged.bin, address 0x0.
# Pull the power link first: never the charger and the laptop's USB on the dev board at once.
set -e
cd "$(dirname "$0")/../phone-c/esp32/build"
PORT=${1:-$(ls /dev/ttyUSB* /dev/ttyACM* /dev/cu.usbserial* /dev/cu.usbmodem* /dev/cu.wchusbserial* 2>/dev/null | head -1)}
[ -n "$PORT" ] || { echo "no serial port found: is the board plugged in?" >&2; exit 1; }
python3 -m esptool --chip esp32s3 -p "$PORT" -b 460800 write_flash 0x0 homephone-merged.bin
echo "flashed. Watch it start: python3 -m serial.tools.miniterm $PORT 115200"
