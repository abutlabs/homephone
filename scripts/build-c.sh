#!/bin/sh
# Build the C phone on the Pi (or any Debian/Ubuntu machine) into build-c/homephone-c.
# The first build downloads and compiles libpeer and its libraries: about 15 minutes on a Pi 3.
set -e
cd "$(dirname "$0")/.."
if ! dpkg -s libasound2-dev cmake build-essential git >/dev/null 2>&1; then
  sudo apt-get update && sudo apt-get install -y build-essential cmake git libasound2-dev python3 python3-jsonschema python3-jinja2
fi
jobs=$(nproc); [ "$(free -m | awk '/Mem:/{print $2}')" -lt 1500 ] && jobs=2
cmake -S phone-c -B build-c -DCMAKE_BUILD_TYPE=Release -DHP_WITH_ALSA=ON
cmake --build build-c -j "$jobs"
build-c/test_core
echo "built: build-c/homephone-c   (try it: build-c/homephone-c --mock all -v)"
