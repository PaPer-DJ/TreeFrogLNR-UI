#ifndef LNR_SYSTEMS_H
#define LNR_SYSTEMS_H
#include <string.h>
#include <strings.h>

/* Display order. Keep the actual directory as the key for overrides,
 * artwork, saves and manual order. Core hints never launch a game. */
typedef struct {
    const char *folder, *aliases, *cores;
} LnrSystem;
#define LNR_CPS "fbneo|fbalpha2012|fbalpha|mame2003_plus|mame2003|mame"
#define LNR_SEGA "picodrive|genesis_plus_gx|genesis_plus_gx_wide"
static const LnrSystem lnr_systems[] = {
    {"arcade","arcades|fba|fbneo|fbalpha|fbalpha2012","fbneo|fbalpha2012|fbalpha|mame2003_plus|mame2003|mame2000|mame|fbalpha2012_cps1|fbalpha2012_cps2|fbalpha2012_cps3|fbalpha2012_neogeo"},
    {"cps1","cps|cpsi|capcomcps1","fbalpha2012_cps1|" LNR_CPS "|mame2000"},
    {"cps2","cpsii|capcomcps2","fbalpha2012_cps2|" LNR_CPS},
    {"cps3","cpsiii|capcomcps3","fbalpha2012_cps3|fbneo|fbalpha2012|fbalpha|mame"},
    {"m2k","mame|mame2000|mame2003|mame2003plus|mameplus","mame2000|mame2003_plus|mame2003|mame|fbneo|fbalpha2012"},
    {"neogeo","ng|ngm|aes|mvs|neogeoaes|neogeomvs|geolith","fbalpha2012_neogeo|fbneo|geolith|fbalpha2012|fbalpha|mame2003_plus|mame2000"},
    {"neocd","neogeocd|ngcd","neocd|fbneo"},
    {"a26","a2600|atari|atari2600|2600","stella2014|stella"},
    {"a5200","a52|atari5200|5200","a5200|atari800"},
    {"a78","a7800|atari7800|7800","prosystem"},
    {"a800","atari800|atari8bit","atari800"},
    {"atarist","ast","castaway|hatari"},
    {"jaguar","atarijaguar","virtualjaguar"},
    /* Handhelds. */
    {"lnx","lynx|linx|lyx|atarilynx|atarilinx","handy|mednafen_lynx"},
    {"gg","gamegear|segagamegear","gearsystem|genesis_plus_gx|genesis_plus_gx_wide"},
    {"ngpc","ngp|ngc|neogeopocket|neogeopocketcolor","race|mednafen_ngp"},
    {"wswan","ws|wsc|wswanc|wonderswan|wonderswancolor","mednafen_wswan"},
    {"wsv","sv|supervision|watara","potator"},
    {"gw","gameandwatch|gamewatch","gw"},
    {"pokem","pokemini|pokemonmini","pokemini"},
    {"gb","gbgb|gbb|dblcherrygb|gameboy|nintendogameboy|dmg","gambatte|gearboy|tgbdual|sameboy|mgba"},
    {"gbc","gameboycolor|gameboycolour|nintendogameboycolor","gambatte|gearboy|tgbdual|sameboy|mgba"},
    {"gba","gbac|gbav|gbaf|mgba|gameboyadvance|nintendogameboyadvance","gpsp|gpsp_multicore|mgba|vba_next|vbam"},
    {"nds","ds|nintendods","desmume|melonds|desmume2015"},
    {"pokket","pocketstation","pokket"},
    {"arduboy","arduous","ardens|arduous"},
    {"j2me","java","j2me"},
    /* Sega, NEC and Nintendo home consoles (oldest to newest). */
    {"sg1000","segasg1000","gearsystem|genesis_plus_gx"},
    {"sms","mastersystem|segamastersystem|markiii",LNR_SEGA "|gearsystem"},
    {"md","sega|gpgx|gen|genesis|megadrive|segamd|segamegadrive|segagenesis",LNR_SEGA},
    {"segacd","scd|megacd|mcd|segamegacd","genesis_plus_gx|picodrive"},
    {"32x","s32x|sega32x|md32x|genesis32x","picodrive"},
    {"saturn","segasaturn","yabause|yabasanshiro|mednafen_saturn"},
    {"dreamcast","dc|segadreamcast","flycast"},
    {"pce","pcengine|tg16|turbografx|turbografx16","mednafen_pce_fast|mednafen_pce|mednafen_supergrafx"},
    {"pcecd","pcenginecd|tgcd|turbografxcd","mednafen_pce_fast|mednafen_pce|mednafen_supergrafx"},
    {"pcesgx","sgx|supergrafx","mednafen_supergrafx"},
    {"pcfx","","mednafen_pcfx"},
    {"nes","fc|nesq|nest|famicom|nintendo|nintendoentertainmentsystem","quicknes|fceumm|nestopia|mesen"},
    {"fds","famicomdisksystem","fceumm|nestopia|mesen"},
    {"snes","sfc|snes02|snesz|zsnes|superfamicom|supernintendo|supernes","snes9x2005_plus|snes9x2005|snes9x2002|snes9x-Z|snes9x2010|snes9x|bsnes"},
    {"vb","vboy|virtualboy","red-viper-mipsel|mednafen_vb"},
    {"n64","nintendo64","mupen64plus_next|mupen64plus|parallel_n64"},
    {"fcf","channelf","freechaf"},
    {"o2em","odyssey2","o2em"},
    {"int","intv|intellivision","freeintv"},
    {"col","coleco|colecovision","gearcoleco|bluemsx"},
    {"vec","vectrex","vecx"},
    {"amstrad","amstradb|cpc|amstradcpc","cap32|crocods"},
    {"vic20","","vice_xvic"},
    {"c64","c64v|c64sc|c64f|c64fc|commodore64","frodo|vice_x64|vice_x64sc"},
    {"amiga","amiga500","uae|puae"},
    {"msx","msx2","bluemsx|fmsx"},
    {"pc8800","pc88","quasi88"},
    {"xmil","x68000","x68k|px68k"},
    {"zx81","","81"},
    {"spec","zx|zxspectrum","fuse"},
    {"thom","thomson","theodore"},
    {"pico286","dos|msdos","dosbox_pure|dosbox_svn|dosbox"},
    {"pico8","picante8|fake08|retro8","picante8|fake08|retro8"},
    {"prboom","doom","prboom"},
    {"ports","",""},
    /* New or custom folders follow in alphabetical order before PS/PSP. */
    {"","",""},
    {"psx","ps|ps1|psone|ps1r|qpsx|playstation|playstation1|sonyplaystation","pcsx_rearmed|qpsx|swanstation|mednafen_psx|mednafen_psx_hw"},
    {"psp","playstationportable|sonypsp","ppsspp"}
};
#undef LNR_SEGA
#undef LNR_CPS
enum {
    LNR_MISC = (sizeof lnr_systems / sizeof lnr_systems[0])-3,
    LNR_PLAYSTATION, LNR_PSP
};

/* Whole-token matching keeps GB, GBC, GBA and CPS1/2/3 separate. */
static inline int lnr_token(const char *list, const char *name) {
    size_t n = strlen(name);
    int index = 1;
    while (*list) {
        const char *next = strchr(list,'|');
        size_t len = next ? (size_t)(next-list) : strlen(list);
        if (len == n && !strncasecmp(list,name,n)) return index;
        if (!next) break;
        list=next+1;
        ++index;
    }
    return 0;
}
static inline int lnr_family(const char *folder) {
    char key[64];
    size_t n=0;
    if (!folder) return LNR_MISC;
    while (*folder) {
        char c=*folder++;
        if (c=='-' || c=='_' || c==' ' || c=='.') continue;
        if (n==sizeof key-1) return LNR_MISC;
        key[n++]=c;
    }
    if (!n) return LNR_MISC;
    key[n]=0;
    for (int i=0; i<(int)(sizeof lnr_systems / sizeof lnr_systems[0]); ++i)
        if (!strcasecmp(key,lnr_systems[i].folder) || lnr_token(lnr_systems[i].aliases,key)) return i;
    return LNR_MISC;
}
static inline int lnr_core_rank(int family, const char *name, int mapped) {
    /* PS1 always offers ReARMed first, including qpsx and ps1r folders. */
    int pos=lnr_token(lnr_systems[family].cores,name);
    if (family==LNR_PLAYSTATION && pos==1) return 0;
    if (mapped) return 1;
    return pos ? 1+pos : 100;
}
#endif
