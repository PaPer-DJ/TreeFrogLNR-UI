#!/bin/sh
# Exercise the real pack scanner and the pause-menu settings reader.
# All card paths redirect to a fresh temporary directory.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp/mnt/sdcard/frogui/lang/lnr"
cp -R lang/builtin "$tmp/mnt/sdcard/frogui/lang/"
cp lang/builtin/es_ES.json "$tmp/mnt/sdcard/frogui/lang/lnr/"
"${CC:-cc}" ${CFLAGS:--O2} -I. tests/lnr_language_test.c -o "$tmp/language"
cd "$tmp"
./language
