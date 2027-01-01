/* Compile the actual browser and SELECT logic. Redirect paths to a synthetic
 * test card inside the private temporary directory created by lnr_d10.sh.
 * Never call retro_init, launch a core or access hardware. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
static unsigned file_ops;
static const char *card(const char *p) {
    ++file_ops;
    assert(p && *p && !strstr(p,".."));
    return *p=='/' ? p+1 : p;
}
#define fopen(p,m) fopen(card(p),m)
#define opendir(p) opendir(card(p))
#define access(p,m) access(card(p),m)
#define rename(p,q) rename(card(p),card(q))
#define unlink(p) unlink(card(p))
#define remove(p) remove(card(p))
#define mkdir(p,m) mkdir(card(p),m)
#define stat(p,s) stat(card(p),s)
static int no_shell(const char *command) { (void)command; return 0; }
#define system(command) no_shell(command)
#include "../frogui_libretro.c"
#include "../core_override.c"

static FrogButton key;
static const char *lang="es_ES";
const char *i18n_current_language(void) { return lang; }
const char *tr(const char *s) { return s; }
const RenderTheme *render_theme_current(void) {
    static const RenderTheme theme={.visible_rows=8,.row_height=32};
    return &theme;
}
/* The settings parser and writer use these in place of hardware, themes
 * and on-card translation data. Exercise the real key order and migration. */
const Theme themes[]={{.name="Test"}};
const int theme_count=1;
void theme_apply(int n) { assert(n==0); }
const char *theme_get_name(int n) { (void)n;return "Test"; }
int theme_profile_load(const char *n,ThemeProfile *p) { (void)n;(void)p;return 0; }
void render_theme_load(const char *n,const char *s) { (void)n;(void)s; }
int render_theme_asset_path(char *p,unsigned n,const char *r) { (void)p;(void)n;(void)r;return 0; }
int render_theme_font_size(void) { return 23; }
const char *render_theme_font_file(void) { return ""; }
void font_load_file(const char *s) { (void)s; }
void font_set_size(int n) { (void)n; }
void font_sync_language_fallback(void) {}
void banner_clear(void) {}
void banner_set_dim(int n) { (void)n; }
void lnr_view_release(void) {}
int cube_pmem_volume_read(void) { return -1; }
int i18n_init(const char *s) { (void)s;return 1; }
int i18n_language_count(void) { return 1; }
const char *i18n_language_code_at(int i) { (void)i;return lang; }
const char *tr_or(const char *name,const char *fallback) { (void)name;return fallback; }
bool input_is_pressed(FrogButton b) { return key==b; }
bool input_repeat(FrogButton b) { return key==b; }
bool input_was_pressed(FrogButton b) { return key==b; }
void lnr_art_relist(void) {}
static int fav_count;
static FavoriteGame favs[MAX_FAVORITES];
static RecentGame recent[MAX_RECENT_GAMES];
int favorites_get_count(void) { return fav_count; }
const FavoriteGame *favorites_get_list(void) { return favs; }
int recent_games_get_count(void) { return 1; }
const RecentGame *recent_games_get_list(void) { return recent; }
static void press(FrogButton b) { key=b; order_edit_input(); }

static void file(const char *path,const char *content) {
    FILE *f=fopen(path,"wb");
    assert(f && fputs(content,f)>=0 && !fclose(f));
}
static void setup(void) {
    assert(!setenv("TF_DEVICE","SF3500",1));
    unsetenv("FROGUI_ROMS_PATH");
    const char *dirs[]={"tmp","mnt",SDCARD_BASE,SETTINGS_DIR,CACHE_DIR,ROMS_PATH,
                        SDCARD_BASE "/cubegm",CORES_PATH,NULL};
    for (int i=0;dirs[i];++i) assert(!mkdir(dirs[i],0755));
    const char *mods[]={"qpsx","pcsx_rearmed","gambatte","gearboy","gpsp","mgba","tgbdual",
        "fbalpha2012_neogeo","fbalpha2012_cps1","fbalpha2012_cps2","fbalpha2012_cps3",
        "fbneo","mame2000","mame2003_plus","snes9x-Z","snes9x2005_plus","snes9x2002",
        "fceumm","nestopia","quicknes","geolith","handy","mednafen_lynx","frogui",
        "picodrive","genesis_plus_gx","gearsystem","aaa","zzz",NULL};
    for (int i=0;mods[i];++i) {
        char path[256];
        snprintf(path,sizeof path,CORES_PATH "/%s_libretro.so",mods[i]);
        file(path,"");
    }
    assert(!mkdir(CORES_PATH "/aaa_directory_libretro.so",0755));
    file(PCSX4ALL_BIN,"");
    file(CORES_PATH "/libemu_fba.so","");
    file(CORES_PATH "/libemu_fbalpha2012.so","");
}
static void expect_picker(const char *path,const char *first,const char *second) {
    char key[512];
    snprintf(key,sizeof key,"%s/%s",ROMS_PATH,path);
    picker_order_for(key,!strchr(path,'/'));
    assert(!core_choices[0].path);
    assert(!strcmp(core_choices[1].name,first));
    if(second) assert(!strcmp(core_choices[2].name,second));
    for (int i=1;i<core_choice_count;++i) {
        assert(!strstr(core_choices[i].name,"libemu"));
        assert(strcmp(core_choices[i].name,"frogui"));
        assert(strcmp(core_choices[i].name,"aaa_directory"));
        assert(core_choice_index_for_path(core_choices[i].path)==i);
        if(i>1) assert(core_choice_cmp(&core_choices[i-1],&core_choices[i])<=0);
    }
}
static void check_picker(void) {
    build_core_choices();
    expect_picker("PS/Disc 1/demo.cue","pcsx_rearmed","qpsx");
    assert(!strcmp(picker_label(0),"Por defecto (PCSX4ALL)"));
    assert(!strcmp(picker_label(1),"PCSX ReARMed (Libretro)"));
    lang="en_US";
    assert(!strcmp(picker_label(0),"Default (PCSX4ALL)"));
    expect_picker("psx","pcsx_rearmed","qpsx");
    expect_picker("ps1","pcsx_rearmed","qpsx");
    expect_picker("PlayStation","pcsx_rearmed","qpsx");
    assert(picker_standalone_ps);
    expect_picker("ps1r","pcsx_rearmed","qpsx");
    assert(!picker_standalone_ps);
    expect_picker("qpsx","pcsx_rearmed","qpsx");
    assert(!picker_standalone_ps);
    assert(!unlink(PCSX4ALL_BIN));
    expect_picker("PS","pcsx_rearmed","qpsx");
    assert(!picker_standalone_ps && !strcmp(picker_label(0),"Default (auto)"));
    strcpy(picker_manual,"manual.pdf");
    picker_rows_build();
    assert(picker_rows_buf[0].type==PR_MANUAL && picker_rows_buf[1].type==PR_CORE_HDR);
    assert(picker_rows_buf[2].core==0 && picker_rows_buf[3].core==1);
    expect_picker("cps1","fbalpha2012_cps1","fbneo");
    expect_picker("CPS-2","fbalpha2012_cps2","fbneo");
    expect_picker("cps3","fbalpha2012_cps3","fbneo");
    expect_picker("Neo Geo","fbalpha2012_neogeo","fbneo");
    expect_picker("geolith","geolith","fbalpha2012_neogeo");
    expect_picker("mame","mame2000","mame2003_plus");
    expect_picker("gba","gpsp","mgba");
    expect_picker("gbc","gambatte","gearboy");
    expect_picker("sfc","snes9x2005_plus","snes9x2002");
    expect_picker("fc","fceumm","quicknes");
    expect_picker("Lynx","handy","mednafen_lynx");
    expect_picker("md","picodrive","genesis_plus_gx");
    expect_picker("32x","picodrive","aaa");
    expect_picker("Other/Example.gba","gpsp","aaa");
    expect_picker("Other","aaa","fbalpha2012_cps1");
    assert(!strcmp(get_core_for_folder("PS1"),CORES_PATH "/pcsx_rearmed_libretro.so"));
    file(OVERRIDE_FILE,"rom|/cores/libemu_fba.so\r\nfolder|/cores/fbneo_libretro.so\n"
         "other|/cores/libemu_fbalpha2012.so\n");
    core_override_load();
    assert(!core_override_lookup("rom",NULL));
    assert(!core_override_lookup(NULL,"other"));
    assert(!strcmp(core_override_lookup("rom","folder"),"/cores/fbneo_libretro.so"));
    setenv("TF_DEVICE","SF3000",1);
    assert(!strcmp(core_override_lookup("rom","folder"),"/cores/libemu_fba.so"));
    setenv("TF_DEVICE","SF3500",1);
    core_override_set("rom",CORES_PATH "/pcsx_rearmed_libretro.so");
    core_override_load();
    assert(!strcmp(core_override_lookup("rom","folder"),CORES_PATH "/pcsx_rearmed_libretro.so"));
    core_override_set("rom",NULL);
    assert(!strcmp(core_override_lookup("rom","folder"),"/cores/fbneo_libretro.so"));
    assert(!unlink(D4_SESSION));
    core_override_load();
    assert(find("rom")==NULL && override_count==3);
    release_core_choices();
    lang="es_ES";
    puts("D10 SELECT: PS, aliases, families, manual, A-Z, legacy overrides OK");
}

static void check_order(void) {
    const char *names[]={"arcade","cps1","cps2","cps3","MAME","neogeo","a26","a5200","a78",
        "LINX","gg","ngpc","wswan","gb","gbc","gba","nds","sms","md","segacd","32x",
        "pce","pcesgx","fc","sfc","n64","c64","Otro","PSX","PSP"};
    int n=sizeof names/sizeof *names;
    for(int i=n-1;i>=0;--i) {
        char path[512];
        snprintf(path,sizeof path,"%s/%s",ROMS_PATH,names[i]);
        assert(!mkdir(path,0755));
        strcat(path,"/game.zip");
        file(path,"");
        if (i) assert(lnr_family(names[i-1])<lnr_family(names[i]));
    }
    assert(lnr_family("SG-1000")<lnr_family("Master System"));
    assert(lnr_family("Lynx")==lnr_family("lnx"));
    assert(lnr_family("sega")==lnr_family("md"));
    assert(lnr_family("gpgx")==lnr_family("Genesis"));
    assert(lnr_family("gbaf")==lnr_family("GBA"));
    assert(lnr_family("nesq")==lnr_family("FC"));
    assert(lnr_family("snesz")==lnr_family("sfc"));
    assert(lnr_family("m2k")==lnr_family("mame"));
    assert(lnr_family("PlayStation Portable")==lnr_family("PSP"));
    assert(lnr_family("ps1r")==lnr_family("PSX"));
    assert(!mkdir(ROMS_PATH_DEFAULT "/menu",0755));
    assert(!mkdir(ROMS_PATH_DEFAULT "/music",0755));
    settings_hide_empty=0;
    settings_file_cache=1;
    scan_directory(ROMS_PATH);
    assert(entry_count==n-1);
    file(CORES_PATH "/ppsspp_libretro.so","");
    for(int i=0;i<2;++i) {
        settings_friendly_names=i;
        scan_directory(ROMS_PATH);
        assert(entry_count==n);
        for(int j=0;j<n;++j) assert(!strcmp(entries[j].name,names[j]));
    }
    const char *order=lnr_order_file();
    file(order,"gba\nMissing\nPSX\narcade\n");
    scan_directory(ROMS_PATH);
    assert(!strcmp(entries[0].name,"gba") && !strcmp(entries[1].name,"PSX"));
    order_edit_open();
    assert(order_edit.path && order_edit.draft.count==n);
    press(FROG_BTN_A); press(FROG_BTN_RIGHT);
    assert(order_edit.held && order_edit.cursor==6 && !strcmp(order_edit.draft.names[6],"gba"));
    press(FROG_BTN_B);
    assert(!order_edit.path);
    order_edit_open();
    assert(!strcmp(order_edit.draft.names[0],"gba"));
    press(FROG_BTN_A); press(FROG_BTN_DOWN); press(FROG_BTN_A); press(FROG_BTN_START);
    assert(lnr_listing_dirty && !order_edit.path);
    LnrOrder check={0};
    assert(lnr_order_load(&check,order) && check.count==n+1);
    assert(!strcmp(check.names[0],"PSX") && !strcmp(check.names[1],"Missing") &&
           !strcmp(check.names[2],"gba"));
    lnr_order_free(&check);
    scan_directory(ROMS_PATH);
    assert(!strcmp(entries[0].name,"PSX") && !strcmp(entries[1].name,"gba"));
    order_edit_open();
    press(FROG_BTN_X);
    assert(order_edit.automatic && !strcmp(order_edit.draft.names[0],"arcade"));
    press(FROG_BTN_B);
    assert(!access(order,F_OK));
    order_edit_open();
    press(FROG_BTN_X); press(FROG_BTN_START);
    assert(access(order,F_OK)!=0);
    scan_directory(ROMS_PATH);
    for(int j=0;j<n;++j) assert(!strcmp(entries[j].name,names[j]));
    file(order,"gb\n../bad\n");
    assert(!lnr_order_load(&check,order) && !check.names);
    assert(!unlink(order));
    strcpy(g_roms_path,OTG_ROMS_PATH);
    assert(strcmp(order,lnr_order_file()));
    strcpy(g_roms_path,ROMS_PATH_DEFAULT);
    int rows[11];
    lnr_group=0;
    assert(lnr_rows(rows)==11 && rows[2]==ROW_SYSTEM_ORDER);
    lnr_group=3;
    assert(lnr_rows(rows)==7 && rows[4]==ROW_LNR_TURBO && rows[5]==ROW_LNR_INPUT);
    assert(!strcmp(lnr_setting_name(rows[5]),"Velocidad Sondeo"));
    setenv("TF_DEVICE","SF3000",1);
    assert(!settings_row_available(ROW_SYSTEM_ORDER) && !settings_row_available(ROW_LNR_INPUT));
    scan_directory(ROMS_PATH);
    assert(entry_count==n-1);
    setenv("TF_DEVICE","SF3500",1);
    free(entries); entries=NULL; entry_count=entry_capacity=0;
    puts("D10 browser: root/cache, aliases, PSP, order, cancel, save, reset, menus OK");
}
static int adc_calls, raw, power;
static int sample(int index) { ++adc_calls; return index ? power : raw; }
static void check_gauge(void) {
    int plug=-1;
    long long due;
    assert(frogui_battery_low(38) && !frogui_battery_low(39) && !frogui_battery_low(-1));
    assert(d10_gauge_filter((D6Gauge){0,39,0},38,0,60000)==38);
    assert(d10_gauge_filter((D6Gauge){0,38,0},40,0,60000)==38);
    assert(d10_gauge_filter((D6Gauge){0,36,0},48,0,60000)==40);
    assert(d10_gauge_filter((D6Gauge){0,36,0},48,1,60000)==48);
    assert(d10_gauge_filter((D6Gauge){0,36,0},48,0,180000)==48);
    raw=134;
    assert(d6_gauge_update(0,sample,&plug,&due)==39 && !plug && due==60000);
    raw=132;
    assert(d6_gauge_update(59999,sample,&plug,&due)==39 && adc_calls==2);
    assert(d6_gauge_update(60000,sample,&plug,&due)==38 && adc_calls==4);
    power=64;
    assert(d6_gauge_update(120000,sample,&plug,&due)==38 && plug);
    power=-1;
    assert(d6_gauge_update(180000,sample,&plug,&due)==38 && plug);
    uint16_t *pixels=calloc(SCREEN_WIDTH*SCREEN_HEIGHT,sizeof *pixels);
    assert(pixels);
    for(int mode=0;mode<2;++mode) for(int charge=0;charge<2;++charge) {
        settings_battery_color=mode;
        g_batt_charging=charge;
        for(int pct=38;pct<=39;++pct) {
            memset(pixels,0,SCREEN_WIDTH*SCREEN_HEIGHT*sizeof *pixels);
            render_battery_colors(pixels,pct,0,0x04ff);
            int red=0,white=0;
            for(int i=0;i<SCREEN_WIDTH*SCREEN_HEIGHT;++i) {
                red+=pixels[i]==0xf800;
                white+=pixels[i]==0xffff;
            }
            assert((red>0)==(pct==38) && (white>0)==(charge||pct==38));
        }
    }
    free(pixels);
    puts("D10 gauge: minute cache, charging, 38% boundary, red and symbols OK");
}

static void expect_saved_rtc(int seconds,int sf) {
    char text[8192],entry[64];
    assert(settings_write_config());
    FILE *f=fopen(SETTINGS_FILE,"rb");
    assert(f);
    size_t n=fread(text,1,sizeof text-1,f);
    assert(n<sizeof text-1 && !fclose(f));
    text[n]=0;
    snprintf(entry,sizeof entry,"rtc_bump_minutes=%d\n",seconds/60);
    assert(strstr(text,entry));
    if (sf) {
        snprintf(entry,sizeof entry,"rtc_bump_seconds=%d\n",seconds);
        assert(strstr(text,entry));
    } else assert(!strstr(text,"rtc_bump_seconds="));
    assert(strstr(text,lnr_input_classic?"lnr_input=classic\n":"lnr_input=fast\n"));
    settings_rtc_bump_seconds=-1;
    settings_load_file();
    assert(settings_rtc_bump_seconds==seconds);
}
static void check_beta5(void) {
    const struct { const char *config; int seconds; } cases[]={
        {"",5}, {"rtc_bump_minutes=0\n",5}, {"rtc_bump_minutes=1\r\n",60},
        {"rtc_bump_minutes=1440",86400}, {"rtc_bump_minutes=1441",5},
        {"rtc_bump_seconds=0\nrtc_bump_minutes=1\n",0},
        {"rtc_bump_minutes=1\nrtc_bump_seconds=0\n",0},
        {"rtc_bump_minutes=0\nrtc_bump_seconds=0\n",0},
        {"rtc_bump_seconds=14\nrtc_bump_minutes=20\n",10},
        {"rtc_bump_minutes=20\nrtc_bump_seconds=14\n",10},
        {"rtc_bump_seconds=3\n",0}, {"rtc_bump_seconds=86400\r\n",86400},
        {"rtc_bump_seconds=86401\n",5}, {"rtc_bump_seconds=86399\n",86395},
        {"rtc_bump_seconds=65\nrtc_bump_seconds=junk\n",65},
        {"rtc_bump_seconds=5x\nrtc_bump_minutes=2\n",120},
        {"rtc_bump_seconds=-5\nrtc_bump_minutes=2\n",120},
        {"rtc_bump_seconds=+5\nrtc_bump_minutes=2\n",120},
        {"rtc_bump_seconds=5.0\nrtc_bump_minutes=2\n",120},
        {"rtc_bump_seconds=5 \nrtc_bump_minutes=2\n",120},
        {"rtc_bump_seconds=\nrtc_bump_minutes=2\n",120},
        {"rtc_bump_seconds=999999999999999999999999999999999999999\nrtc_bump_minutes=2\n",120},
        {"rtc_bump_minutes=9999999999999999999999999999\n",5},
        {"rtc_bump_seconds=7\rjunk\nrtc_bump_minutes=2\n",120},
        {"rtc_bump_seconds=0003668\n",3665}
    };
    assert(!strcmp(LNR_RELEASE,"v1.0.0-rc.4"));
    settings_load_file();
    assert(settings_favorites_first && settings_rtc_bump_seconds==5 && !lnr_input_classic && !lnr_aspect);
    expect_saved_rtc(5,1);
    for(size_t i=0;i<sizeof cases/sizeof cases[0];++i) {
        file(SETTINGS_FILE,cases[i].config);
        settings_load_file();
        assert(settings_rtc_bump_seconds==cases[i].seconds);
        expect_saved_rtc(cases[i].seconds,1);
    }
    char long_line[512];
    snprintf(long_line,sizeof long_line,"rtc_bump_seconds=%0400dBAD\nrtc_bump_minutes=2\n",0);
    file(SETTINGS_FILE,long_line);
    settings_load_file();
    assert(settings_rtc_bump_seconds==120);
    const struct { int seconds; const char *value; } labels[]={
        {0,"0 s · Desactivado"},{5,"5 s"},{65,"1 min 05 s"},{3665,"01:01:05"},{86400,"24 h"}
    };
    char value[64];
    for(size_t i=0;i<sizeof labels/sizeof labels[0];++i) {
        settings_rtc_bump_seconds=labels[i].seconds;
        lnr_option_value(ROW_BUMP,value,sizeof value);
        assert(!strcmp(value,labels[i].value));
    }
    assert(settings_rows[ROW_BUMP].rmax==86400 && settings_rows[ROW_BUMP].rmin==0);
    key=FROG_BTN_LEFT; assert(rtc_bump_step()==5);
    key=FROG_BTN_X; assert(rtc_bump_step()==60);
    key=FROG_BTN_Y; assert(rtc_bump_step()==3600);
    file(SETTINGS_FILE,"lnr_input=classic\nlnr_aspect=16:9\nlnr_turbo=off\n");
    settings_load_file();
    assert(lnr_input_classic && lnr_aspect==2 && lnr_turbo==TURBO_OFF);
    assert(!strcmp(lnr_setting_name(ROW_LNR_INPUT),"Velocidad Sondeo"));
    lnr_option_value(ROW_LNR_INPUT,value,sizeof value);
    assert(!strcmp(value,"Clásica (Stock)"));
    assert(!strcmp(lnr_help_for(ROW_LNR_INPUT),"Sondeo estándar de TreeFrogUI (8 ms)"));
    assert(strstr(lnr_help_for(ROW_GAME_ASPECT),"PicoArch") && strstr(lnr_help_for(ROW_GAME_ASPECT),"16:9"));
    expect_saved_rtc(5,1);
    assert(lnr_input_classic && lnr_aspect==2 && lnr_turbo==TURBO_OFF);
    file(SETTINGS_FILE,"lnr_input=fast\nlnr_aspect=4:3\n");
    settings_load_file();
    assert(!lnr_input_classic && lnr_aspect==1);
    assert(!strcmp(lnr_input_label(),"Rápida (LNR)"));
    assert(!strcmp(lnr_help_for(ROW_LNR_INPUT),"Mejora tiempo de respuesta de los botones"));
    assert(strstr(lnr_help_for(ROW_GAME_ASPECT),"PicoArch") && strstr(lnr_help_for(ROW_GAME_ASPECT),"4:3"));
    file(SETTINGS_FILE,"lnr_input=unknown\n");
    settings_load_file();
    assert(!lnr_input_classic && !lnr_aspect);
    lnr_option_value(ROW_GAME_ASPECT,value,sizeof value);
    assert(!strcmp(value,"Núcleo"));
    lang="en_US";
    assert(!strcmp(lnr_setting_name(ROW_LNR_INPUT),"Polling rate"));
    assert(!strcmp(lnr_input_label(),"Fast (LNR)"));
    lnr_input_classic=1;
    assert(!strcmp(lnr_input_label(),"Classic (Stock)"));
    assert(strstr(lnr_help_for(ROW_LNR_INPUT),"8 ms"));
    setenv("TF_DEVICE","SF3000",1);
    file(SETTINGS_FILE,"rtc_bump_minutes=7\nrtc_bump_seconds=35\n");
    settings_load_file();
    assert(settings_rtc_bump_seconds==420 && rtc_bump_step()==300);
    lnr_option_value(ROW_BUMP,value,sizeof value);
    assert(!strcmp(value,"7 min"));
    expect_saved_rtc(420,0);
    file(SETTINGS_FILE,"rtc_bump_minutes=0\nrtc_bump_seconds=5\n");
    settings_load_file();
    assert(!settings_rtc_bump_seconds);
    expect_saved_rtc(0,0);
    puts("1.0 RC4 settings: RTC migration, bounds, round trips, labels, polling, aspect, legacy device OK");
}

#define TEST_DIR ROMS_PATH_DEFAULT "/catalog"
#define CATALOG TEST_DIR "/gamelist.xml"
static void check_large_catalog(void) {
    FILE *f=fopen(CATALOG,"wb");
    assert(f && fputs("<gameList>",f)>0);
    for (int i=9999;i>=0;i--)
        assert(fprintf(f,"<game id='%d'><path>./file%04d.zip</path><name>Game %04d &amp; "
                         "More</name><desc>Long description omitted from the index</desc></game>\n",i,i,i)>0);
    assert(fputs("</gameList>",f)>0 && !fclose(f));
    GmIndex g={0};
    for (int pass=1;pass<=2;pass++) {
        assert(gm_open(&g,ROMS_PATH,TEST_DIR,1,1)==pass);
        assert(g.count==10000 && g.pool.used<350000);
        assert(!strcmp(gm_lookup(&g,"file0000.zip"),"Game 0000 & More"));
        assert(!strcmp(gm_lookup(&g,"File9999.zip"),"Game 9999 & More"));
        assert(!gm_lookup(&g,"file9876.7z"));
        gm_free(&g);
    }
    f=fopen(CATALOG,"wb");
    assert(f && !fseek(f,GM_MAX_XML,SEEK_SET) && fputc('x',f)=='x' && !fclose(f));
    assert(!gm_open(&g,ROMS_PATH,TEST_DIR,1,1));
    assert(!g.pool.bytes && !g.offset && !g.count);
}
static void check_catalog(void) {
    file(SETTINGS_FILE,"favorites_first=off\n");
    settings_load_file();
    assert(!settings_favorites_first);
    file(SETTINGS_FILE,"file_cache=on\n");
    settings_load_file();
    assert(settings_favorites_first && settings_file_cache);
    assert(!mkdir(TEST_DIR,0755));
    assert(!mkdir(TEST_DIR "/sub",0755));
    file(TEST_DIR "/a.zip","");
    file(TEST_DIR "/b.zip","");
    file(TEST_DIR "/c.zip","");
    file(TEST_DIR "/d.zip","");
    file(TEST_DIR "/sub/a.zip","");
    file(CATALOG,"\xef\xbb\xbf<?xml version=\"1.0\"?><gameList>\n"
         "<!-- <game><path>./a.zip</path><name>hidden</name></game> -->"
         "<game id=\"3\"><name><![CDATA[  C <3 & Ñ  ]]></name><path>./c.zip</path></game>"
         "<game><path>./a.ZIP</path><name> A &amp; B &#x00F1; &#225; </name></game>"
         "<game><path>./a.zip</path><name>Duplicate</name></game>"
         "<game><path>b.zip</path><name>Mr. Do!</name><image>./fake.png</image></game>"
         "<game><path>.\\sub\\a.zip</path><name>Subfolder</name></game>"
         "<game><path>../d.zip</path><name>Traversal</name></game>"
         "<game><path>/d.zip</path><name>Absolute</name></game>"
         "<game><path>d.zip</path><name>&nope;</name></game>"
         "<game><path>d.zip</path><name>&#xD812;</name></game>"
         "<game><path>d.zip</path><name>\xc0\x80</name></game>"
         "<game><path>d.zip</path><name><b>D</b></name></game>"
         "<game><path>d.zip</path><name/></game>"
         "<game><path>no-rom.zip</path><name>Absent</name></game>"
         "</gameList>");
    strcpy(current_path,TEST_DIR);
    scan_directory(TEST_DIR);
    assert(entry_count==5 && entries[0].is_dir);
    assert(!strcmp(entry_label(entries+1),"A & B ñ á"));
    assert(!strcmp(entry_label(entries+2),"Mr. Do!"));
    assert(!strcmp(entry_label(entries+3),"C <3 & Ñ"));
    assert(!strcmp(entry_label(entries+4),"d.zip"));
    assert(!strcmp(entries[2].name,"b.zip"));
    GmIndex g={0};
    assert(gm_open(&g,ROMS_PATH,TEST_DIR,1,1)==2 && g.count==6);
    assert(!strcmp(gm_lookup(&g,"a.zip"),"A & B ñ á"));
    gm_free(&g);
    unsigned before=file_ops;
    for (int i=0;i<2000;++i) {
        char path[MAX_PATH_LEN];
        assert(!strcmp(entry_label(entries+2),"Mr. Do!"));
        assert(lnr_list_path(2,path,sizeof path) && !strcmp(path,TEST_DIR "/b.zip"));
    }
    assert(before==file_ops);
    selected_index=2;
    d6_move_star(1);
    assert(d6_pinned==1 && !strcmp(entries[0].name,"b.zip"));
    assert(selected_index==3 && !strcmp(entry_label(entries+selected_index),"C <3 & Ñ"));
    d6_move_star(1);
    assert(selected_index==4 && !strcmp(entries[selected_index].name,"d.zip"));
    d6_move_star(1);
    assert(selected_index==4 && !strcmp(entries[selected_index].name,"a.zip"));
    d6_move_star(1);
    assert(d6_pinned==4 && selected_index==0 && !strcmp(entries[0].name,"a.zip"));
    d6_move_star(0);
    assert(d6_pinned==3 && selected_index==4 && !strcmp(entries[4].name,"a.zip"));
    assert(before==file_ops);
    strcpy(favs[0].full_path,TEST_DIR "/b.zip");
    strcpy(favs[0].game_name,"b");
    fav_count=1;
    scan_directory(TEST_DIR);
    assert(d6_pinned==1 && !strcmp(entry_label(entries),"Mr. Do!"));
    selected_index=2;
    d6_move_star(1);
    assert(selected_index==3 && !strcmp(entries[3].name,"c.zip"));
    enter_favourites_view();
    assert(entry_count==1 && !strcmp(entry_label(entries),"Mr. Do!") && !strcmp(entries->name,"b"));
    viewing_favourites=false;
    fav_count=0;
    strcpy(recent[0].full_path,TEST_DIR "/c.zip");
    strcpy(recent[0].game_name,"c");
    enter_recents_view();
    assert(entry_count==1 && !strcmp(entry_label(entries),"C <3 & Ñ") && !strcmp(entries->name,"c"));
    viewing_recents=false;
    settings_favorites_first=0;
    scan_directory(TEST_DIR);
    selected_index=2;
    d6_move_star(1);
    assert(!d6_pinned && selected_index==3 && !strcmp(entries[2].name,"b.zip"));
    settings_favorites_first=1;
    scan_directory(TEST_DIR "/sub");
    assert(entry_count==1 && !strcmp(entry_label(entries),"Subfolder"));
    strcpy(search_scope,TEST_DIR);
    strcpy(search_query,"Mr.");
    run_search();
    assert(entry_count==1 && !strcmp(search_results[0].path,TEST_DIR "/b.zip"));
    assert(!strcmp(entry_label(entries),"Mr. Do!") && !strcmp(entries[0].name,"b.zip"));
    strcpy(search_query,"a.zip");
    run_search();
    assert(entry_count==2);
    d6_move_star(1);
    assert(selected_index==1);
    viewing_search=false;
    file(TEST_DIR "/sub/gamelist.xml","<gameList><game><path>a.zip</path><name>Local</name></game></gameList>");
    scan_directory(TEST_DIR "/sub");
    assert(!strcmp(entry_label(entries),"Local"));
    char cache[512];
    snprintf(cache,sizeof cache,CACHE_DIR "/gm-%08x.bin",
             (unsigned)gm_hash(2166136261u,CATALOG,strlen(CATALOG)));
    file(cache,"broken");
    assert(gm_open(&g,ROMS_PATH,TEST_DIR,1,1)==1);
    gm_free(&g);
    assert(gm_open(&g,ROMS_PATH,TEST_DIR,1,1)==2);
    gm_free(&g);
    file(CATALOG,"<gameList><game><path>a.zip</path><name>Other</name></game></gameList>");
    scan_directory(TEST_DIR);
    assert(!strcmp(entry_label(entries+1),"Other") && !entries[2].title);
    struct stat saved;
    assert(!stat(CATALOG,&saved));
    file(CATALOG,"<gameList><game><path>a.zip</path><name>Nuevo</name></game></gameList>");
    struct timespec times[2]={saved.st_atim,saved.st_mtim};
    assert(!utimensat(AT_FDCWD,card(CATALOG),times,0));
    scan_directory(TEST_DIR);
    assert(!strcmp(entry_label(entries+1),"Nuevo"));
    file(CATALOG,"<gameList><game><path>a.zip</path><name>Broken</name></game>");
    scan_directory(TEST_DIR);
    assert(!entries[1].title);
    file(CATALOG,"<!DOCTYPE x SYSTEM 'file:///ignored'><gameList><game><path>a.zip</path><name>X</name></game></gameList>");
    scan_directory(TEST_DIR);
    assert(!entries[1].title);
    check_large_catalog();
    cache_clear();
    assert(access(cache,F_OK)!=0);
    settings_file_cache=0;
    file(CATALOG,"<gameList><game><path>a.zip</path><name>No cache</name></game></gameList>");
    scan_directory(TEST_DIR);
    assert(!strcmp(entry_label(entries+1),"No cache") && access(cache,F_OK)!=0);
    assert(!unlink(CATALOG));
    scan_directory(TEST_DIR);
    assert(!entries[1].title && !strcmp(entry_label(entries+1),"a.zip"));
    free(entries); entries=NULL; entry_count=entry_capacity=0;
    free(search_results); search_results=NULL; search_results_count=search_results_cap=0;
    titles_clear();
    strcpy(current_path,ROMS_PATH);
    assert(!unlink(SETTINGS_FILE));
    puts("RC4 catalogue, persistent index, cache invalidation, no scroll I/O, search, favourites and recents OK");
}

int main(void) {
    setup();
    check_picker();
    check_order();
    check_catalog();
    check_gauge();
    check_beta5();
    return 0;
}
