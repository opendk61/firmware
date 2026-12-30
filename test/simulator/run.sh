#!/bin/sh
# Runs the real firmware on a simulated chip, presses buttons and checks what comes out.
# Needs the ARM compiler and Node. The first run also needs the internet.
set -e
cd "$(dirname "$0")"
cmake -S ../.. -B ../../build-simulator -DDK61_SINGLE_CORE=ON >/dev/null
cmake --build ../../build-simulator -j 2 >/dev/null
[ -d node_modules ] || npm ci --silent
# The boot ROM of the chip has its own license, so it is not part of this repository
if [ ! -f bootrom.mjs ]; then
  curl -fsSL -o bootrom.tmp https://raw.githubusercontent.com/wokwi/rp2040js/v1.4.4/demo/bootrom.ts
  echo "99f8a1f813ce3aa9415884de3fb6c5b962d3c6fa0394b05413ad3c7b3c39ec62  bootrom.tmp" | shasum -a 256 -c - >/dev/null
  mv bootrom.tmp bootrom.mjs
fi
node --test firmware.test.mjs
