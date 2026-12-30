#ifndef LNR_ORDER_H
#define LNR_ORDER_H
#include "lnr_systems.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* UTF-8 directory names, one per line. Only allocate while sorting or
 * editing. Never rewrite a list which could not be read completely. */
typedef struct {
    char **names;
    int count, capacity;
} LnrOrder;
#define LNR_MAX_FOLDERS 1024
static inline void lnr_order_free(LnrOrder *o) {
    for (int i=0;i<o->count;++i) free(o->names[i]);
    free(o->names);
    *o=(LnrOrder){0};
}
static inline int lnr_order_find(const LnrOrder *o,const char *name) {
    if (o)
        for (int i=0;i<o->count;++i)
            if (!strcasecmp(o->names[i],name)) return i;
    return LNR_MAX_FOLDERS;
}
static inline int lnr_order_add(LnrOrder *o,const char *name) {
    size_t n=strlen(name);
    if (!n || n>255 || *name=='.' || strpbrk(name,"/\r\n") ||
        o->count>=LNR_MAX_FOLDERS) return 0;
    if (o->count==o->capacity) {
        int cap=o->capacity ? 2*o->capacity : 16;
        char **more=realloc(o->names,cap*sizeof *more);
        if (!more) return 0;
        o->names=more;
        o->capacity=cap;
    }
    char *s=malloc(n+1);
    if (!s) return 0;
    memcpy(s,name,n+1);
    o->names[o->count++]=s;
    return 1;
}
static inline int lnr_order_load(LnrOrder *o,const char *path) {
    FILE *f=fopen(path,"rb");
    if (!f) return errno==ENOENT;
    char line[258];
    int ok=1;
    while (fgets(line,sizeof line,f)) {
        line[strcspn(line,"\r\n")]=0;
        if (!line[0]) continue;
        if (lnr_order_find(o,line)!=LNR_MAX_FOLDERS || !lnr_order_add(o,line)) {
            ok=0;
            break;
        }
    }
    if (ferror(f)) ok=0;
    if (fclose(f)) ok=0;
    if (!ok) lnr_order_free(o);
    return ok;
}
static inline int lnr_order_compare(const LnrOrder *saved,const char *a,const char *b) {
    int diff=lnr_order_find(saved,a)-lnr_order_find(saved,b);
    return diff ? diff : lnr_family(a)-lnr_family(b);
}
static inline void lnr_order_move(LnrOrder *o,int from,int to) {
    if (from==to || (unsigned)from>=(unsigned)o->count || (unsigned)to>=(unsigned)o->count) return;
    char *drag=o->names[from];
    if (to<from) memmove(o->names+to+1,o->names+to,(from-to)*sizeof *o->names);
    else memmove(o->names+from,o->names+from+1,(to-from)*sizeof *o->names);
    o->names[to]=drag;
}
/* Positions of disconnected or hidden systems survive manual edits. New
 * folders join at the end until the user places them. Automatic reset is
 * explicit, and never modifies a folder or the general settings file. */
static inline int lnr_order_save(const char *path,const LnrOrder *old,const LnrOrder *draft,int automatic) {
    if (automatic) return !unlink(path) || errno==ENOENT;
    char tmp[512];
    int len=snprintf(tmp,sizeof tmp,"%s.tmp",path);
    if (len<=0 || (size_t)len>=sizeof tmp) return 0;
    FILE *f=fopen(tmp,"wb");
    if (!f) return 0;
    int next=0, lines=0, ok=1;
    for (int i=0;ok && i<old->count;++i) {
        const char *name=old->names[i];
        if (lnr_order_find(draft,name)<LNR_MAX_FOLDERS) {
            if (next>=draft->count) {ok=0;break;}
            name=draft->names[next++];
        }
        ok=fprintf(f,"%s\n",name)>0;
        ++lines;
    }
    while (ok && next<draft->count) {
        ok=fprintf(f,"%s\n",draft->names[next++])>0;
        ++lines;
    }
    if (lines>LNR_MAX_FOLDERS || ferror(f) || fflush(f) || fsync(fileno(f))) ok=0;
    if (fclose(f)) ok=0;
    if (ok && !rename(tmp,path)) return 1;
    unlink(tmp);
    return 0;
}
#endif
