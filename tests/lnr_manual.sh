#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
${CC:-cc} -I. -Wall -Wextra -Werror -std=c99 -x c -o "$tmp/probe" - <<'C'
#include <assert.h>
#include "lnr_manual.h"
static void check(const char *rom,const char *pdf) {
    char out[512]="stale";
    assert(lnr_game_manual("roms",rom,out,sizeof(out)) == (pdf!=NULL));
    assert(!strcmp(out,pdf?pdf:""));
    assert(!lnr_game_manual("roms",rom,out,5) && !out[0]);
}
int main(void) {
    check("roms/32x/BC Racers (USA).zip","roms/32x/media/manuals/BC Racers (USA).pdf");
    check("roms/ps1/A/Crash 1.1.PBP","roms/ps1/media/manuals/A/Crash 1.1.PDF");
    check("roms/ps1/A/Rally.chd","roms/ps1/media/manuals/Rally.pdf");
    check("roms/ps1/A/Test.bin","roms/ps1/A/media/manuals/Test.pdf");
    check("roms/pico8/Demo.p8.png","roms/pico8/media/manuals/Demo.pdf");
    check("roms/32x/BC Racers (USA).pdf", NULL);
    check("roms/32x/Empty.zip",NULL);
    check("roms/32x/Absent.zip",NULL);
    check("roms/32x/Dir.zip",NULL);
    check("roms/32x/../32x/BC Racers (USA).zip",NULL);
    check("roms2/32x/BC Racers (USA).zip",NULL);
    check("roms/32x",NULL);
    check("roms/32x/",NULL);
    check("roms/32x/.png",NULL);
    return 0;
}
C
cd "$tmp"
mkdir -p roms/32x/media/manuals/Dir.pdf roms/ps1/media/manuals/A roms/ps1/A/media/manuals roms/pico8/media/manuals
touch roms/32x/media/manuals/Empty.pdf
for p in '32x/media/manuals/BC Racers (USA).pdf' 'ps1/media/manuals/A/Crash 1.1.PDF' ps1/media/manuals/Rally.pdf ps1/A/media/manuals/Test.pdf pico8/media/manuals/Demo.pdf; do
    echo test >"roms/$p"
done
./probe
echo "PASS manual paths"
