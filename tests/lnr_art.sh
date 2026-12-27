#!/bin/sh
# From the UI repository: sh tests/lnr_art.sh
# Optional: CC=clang CFLAGS="-O1 -g -fsanitize=address,undefined"
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
"${CC:-cc}" ${CFLAGS:--O2} -I. -ffunction-sections -fdata-sections \
  tests/lnr_art_test.c render.c -Wl,--gc-sections -Wl,--wrap=access \
  -Wl,--wrap=stat -lm -o "$tmp/test"
cd "$tmp"
./test
