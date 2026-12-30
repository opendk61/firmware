#!/bin/sh
# Runs on the computer, without the device.
set -e
cd "$(dirname "$0")"

# A folder is what you delete together. So each one may only include what is listed here;
# only the files directly in src/ may include everything.
allow() {  # folder, allowed include prefixes
  bad=$(grep -rnE '#include "[^"]*/' "../src/$1" | grep -vE "#include \"($2)" || true)
  [ -z "$bad" ] || { echo "$bad"; echo "$1/ must not include this."; exit 1; }
}
allow global 'global/|hardware/|pico/'
allow device 'device/|global/|hardware/|pico/'
allow midi 'usb/|din/|global/|hardware/|pico/'
allow panel_filter 'device/panel/types\.h'
allow app 'app/|device/|panel_filter/|midi/|global/'
for folder in ../src/*/; do
  grep -q "^allow $(basename "$folder") " run.sh || { echo "Add a rule for $folder to test/run.sh"; exit 1; }
done

mkdir -p ../build-test
S=../src
c++ -std=c++20 -Wall -Wextra -I$S test.cpp $S/device/keyboard/logic.cpp $S/device/keyboard/velocity.cpp $S/panel_filter/panel_filter.cpp \
  $S/midi/message.cpp -o ../build-test/test
../build-test/test
