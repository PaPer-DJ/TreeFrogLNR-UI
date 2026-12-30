#!/bin/sh
# Native smoke test. Use a fresh, empty temporary directory as the test card.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
"${CC:-cc}" ${CFLAGS:--O2} -I. -ffunction-sections -fdata-sections \
    tests/lnr_d10_test.c render.c ext_filter.c -Wl,--gc-sections -lm -o "$tmp/test"
cd "$tmp"
./test
