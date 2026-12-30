#!/bin/sh
# Copies a firmware to the DK61 (macOS). Starts the bootloader over MIDI, so no buttons have to be pressed.
#   ./flash.sh              build/dk61.uf2
#   ./flash.sh file.uf2     any other file
# Install once: brew install gbevin/tools/sendmidi
set -e

file=${1:-$(dirname "$0")/build/dk61.uf2}
drive=${DK61_DRIVE:-/Volumes/RPI-RP2}
[ -f "$file" ] || { echo "$file does not exist."; exit 1; }

# IDEs do not know where Homebrew puts its programs
PATH="$PATH:/opt/homebrew/bin:/usr/local/bin"

if [ ! -d "$drive" ]; then
  if command -v sendmidi >/dev/null; then
    # The command from docs/protocol.md: 05 "BOOT"
    sendmidi dev "DK61" hex syx 7D 44 4B 05 42 4F 4F 54 || true
  else
    echo "sendmidi is missing. Install it with: brew install gbevin/tools/sendmidi"
  fi
fi

seconds=0
while [ ! -f "$drive/INFO_UF2.TXT" ]; do
  [ $seconds -eq 5 ] && echo "Still waiting. Hold SHIFT and press MANUAL, or hold SHIFT while plugging in."
  [ $seconds -ge 60 ] && { echo "The drive $drive did not appear."; exit 1; }
  sleep 1
  seconds=$((seconds + 1))
done

# The device restarts as soon as it has everything. The drive disappears then, which cp may report as an error.
cp -X "$file" "$drive/" 2>/dev/null || true
seconds=0
while [ -d "$drive" ]; do
  [ $seconds -ge 15 ] && { echo "The firmware was not accepted."; exit 1; }
  sleep 1
  seconds=$((seconds + 1))
done
echo "Done, the DK61 is running $(basename "$file")."
