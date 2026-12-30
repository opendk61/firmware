#!/bin/sh
# Checks format (clang-format) and code (clang-tidy).
#   ./lint.sh         only check
#   ./lint.sh --fix   format and apply automatic fixes
#   ./lint.sh --format-only [--fix]
# Install once: brew install llvm
set -e
cd "$(dirname "$0")"

fix= tidy=1
for arg; do
  case $arg in
    --fix) fix=1 ;;
    --format-only) tidy= ;;
    *) echo "Unknown option: $arg"; exit 2 ;;
  esac
done

# Homebrew does not put LLVM on the PATH
for dir in /opt/homebrew/opt/llvm/bin /usr/local/opt/llvm/bin; do [ -d "$dir" ] && PATH="$PATH:$dir"; done
need() { command -v "$1" >/dev/null || { echo "$1 is missing. $2"; exit 1; }; }

files=$(find src test -name node_modules -prune -o \( -name '*.cpp' -o -name '*.h' -o -name '*.c' \) -print)
need clang-format "Install it with: brew install llvm"
if [ -n "$fix" ]; then clang-format -i $files; else clang-format --dry-run --Werror $files; fi
echo "Format OK."
[ -n "$tidy" ] || exit 0

# clang-tidy needs to know how every file is compiled. The Pico build writes that down.
need clang-tidy "Install it with: brew install llvm"
need arm-none-eabi-g++ "Install it with: brew install --cask gcc-arm-embedded"
cmake -S . -B build >/dev/null

# It parses with clang instead of the ARM GCC, so hand it GCC's own header folders.
includes=$(arm-none-eabi-g++ -mcpu=cortex-m0plus -mthumb -xc++ -E -v /dev/null 2>&1 |
  sed -n '/^#include </,/^End/s/^ \(.*\)/--extra-arg=-isystem\1/p')
# The header filter keeps it away from the Pico SDK.
clang-tidy -p build --quiet --header-filter="^$(pwd)/src/" ${fix:+--fix} --extra-arg=--target=arm-none-eabi --extra-arg=-Wno-unknown-warning-option \
  $includes $(find src -name '*.cpp') 2>build/clang-tidy.log || { grep -v ' generated\.$' build/clang-tidy.log; exit 1; }
echo "Code OK."
