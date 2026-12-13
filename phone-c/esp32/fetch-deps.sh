#!/bin/sh
# Fetches the two libraries the firmware builds from source, at pinned commits:
#   deps/libpeer  WebRTC (github.com/sepfy/libpeer, MIT)
#   deps/srtp     libsrtp packaged for ESP-IDF (github.com/sepfy/esp_ports, BSD)
# ESP-IDF itself provides mbedtls (DTLS) and cJSON.
set -e
cd "$(dirname "$0")"
mkdir -p deps
LIBPEER_TAG=5b849de378545c31d34759a145413846953e1366
SRTP_TAG=f39a4a2c70a4b7d09f9f852a58b5ea39b9c1182c
if [ ! -d deps/libpeer/.git ]; then
  git clone https://github.com/sepfy/libpeer deps/libpeer
fi
git -C deps/libpeer checkout -q $LIBPEER_TAG
# Only the submodules the ESP-IDF build reads (its CMake includes coreHTTP/coreMQTT).
git -C deps/libpeer submodule update --init --recursive third_party/coreHTTP third_party/coreMQTT
if [ ! -d deps/srtp/.git ]; then
  git clone https://github.com/sepfy/esp_ports deps/srtp
fi
git -C deps/srtp checkout -q $SRTP_TAG
git -C deps/srtp submodule update --init
echo "deps ready"
