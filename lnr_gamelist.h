#ifndef LNR_GAMELIST_H
#define LNR_GAMELIST_H

/* Local EmulationStation gameList subset. Never open a path from XML. The
 * browser, not the catalogue, decides what exists and what may be launched.
 * The transient index is two strings and a 32-bit offset per record. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#define GM_MAX_XML     (32u * 1024 * 1024)
#define GM_MAX_POOL    (2u * 1024 * 1024)
#define GM_MAX_GAMES   32768u
#define GM_MAX_PATH    512
#define GM_MAX_TITLE   256

typedef struct {
    char *bytes;
    uint32_t used, capacity;
} GmPool;
typedef struct {
    GmPool pool;
    uint32_t *offset, count;
    size_t base; /* directory prefix, including the final slash */
} GmIndex;

static void gm_free(GmIndex *g) {
    free(g->pool.bytes);
    free(g->offset);
    *g=(GmIndex){0};
}
static int gm_reserve(GmPool *p, uint32_t n) {
    if (n>GM_MAX_POOL-p->used) return 0;
    if (p->used+n<=p->capacity) return 1;
    uint32_t cap=p->capacity ? p->capacity : 1024;
    while (cap<p->used+n) cap*=2;
    char *b=realloc(p->bytes,cap);
    if (!b) return 0;
    p->bytes=b;
    p->capacity=cap;
    return 1;
}
static int gm_add(GmIndex *g, const char *path, const char *name) {
    if (g->count>=GM_MAX_GAMES) return 0;
    if (!(g->count & (g->count-1)) && (!g->count || g->count>=64)) {
        uint32_t cap=g->count ? 2*g->count : 64;
        uint32_t *more=realloc(g->offset,cap*sizeof *more);
        if (!more) return 0;
        g->offset=more;
    }
    uint32_t a=strlen(path)+1, b=strlen(name)+1;
    if (!gm_reserve(&g->pool,a+b)) return 0;
    char *s=g->pool.bytes+g->pool.used;
    memcpy(s,path,a);
    memcpy(s+a,name,b);
    g->offset[g->count++]=g->pool.used;
    g->pool.used+=a+b;
    return 1;
}
/* Only used on the UI thread during the initial import, never in rendering.
 * Tie-break by source offset so the first valid duplicate wins. */
static const char *gm_sort_bytes;
static int gm_order(const void *x,const void *y) {
    uint32_t a=*(const uint32_t *)x, b=*(const uint32_t *)y;
    int c=strcasecmp(gm_sort_bytes+a,gm_sort_bytes+b);
    return c ? c : (int)a-(int)b;
}
static const char *gm_lookup(const GmIndex *g,const char *path) {
    uint32_t lo=0, hi=g->count;
    while (lo<hi) {
        uint32_t m=lo+(hi-lo)/2;
        if (strcasecmp(g->pool.bytes+g->offset[m],path)<0) lo=m+1;
        else hi=m;
    }
    if (lo==g->count) return NULL;
    const char *s=g->pool.bytes+g->offset[lo];
    return strcasecmp(s,path) ? NULL : s+strlen(s)+1;
}

/* UTF-8 scalar values only. Keep filesystem byte sequences intact. */
static int gm_valid(const char *s) {
    const unsigned char *p=(const unsigned char *)s;
    while (*p) {
        unsigned c=*p++;
        if (c<32 || c==127) return 0;
        if (c<128) continue;
        if (c<194 || c>244 || (c==224 && *p<160) || (c==237 && *p>=160) ||
            (c==240 && *p<144) || (c==244 && *p>=144)) return 0;
        unsigned n=c<224 ? 1 : c<240 ? 2 : 3;
        while (n--) if ((*p++&192)!=128) return 0;
    }
    return 1;
}
static char *gm_trim(char *s) {
    while (*s==' ') ++s;
    size_t n=strlen(s);
    while (n && s[n-1]==' ') s[--n]=0;
    return s;
}
static int gm_relative(const char *s) {
    if (!*s || *s=='/' || strchr(s,':') || strchr(s,'\\')) return 0;
    for (;;) {
        const char *end=strchr(s,'/');
        size_t n=end ? (size_t)(end-s) : strlen(s);
        if (!n || (n==1 && *s=='.') || (n==2 && !memcmp(s,"..",2))) return 0;
        if (!end) return 1;
        s=end+1;
    }
}
typedef struct {
    FILE *f;
    unsigned pos, n, remaining;
    unsigned char buf[8192];
} GmReader;
static inline int gm_next(GmReader *r) {
    if (r->pos==r->n) {
        if (!r->remaining) return EOF;
        unsigned n=r->remaining<sizeof r->buf ? r->remaining : sizeof r->buf;
        r->n=fread(r->buf,1,n,r->f);
        if (!r->n) return EOF;
        r->remaining-=r->n;
        r->pos=0;
    }
    return r->buf[r->pos++];
}
typedef struct { char *dst; unsigned n,cap; int bad; } GmField;
static void gm_put(GmField *f,int c) {
    if (!f->dst) return;
    if (!c || f->n+1>=f->cap) { f->bad=1; return; }
    f->dst[f->n++]=(c=='\t' || c=='\r' || c=='\n') ? ' ' : c;
    f->dst[f->n]=0;
}
static void gm_entity(GmReader *r,GmField *f) {
    char s[16];
    int n=0,c;
    while ((c=gm_next(r))!=';') {
        if (c=='<') --r->pos;
        if (c<=0 || c=='<' || n>=15) { f->bad=1; return; }
        s[n++]=c;
    }
    s[n]=0;
    static const char *const keys[]={"amp","lt","gt","apos","quot"};
    for (int i=0;i<5;++i)
        if (!strcmp(s,keys[i])) { gm_put(f,"&<>'\""[i]); return; }
    unsigned cp=0, base=(s[0]=='#' && s[1]=='x') ? 16 : 10;
    if (s[0]=='#') for (int i=base==16 ? 2 : 1;i<n;++i) {
        int d=s[i]>='0' && s[i]<='9' ? s[i]-'0' :
              s[i]>='a' && s[i]<='f' ? s[i]-'a'+10 :
              s[i]>='A' && s[i]<='F' ? s[i]-'A'+10 : 16;
        if ((unsigned)d>=base || (cp=cp*base+d)>0x10ffff) { f->bad=1; return; }
    }
    if (!cp || (cp>=0xd800 && cp<=0xdfff)) { f->bad=1; return; }
    if (cp<128) { gm_put(f,cp); return; }
    int shift=cp<2048 ? 6 : cp<65536 ? 12 : 18;
    gm_put(f,(shift==6 ? 192 : shift==12 ? 224 : 240)|(cp>>shift));
    while (shift) { shift-=6; gm_put(f,128|((cp>>shift)&63)); }
}
/* Consume comments or CDATA, without buffering their unbounded contents. */
static int gm_section(GmReader *r,GmField *f) {
    int c=gm_next(r), end=c=='-' ? '-' : ']';
    const char *rest=c=='-' ? "-" : "CDATA[";
    if (c!='-' && c!='[') return 0; /* no DTDs or external entities */
    while (*rest) if (gm_next(r)!=*rest++) return 0;
    int held=0;
    while ((c=gm_next(r))!=EOF) {
        if (held==2 && c=='>') return 1;
        if (c==end && held<2) { ++held; continue; }
        if (end==']') {
            if (c==end) { gm_put(f,end); continue; }
            for (int i=0;i<held;++i) gm_put(f,end);
            gm_put(f,c);
        }
        held=0;
    }
    return 0;
}
static int gm_parse(GmIndex *g,FILE *f,uint32_t size) {
    GmReader r={.f=f,.remaining=size};
    GmField field={0};
    char stack[24][48],path[GM_MAX_PATH],title[GM_MAX_TITLE];
    int depth=0, root=0, game=0, seen=0, c;
    while ((c=gm_next(&r))!=EOF) {
        if (!c) return 0;
        if (c!='<') {
            if (field.dst && c=='&') gm_entity(&r,&field);
            else gm_put(&field,c);
            continue;
        }
        c=gm_next(&r);
        if (c=='!') { if (!gm_section(&r,&field)) return 0; continue; }
        if (c=='?') {
            int prev=0;
            while ((c=gm_next(&r))!=EOF && !(prev=='?' && c=='>')) prev=c;
            if (c==EOF) return 0;
            continue;
        }
        int close=c=='/';
        if (close) c=gm_next(&r);
        char tag[48];
        unsigned n=0;
        while (c>' ' && c!='>' && c!='/') {
            if (c=='<' || n+1>=sizeof tag) return 0;
            tag[n++]=c;
            c=gm_next(&r);
        }
        if (!n) return 0;
        tag[n]=0;
        int quote=0,last=0;
        while (c!=EOF && (quote || c!='>')) {
            if (quote) { if (c==quote) quote=0; }
            else if (c=='"' || c=='\'') quote=c;
            else if (c=='<') return 0;
            last=c;
            c=gm_next(&r);
        }
        if (c==EOF) return 0;
        if (close) {
            if (!depth || strcmp(stack[--depth],tag)) return 0;
            if (depth==2) field.dst=NULL;
            if (depth==1 && game) {
                char *key=gm_trim(path), *name=gm_trim(title);
                for (char *p=key;*p;++p) if (*p=='\\') *p='/';
                while (!strncmp(key,"./",2)) key+=2;
                if (!field.bad && seen==3 && *name && gm_relative(key) &&
                    gm_valid(key) && gm_valid(name) && !gm_add(g,key,name)) return 0;
                game=0;
            }
            continue;
        }
        if (depth==24) return 0;
        if (depth==0 && (root++ || strcmp(tag,"gameList"))) return 0;
        if (field.dst) field.bad=1;
        if (last=='/') continue;
        if (depth==1 && !strcmp(tag,"game")) {
            game=1; seen=0; path[0]=title[0]=0;
            field=(GmField){0};
        } else if (game && depth==2) {
            int key=!strcmp(tag,"path") ? 1 : !strcmp(tag,"name") ? 2 : 0;
            if (key) {
                if (seen&key) field.bad=1;
                seen|=key;
                field.dst=key==1 ? path : title;
                field.cap=key==1 ? sizeof path : sizeof title;
                field.n=0;
            }
        }
        strcpy(stack[depth++],tag);
    }
    if (r.remaining || ferror(f) || depth || !root || !g->count) return 0;
    gm_sort_bytes=g->pool.bytes;
    qsort(g->offset,g->count,sizeof *g->offset,gm_order);
    gm_sort_bytes=NULL;
    return 1;
}

/* Sorted string pairs on disk, no pointer/offsets from an untrusted card.
 * Check the actual source on every directory open, independent of the folder
 * listing cache. Small samples catch in-place edits on coarse FAT timestamps. */
typedef struct { uint32_t magic,size,sec,subsec,sample; } GmStamp;
static uint32_t gm_hash(uint32_t h,const char *p,size_t n) {
    while (n--) h=(h^(unsigned char)*p++)*16777619u;
    return h;
}
static int gm_stamp(GmStamp *stamp,FILE *f,const struct stat *st) {
    *stamp=(GmStamp){0x314d474cu,(uint32_t)st->st_size,(uint32_t)st->st_mtime,0,2166136261u};
#if defined(__linux__) && defined(__USE_XOPEN2K8)
    stamp->subsec=(uint32_t)st->st_mtim.tv_nsec;
#endif
    char buf[512];
    uint32_t n=stamp->size<sizeof buf ? stamp->size : sizeof buf;
    uint32_t last=stamp->size-n;
    for (int i=0;i<(last ? 3 : 1);i++) {
        if (fseek(f,(long)(last*i/2),SEEK_SET) || fread(buf,1,n,f)!=n) return 0;
        stamp->sample=gm_hash(stamp->sample,buf,n);
    }
    return 1;
}
static int gm_read_cache(GmIndex *g,FILE *f,const char *xml,const GmStamp *stamp) {
    GmStamp disk;
    uint32_t count,size,sum;
    char path[GM_MAX_PATH];
    size_t len=strlen(xml)+1;
    if (fread(&disk,sizeof disk,1,f)!=1 || memcmp(&disk,stamp,sizeof disk) ||
        len>sizeof path || fread(path,1,len,f)!=len || memcmp(path,xml,len) ||
        fread(&count,4,1,f)!=1 || !count || count>GM_MAX_GAMES ||
        fread(&size,4,1,f)!=1 || size<4*count || size>GM_MAX_POOL) return 0;
    g->pool.bytes=malloc(size);
    g->offset=malloc(count*sizeof *g->offset);
    char *data=g->pool.bytes;
    if (!data || !g->offset || fread(data,1,size,f)!=size ||
        fread(&sum,4,1,f)!=1 || fgetc(f)!=EOF || ferror(f) ||
        gm_hash(2166136261u,data,size)!=sum) return 0;
    uint32_t off=0;
    for (uint32_t i=0;i<count;i++) {
        g->offset[i]=off;
        for (int field=0;field<2;++field) {
            char *p=data+off;
            const char *end=memchr(p,0,size-off);
            if (!end || end==p || end-p>=(field ? GM_MAX_TITLE : GM_MAX_PATH) ||
                !gm_valid(p) || (!field && !gm_relative(p))) return 0;
            off=(uint32_t)(end-data)+1;
        }
        if (i && strcasecmp(data+g->offset[i-1],data+g->offset[i])>0) return 0;
    }
    if (off!=size) return 0;
    g->count=count;
    g->pool.used=g->pool.capacity=size;
    return 1;
}
static void gm_save_cache(const GmIndex *g,const char *cache,const char *xml,const GmStamp *stamp) {
    char tmp[GM_MAX_PATH+5];
    snprintf(tmp,sizeof tmp,"%s.tmp",cache);
    mkdir(CACHE_DIR,0755);
    unlink(tmp);
    FILE *f=fopen(tmp,"wb");
    if (!f) return;
    uint32_t sum=2166136261u;
    size_t len=strlen(xml)+1;
    int ok=fwrite(stamp,sizeof *stamp,1,f)==1 && fwrite(xml,1,len,f)==len &&
           fwrite(&g->count,4,1,f)==1 && fwrite(&g->pool.used,4,1,f)==1;
    for (uint32_t i=0;i<g->count && ok;i++) {
        const char *p=g->pool.bytes+g->offset[i];
        size_t n=strlen(p)+1;
        n+=strlen(p+n)+1;
        sum=gm_hash(sum,p,n);
        ok=fwrite(p,1,n,f)==n;
    }
    if (ok) ok=fwrite(&sum,4,1,f)==1;
    if (fclose(f) || !ok || rename(tmp,cache)) unlink(tmp);
}
/* Prefer a folder's own catalogue. In a nested collection without one, match
 * the complete relative path in the system's catalogue, never the basename. */
static int gm_open(GmIndex *g,const char *root,const char *dir,int persist,int allow_system) {
    size_t len=strlen(root);
    if (strncmp(root,dir,len) || dir[len]!='/' || !gm_relative(dir+len+1)) return 0;
    const char *end=allow_system ? strchr(dir+len+1,'/') : NULL;
    size_t base=strlen(dir);
    char xml[GM_MAX_PATH], cache[GM_MAX_PATH];
    struct stat st;
    for (;;) {
        int n=snprintf(xml,sizeof xml,"%.*s/gamelist.xml",(int)base,dir);
        if (n>0 && n<(int)sizeof xml && !stat(xml,&st)) break;
        if (!end) return 0;
        base=(size_t)(end-dir);
        end=NULL;
    }
    if (!S_ISREG(st.st_mode) || st.st_size<=0 || st.st_size>GM_MAX_XML) return 0;
    FILE *f=fopen(xml,"rb");
    if (!f) return 0;
    GmStamp stamp;
    int hit=0;
    if (persist && gm_stamp(&stamp,f,&st)) {
        snprintf(cache,sizeof cache,CACHE_DIR "/gm-%08x.bin",
                 (unsigned)gm_hash(2166136261u,xml,strlen(xml)));
        FILE *in=fopen(cache,"rb");
        if (in) {
            hit=gm_read_cache(g,in,xml,&stamp);
            fclose(in);
            if (!hit) gm_free(g);
        }
    } else persist=0;
    if (!hit) {
        rewind(f);
        if (!gm_parse(g,f,(uint32_t)st.st_size)) {
            gm_free(g);
            fclose(f);
            return 0;
        }
        if (persist) gm_save_cache(g,cache,xml,&stamp);
    }
    fclose(f);
    g->base=base+1;
    return hit ? 2 : 1;
}
#endif
