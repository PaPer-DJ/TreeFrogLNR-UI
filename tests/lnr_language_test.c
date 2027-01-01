#include <assert.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define CARD(p) ((p)[0]=='/' ? (p)+1 : (p))
#define fopen(path,mode) fopen(CARD(path),mode)
#define opendir(path) opendir(CARD(path))
#include "../common/i18n.c"

#define ROOT "mnt/sdcard/frogui/"
#define STOCK ROOT "lang/builtin/"
#define ES ROOT "lang/lnr/es_ES.json"
static void put(const char *name, const char *content) {
    FILE *f=fopen(name,"wb");
    assert(f && fputs(content,f)>=0 && !fclose(f));
}
static void from_settings(const char *language,const char *resume) {
    assert(i18n_init_from_settings());
    assert(!strcmp(i18n_current_language(),language));
    assert(!strcmp(tr("pico.menu.resume"),resume));
}
int main(void) {
    const int n=i18n_scan_languages();
    assert(n>=2);
    assert(!strcmp(i18n_language_code_at(0),"en_US"));
    assert(!strcmp(i18n_language_code_at(1),"es_ES"));
    for (int i=0;i<n;++i) {
        assert(i18n_init(i18n_language_code_at(i)));
        for(int j=0;j<i;++j)
            assert(strcasecmp(i18n_language_code_at(i),i18n_language_code_at(j)));
    }
    assert(!setenv("TF_DEVICE","SF3500",1));
    from_settings("es_ES","Reanudar partida");
    put(ROOT "settings.txt","style=vertical\r\n");
    from_settings("es_ES","Reanudar partida");
    assert(!setenv("TF_DEVICE","GB350",1));
    from_settings("en_US","Resume game");
    assert(!setenv("TF_DEVICE","SF3500",1));
    put(ROOT "settings.txt","\xef\xbb\xbf" "language=en_US\r\n");
    from_settings("en_US","Resume game");
    put(ROOT "settings.txt","language=en_US\r\nlanguage=es_ES\r\n");
    assert(!unlink(STOCK "es_ES.json"));
    assert(i18n_scan_languages()==n);
    from_settings("es_ES","Reanudar partida");
    assert(!rename(STOCK, ROOT "lang/unavailable"));
    assert(i18n_scan_languages()==1);
    assert(!strcmp(i18n_language_code_at(0),"es_ES"));
    from_settings("es_ES","Reanudar partida");
    put(ROOT "settings.txt","language=en_US\n");
    from_settings("es_ES","Reanudar partida");
    put(ROOT "settings.txt","language=es_ES\n");
    assert(!rename(ROOT "lang/unavailable", STOCK));
    put(ES,"\xef\xbb\xbf" "{\"pico.menu.resume\":\"Reanudar partida\"}");
    from_settings("es_ES","Reanudar partida");
    put(ES,"{\"broken\":\"partial\",");
    assert(!i18n_init("es_ES") && !i18n_value_count());
    from_settings("en_US","Resume game");
    assert(!unlink(ES));
    assert(i18n_scan_languages()==n-1);
    from_settings("en_US","Resume game");
    puts("SF3500 / i18n: locale order, LNR overlay, mixed cards, BOM, missing and corrupt files OK");
    return 0;
}
