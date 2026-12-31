/* Retrowave LNR. Native RGB565 primitives, drawn on the UI thread. */
#include "lnr_view.h"
#include "lnr_art.h"
#include "font.h"
#include "render.h"
#include "common/i18n.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define CYA 0x40f9f4
#define ICE 0xf3f6ff
#define PINK 0xff3ea9
#define TEXT 0xc3caeb
#define LIGHT 0x97a4d5
#define INK 0x090b25
#define H 480
typedef unsigned C;
static int W;static uint16_t *f;
static uint16_t *background;
static int background_width, background_home;
#define LOC(es,en) (!strcmp(i18n_current_language(),"es_ES")?(es):(en))
#define scale font_set_render_scale
#define measure font_measure_text
#define draw font_draw_text
#define metrics font_cap_metrics
static inline uint16_t rgb(C c){return ((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&0x1f);}
static inline C mix(C a,C b,int n,int d){
  if(n<=0)return a;
  if(n>=d)return b;
  C c=0;
  for(int s=0;s<24;s+=8)c|=((((a>>s)&255)*(d-n)+((b>>s)&255)*n)/d)<<s;
  return c;
}
static void pix(int x,int y,C c){if((unsigned)x<W&&(unsigned)y<H)f[y*W+x]=rgb(c);}
static void rect(int x,int y,int w,int h,C c){
  uint16_t z=rgb(c);
  for(int j=y;j<y+h;j++)if((unsigned)j<H)for(int i=x;i<x+w;i++)if((unsigned)i<W)f[j*W+i]=z;
}
static void line(int x,int y,int a,int b,C c,int t){
  int vx=a-x,vy=b-y;
  int dx=abs(vx),sx=vx>0?1:-1,dy=-abs(vy),sy=vy>0?1:-1,e=dx+dy;
  for(;;){rect(x-t/2,y-t/2,t,t,c);if(x==a&&y==b)break;int e2=e*2;
    if(e2>=dy){e+=dy;x+=sx;}if(e2<=dx){e+=dx;y+=sy;}}
}
static void slab(int x,int y,int w,int h,int r,C c){
  for(int j=0;j<h;j++){int l=j<r?r-j:0,u=h-j-1<r?r-h+j+1:0;rect(x+l,y+j,w-l-u,1,c);}
}
static void disk(int x,int y,int r,C c){
  int a=r;for(int j=0;j<=r;j++){while(a*a+j*j>r*r)a--;rect(x-a,y+j,2*a+1,1,c);if(j)rect(x-a,y-j,2*a+1,1,c);}
}
static void stripe(int x,int y,int r){
  int a=0;
  for(int j=-r;j<=r;j++){
    while((a+1)*(a+1)+j*j<=r*r)a++;
    while(a*a+j*j>r*r)a--;
    int p=(j+r)*200/(r*2);
    if(p>=34&&((p-34)%13)<(2+(p-34)/28))continue;
    C col=p<55?mix(0xffcb45,0xff653b,p,55):p<130?mix(0xff653b,0xff149d,p-55,75):mix(0xff149d,0x9900bf,p-130,70);
    rect(x-a,y+j,2*a+1,1,col);
  }
}
static int width(const char *s,int size){scale((size*100+13)/26);return measure(s);}
static int label(int x,int y,const char*s,int size,C color,int anchor){
  int w=width(s,size);x-=w*anchor/2;
  int b,h;metrics(&b,&h);
  draw(f,W,H,x,y-b+h/2,s,rgb(color));
  return x+w;
}
static void edge(int x,int y,int w,int h,int t,C c){
  rect(x,y,w,t,c);rect(x,y+h-t,w,t,c);rect(x,y,t,h,c);rect(x+w-t,y,t,h,c);
}
static void chevron(int x,int y,int dir,C c){line(x-3*dir,y-6,x+3*dir,y,c,2);line(x+3*dir,y,x-3*dir,y+6,c,2);}
static void icon(int k,int x,int y,int u,C c,C bg){
#define L(ax,ay,bx,by) line(x+(ax)*u,y+(ay)*u,x+(bx)*u,y+(by)*u,c,u+1)
#define R(a,b,d,e) edge(x+(a)*u,y+(b)*u,(d)*u,(e)*u,u+1,c)
#define D(a,b,r) disk(x+(a)*u,y+(b)*u,(r)*u,c)
  if(k==0){R(-10,-8,5,18);R(-3,-8,5,18);L(5,-7,9,8);L(8,-8,12,7);L(5,-7,8,-8);L(9,8,12,7);}
  if(k==1){L(-10,-6,9,-6);L(-10,1,9,1);L(-10,8,9,8);D(-4,-6,3);D(5,1,3);D(-2,8,3);}
  if(k==2){R(-10,-7,21,15);L(-5,10,5,10);L(0,7,0,10);}
  if(k==3){R(-8,-9,17,19);R(-4,1,9,9);R(-4,-9,8,7);}
  if(k==4){int a[]={-10,-9,-6,6,9,10,9,7,4,-4,-7,-9,-10},b[]={5,-4,-7,-7,-4,5,7,7,4,4,7,7,5};
    for(int i=1;i<13;i++)L(a[i-1],b[i-1],a[i],b[i]);
    L(-7,-1,-3,-1);L(-5,-3,-5,1);D(5,-2,1);D(3,0,1);}
  if(k==5){D(0,0,9);disk(x,y,7*u,bg);D(0,0,3);for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)if(i||j)rect(x+i*(j?7:10)*u-2*u,y+j*(i?7:10)*u-2*u,4*u,4*u,c);}
  if(k==6){int a[]={0,3,10,5,6,0,-6,-5,-10,-3,0},b[]={-10,-4,-3,2,9,6,9,2,-3,-4,-10};
    for(int i=1;i<11;i++)L(a[i-1],b[i-1],a[i],b[i]);}
  if(k==7){D(0,0,10);disk(x,y,8*u,bg);L(0,-5,0,0);L(0,0,4,2);}
  if(k==8){R(-9,-9,8,8);R(2,-9,8,8);R(-9,2,8,8);R(2,2,8,8);}
  if(k==9){R(-10,-5,21,14);L(-10,-5,-10,-8);L(-10,-8,-3,-8);L(-3,-8,0,-5);}
  if(k==10){D(0,0,10);disk(x,y,8*u,bg);L(0,-1,0,5);D(0,-5,1);}
  if(k==11){D(0,0,9);disk(x,y,7*u,bg);rect(x,y-11*u,10*u,11*u,bg);L(1,-9,5,-5);L(1,-9,5,-12);}
  if(k==12){D(0,0,9);disk(x,y,7*u,bg);rect(x-4*u,y-10*u,8*u,9*u,bg);L(0,-11,0,0);}
#undef L
#undef D
#undef R
}
static void sky(int screen){
  int home=screen==1;
  int hor=home?216:338,cx=home?W/2:W-193,cy=home?148:74,rad=home?81:59;
  for(int y=0;y<hor;y++){
    C base=home?mix(0x04051b,0x39135c,y*y,hor*hor):0x080824;
    for(int x=0;x<W;x++){
      int d=(x-cx)*(x-cx)+(y-cy)*(y-cy), max=rad*rad*7;
      C c=d>=max?base:mix(base,0xff2073,(max-d)*(int64_t)(max-d)/max,2*max);
      pix(x,y,c);
    }
  }
  unsigned seed=1919;
  for(int i=0;i<145;i++){
    seed=1664525*seed+1013904223;int x=seed%W;seed=1664525*seed+1013904223;int y=seed%hor;
    if((x<355||x>W-114)&&y<55)continue;
    C c=(i%3)?0x6a72bd:ICE;
    if(i%21==0){rect(x-2,y,5,1,0x8069b4);rect(x,y-3,1,7,0x8069b4);}
    pix(x,y,c);
  }
  stripe(cx,cy,rad);
  if(home){
    int back[]={60,78,32,55,26,52,65,56,95,44,55,29,60,14,9,3,7,26,42,19,49,32,60,44,76,102,67,81,35,55,38,86,67};
    int front[]={109,99,64,78,56,44,35,39,23,10,26,18,8,7,0,1,0,8,6,18,11,22,12,30,39,47,38,58,77,69,105,82,70};
    for(int j=0;j<2;j++)for(int i=0;i<32;i++){
      int *a=j?front:back;int x0=i*W/32,x1=(i+1)*W/32; int y0=hor-a[i],y1=hor-a[i+1];
      for(int x=x0;x<x1;x++){int y=y0+(y1-y0)*(x-x0)/(x1-x0);rect(x,y,1,hor-y,j?0x0a0a26:0x30104e);}
      line(x0,y0,x1,y1,j?0x6856d0:0xc13eab,1);
      if(i%3==0)line(x0,y0,x0-(i<16?1:-1)*10,(y0+hor)/2,j?0x453087:0x9521ac,1);
    }
    for(int i=0;i<3;i++){int x=36+i*82;line(x,75+i*17,x+67,115+i*17,i%2?PINK:CYA,1);line(W-x,75+i*17,W-x-67,115+i*17,i%2?PINK:CYA,1);}
  }
  for(int y=hor;y<H;y++)rect(0,y,W,1,mix(0x4c0c61,0x070621,y-hor,78));
  for(int i=-26;i<=26;i++)line(W/2+i*11,hor,W/2+i*106,479,0x641978,1);
  int dy=0,st=4;
  while(hor+dy<H){rect(0,hor+dy,W,1,dy==0?0xff67ba:0x891c86);dy+=st;st+=(st/3)+1;}
}

void lnr_view_release(void) {
    free(background);
    background = NULL;
    background_width = 0;
}

/* Truncation works on a display copy only. Do not cut multi-byte characters,
 * change a ROM path or measure a proportional font by counting bytes. */
void lnr_view_fit(uint16_t *fb,const char *s,int x,int cy,int room,int size,
                  uint16_t color,int align) {
    if (!s || !*s || room<=0) return;
    if (size>0) scale((size*100+13)/26);
    int w=measure(s), b, h;
    char buf[520];
    if (w>room) {
        size_t n=strnlen(s,sizeof buf-4);
        while (n && ((unsigned char)s[n]&0xc0)==0x80) --n;
        memcpy(buf,s,n);
        size_t lo=0, hi=n;
        while(lo<hi) {
            size_t mid=(lo+hi+1)/2;
            while(mid<n && ((unsigned char)s[mid]&0xc0)==0x80) ++mid;
            buf[mid]=0;
            int fits=measure(buf)+measure("...")<=room;
            buf[mid]=s[mid];
            if (fits) lo=mid;
            else {
                hi=mid-1;
                while(hi && ((unsigned char)s[hi]&0xc0)==0x80) --hi;
            }
        }
        memcpy(buf+lo,"...",4);
        s=buf;
        w=measure(s);
    }
    metrics(&b,&h);
    font_draw_text_clipped(fb,SCREEN_WIDTH,SCREEN_HEIGHT,x+(room-w)*align/2,
        cy-b+h/2,s,color,x,0,room,SCREEN_HEIGHT);
}
static void fit(const char *s,int x,int y,int room,int size,C color,int align) {
    lnr_view_fit(f,s,x,y,room,size,rgb(color),align);
}
static void start(uint16_t *fb,int home,const char *heading,const char *detail) {
    W=SCREEN_WIDTH;
    size_t bytes=(size_t)W*H*sizeof *f;
    if (background_width != W) lnr_view_release();
    if (!background || home!=background_home) {
        if (!background) background=malloc(bytes);
        if (background) {
            f=background;
            sky(home);
            background_width=W;
            background_home=home;
        }
    }
    f=fb;
    if (background) memcpy(f,background,bytes);
    else rect(0,0,W,H,INK);
    for(int i=0;i<3;i++)for(int j=0;j<20;j++)
        rect(32+i*10-j/2,23+j,7,1,i==0?PINK:i==1?0x9b69ff:CYA);
    int end=label(62,32,"TreeFrog",26,ICE,0);
    end=label(end,32,"LNR",26,CYA,0);
    if(heading){
        rect(end+20,21,2,24,0x504576);
        fit(heading,end+40,33,W-end-304,19,ICE,0);
    }
    if (!detail && getenv("TF_DEVICE") && !strcmp(getenv("TF_DEVICE"), "SF3500")) {
        const char *check = getenv("LNR10_REGISTRO");
        const char *supervisor = getenv("LNR5_SUPERVISOR");
        const char *launch = getenv("LNR6_LAUNCHER");
        const char *policy=getenv("LNR7_LOG_POLICY");
        const int quiet = policy && !strcmp(policy,"v1") && supervisor && !strcmp(supervisor, "wait-v1") &&
                          launch && !strcmp(launch,"event-v1");
        const int ok = quiet && check && (*check=='1' || *check=='q');
        const char *status = ok ? "1.0 RC2" :
            check && !quiet ? LOC("1.0 RC2 / REVISAR ARRANQUE","1.0 RC2 / CHECK STARTUP") :
            check ? LOC("1.0 RC2 / SIN REGISTRO","1.0 RC2 / LOG ERROR") :
                    LOC("1.0 RC2 / REVISAR PICOARCH","1.0 RC2 / CHECK PICOARCH");
        label(W-26,45,status,16,ok ? CYA : PINK,2);
    } else label(W-26,45,detail?detail:"1.0 RC2",16,TEXT,2);
    rect(0,433,W,47,0x07071f);
    rect(0,433,W,1,0x473467);
}
static int button(int x,const char *button,const char *action,C color) {
    disk(x+12,457,12,color);
    label(x+12,457,button,17,INK,1);
    return label(x+33,457,action,18,ICE,0)+22;
}
static void back(void) { button(W-119,"B",LOC("Volver","Back"),PINK); }
static void panel(int x,int ox,int y,int h,C col) {
    slab(x,y,ox-x,h,11,0x514171);
    slab(x+1,y+1,ox-x-2,h-2,10,col);
}
void lnr_view_home(uint16_t *fb,int current,int count,int reboot) {
    const char *names[] = { LOC("Juegos","Games"),LOC("Favoritos","Favorites"),
        LOC("Recientes","Recent"),"Apps",LOC("Información","Info"),
        LOC("Ajustes","Settings"),reboot?LOC("Reiniciar","Restart"):LOC("Apagar","Shut down"),
        LOC("Apagar","Shut down") };
    int icons[] = {4,6,7,8,10,5,reboot?11:12,12};
    start(fb,1,NULL,NULL);
    int page=current/4, num=count-page*4;
    if (num>4) num=4;
    int gap=14,bw=(W-54-3*gap)/4;
    for(int i=0;i<num;i++){
        int id=page*4+i, selected=(id==current);
        int x=(W-bw*num-(num-1)*gap)/2+i*(bw+gap), y=selected?257:264;
        C bg=selected?0x241344:0x10102d,fg=selected?CYA:TEXT;
        if(selected) slab(x+3,y+5,bw,118,12,PINK);
        slab(x,y,bw,118,12,selected?CYA:0x69548e);
        slab(x+2,y+2,bw-4,114,11,bg);
        icon(icons[id],x+bw/2,y+42,2,fg,bg);
        fit(names[id],x+4,y+89,bw-8,W>640?25:22,selected?ICE:TEXT,1);
        if(selected) slab(x+bw/2-20,y+115,40,5,0,CYA);
    }
    slab(24,444,70,26,4,0x292651);
    label(59,457,"START",16,ICE,1);
    label(103,457,LOC("Ajustes","Settings"),19,TEXT,0);
    for(int i=0;i<2;i++)slab(W/2-22+24*i,455,19,4,1,i==page?PINK:0x645881);
    button(W-115,"A",LOC("Entrar","Enter"),CYA);
    scale(100);
}

void lnr_view_options(uint16_t *fb,const LnrOptions *v) {
    start(fb,0,LOC("AJUSTES","SETTINGS"),NULL);
    int wide=W>640,vert=wide?284:222,sz=wide?23:19,l=wide?24:14,r=W-l;
    panel(l,vert-8,75,342,0x100f30);
    panel(vert+5,r,75,342,0x0b0b27);
    for(int i=0;i<6;i++) {
        int y=111+i*54, on=(i==v->category), focus=on&&!v->inside;
        C bg=focus?CYA:on?0x401a50:0x100f30;
        if(on){
            slab(l+8,y-23,vert-l-24,46,6,bg);
            rect(l+8,y-17,4,34,PINK);
        }
        icon(i,l+(wide?34:27),y,1,focus?INK:on?PINK:LIGHT,bg);
        int x=l+(wide?60:47);
        fit(v->group[i],x,y,vert-x-12,wide?22:18,focus?INK:on?ICE:TEXT,0);
    }
    int x=vert+5;
    for(int i=0;i<6 && i+v->start<v->total;i++) {
        int y=111+46*i, focus=i+v->start==v->cursor && v->inside;
        const LnrOption *item=&v->rows[i];
        if(focus) slab(x+11,y-22,r-x-22,44,7,item->enabled?CYA:0x959dbc);
        else if(i!=5) rect(x+23,y+23,r-x-46,1,0x29284b);
        int tx=x+(wide?28:20), xmax=r-27;
        C color=focus?INK:!item->enabled?LIGHT:CYA;
        if(item->value[0]) {
            int vs=wide?21:18, vw=width(item->value,vs);
            int max=(r-x)*(v->edit_time&&focus?65:46)/100;
            if(vw>max) vw=max;
            int arrows=focus&&item->editable&&item->enabled&&!v->edit_time;
            int right=r-(arrows?43:26), left=right-vw;
            if(arrows) {chevron(left-14,y,-1,INK);chevron(r-28,y,1,INK);}
            fit(item->value,left,y,vw,vs,color,2);
            xmax=left-(arrows?32:12);
        } else if(item->enabled) {
            chevron(r-29,y,1,color);
            xmax-=17;
        }
        fit(item->name,tx,y,xmax-tx,sz,focus?INK:item->enabled?ICE:LIGHT,0);
    }
    if(v->total>6) {
        int size=261*6/v->total;
        rect(r-7,91,2,261,0x514171);
        rect(r-7,91+(261-size)*v->start/(v->total-6),2,size,PINK);
    }
    rect(x+22,369,r-x-44,1,0x443364);
    icon(9,x+34,392,1,PINK,0x0b0b27);
    int end=x+54;
    if(v->source && *v->source) end=label(end,392,v->source,wide?19:17,CYA,0)+12;
    int help_size=wide?18:16;
    while (help_size>14 && width(v->help,help_size)>r-end-12) --help_size;
    fit(v->help,end,392,r-end-12,help_size,TEXT,0);
    if(v->inside && v->rows[v->cursor-v->start].editable && !v->edit_time) {
        chevron(31,457,-1,CYA);chevron(50,457,1,CYA);
        label(70,457,LOC("Cambiar","Change"),19,ICE,0);
    } else if(!v->inside || v->rows[v->cursor-v->start].enabled)
        button(24,"A",v->edit_time?LOC("Guardar","Save"):LOC("Elegir","Select"),CYA);
    back();
    scale(100);
}

int lnr_view_split_label(const char *source, char *first, size_t first_size,
                              char *second, size_t second_size, int max_width) {
    if (strlen(source) >= first_size || strlen(source) >= second_size) return 0;
    snprintf(first, first_size, "%s", source);
    second[0] = '\0';
    if (font_measure_text(first) <= max_width) return 1;

    const char *best = NULL;
    int best_width_delta = SCREEN_WIDTH;
    for (const char *space = strchr(source, ' '); space; space = strchr(space + 1, ' ')) {
        char left[96], right[96];
        size_t left_len = (size_t)(space - source);
        snprintf(left, sizeof left, "%.*s", (int)left_len, source);
        snprintf(right, sizeof right, "%s", space + 1);
        int left_width = font_measure_text(left), right_width = font_measure_text(right);
        if (left_width <= max_width && right_width <= max_width) {
            int delta = left_width > right_width ? left_width - right_width : right_width - left_width;
            if (delta < best_width_delta) {
                best = space;
                best_width_delta = delta;
            }
        }
    }
    if (!best) {
        return 0;
    }
    snprintf(first, first_size, "%.*s", (int)(best - source), source);
    snprintf(second, second_size, "%s", best + 1);
    return 2;
}

/* Both systems layouts borrow the same tiny icon cache. A pale background
 * keeps monochrome black packs visible against the dark Retrowave panels. */
static void systems_grid(const LnrList *v,int l,int r) {
    int gap=12,bw=(r-l-3*gap)/4;
    for(int i=0;i<LNR_ITEMS && i+v->first<v->count;i++) {
        int x=l+(i%4)*(bw+gap), y=75+(i/4)*177, on=v->first+i==v->current;
        C bg=on?0x241344:0x100f30;
        if(on) slab(x+3,y+4,bw,165,10,PINK);
        slab(x,y,bw,165,10,on?CYA:0x514171);
        slab(x+2,y+2,bw-4,161,9,bg);
        /* Leave room for distinguishing suffixes such as CPS-2/CPS-3.
         * Use two balanced lines instead of scrolling an idle grid. */
        int size=W>640?20:17, room=bw-14;
        int split=0;
        char line1[96],line2[96];
        if(width(v->rows[i],size)>room) {
            size=W>640?17:15;
            scale((size*100+13)/26);
            split=lnr_view_split_label(v->rows[i],line1,sizeof line1,line2,sizeof line2,room)==2;
        }
        int image_h=split?99:110;
        if(v->dark_icons&(1u<<i)) slab(x+8,y+7,bw-16,image_h+6,7,TEXT);
        if(v->icons[i].data)
            render_thumbnail_contained(f,&v->icons[i],x+11,y+10,bw-22,image_h);
        else icon(4,x+bw/2,y+10+image_h/2,2,on?CYA:LIGHT,bg);
        C fg=on?CYA:ICE;
        if(split) {
            fit(line1,x+7,y+126,room,size,fg,1);
            fit(line2,x+7,y+147,room,size,fg,1);
        } else fit(v->rows[i],x+7,y+142,room,size,fg,1);
    }
}

void lnr_view_list(uint16_t *fb,const LnrList *v) {
    char counter[40];
    snprintf(counter,sizeof counter,"%d / %d",v->count?v->current+1:0,v->count);
    start(fb,0,v->title,counter);
    int wide=W>640,l=wide?24:14,r=W-l,sz=wide?22:20;
    int x=r-(wide?LNR_PREVIEW_W+12:288);
    int right=v->split?x-13:r;
    if(v->grid && v->count) systems_grid(v,l,r);
    else {
        panel(l,right,75,342,0x100f30);
        if (!v->count)
            fit(LOC("No hay elementos","No items"),l+25,235,right-l-50,sz,TEXT,1);
        for(int i=0;i<LNR_ITEMS && i+v->first<v->count;i++) {
            int y=103+i*41, on=v->first+i==v->current;
            C color=on?INK:ICE;
            if(on) slab(l+8,y-19,right-l-16,38,5,CYA);
            int left=l+21;
            if(v->dirs&(1u<<i)) {
                icon(9,left+11,y,1,on?INK:LIGHT,0);
                left+=37;
            }
            if(v->stars&(1u<<i)) {
                icon(6,left+11,y,1,on?INK:0xffbb4a,0);
                left+=35;
            }
            fit(v->rows[i],left,y,right-left-20,sz,color,0);
        }
        if(v->count>LNR_ITEMS) {
            int size=320*LNR_ITEMS/v->count;
            if(size<7)size=7;
            rect(right-6,86,2,320,0x514171);
            rect(right-6,86+(320-size)*v->first/(v->count-LNR_ITEMS),2,size,PINK);
        }
        if(v->split) {
            panel(x,r,75,342,v->dark_icons?TEXT:0x0b0b27);
            if(v->image) render_thumbnail_contained(f,v->image,x+6,81,r-x-12,LNR_PREVIEW_H);
            else if(v->root && !v->game) icon(4,(x+r)/2,246,4,LIGHT,0x0b0b27);
            else if(v->missing) fit(LOC("Sin imagen","No image"),x+12,246,r-x-24,18,LIGHT,1);
        }
    }
    int pos=l;
    if(v->can_search) pos=button(pos,"X",LOC("Buscar","Search"),0xa7aaff);
    if(v->root) pos=button(pos,"Y",v->grid?LOC("Lista","List"):LOC("Iconos","Icons"),0xffbb4a);
    else if(v->remove) pos=button(pos,"Y",LOC("Quitar","Remove"),0xffbb4a);
    else if(v->can_fav) pos=button(pos,"Y",LOC("Favorito","Favorite"),0xffbb4a);
    if(v->can_select && pos<W-375) {
        slab(pos,445,43,24,4,0x393661);
        label(pos+21,457,"SEL",15,ICE,1);
        fit(LOC("Opciones","Options"),pos+51,457,W-292-pos,17,ICE,0);
    }
    if(v->count) button(W-235,"A",v->game?LOC("Jugar","Play"):LOC("Abrir","Open"),CYA);
    back();
    scale(100);
}

void lnr_view_picker(uint16_t *fb, const LnrPicker *v) {
    char counter[40];
    snprintf(counter, sizeof counter, "%d / %d", v->current+1, v->total);
    start(fb,0,v->title,counter);
    int l=W>640?24:14, r=W-l;
    panel(l,r,75,342,0x100f30);
    fit(v->subject,l+22,104,r-l-44,W>640?22:20,LIGHT,0);
    rect(l+20,131,r-l-40,1,0x514171);
    for (int i=0;i<LNR_PICK_ROWS && i+v->first<v->total;i++) {
        int y=158+45*i, sel=i+v->first==v->current;
        C color=sel?INK:((v->sections&(1u<<i))?CYA:ICE);
        if(sel) slab(l+9,y-20,r-l-18,40,5,v->order_mode==2?0xffbb4a:CYA);
        fit(v->lines[i],l+23,y,r-l-46,W>640?23:21,color,0);
    }
    if (v->total>LNR_PICK_ROWS) {
        int h=260*LNR_PICK_ROWS/v->total;
        if(h<7)h=7;
        rect(r-6,139,2,260,0x514171);
        rect(r-6,139+(260-h)*v->first/(v->total-LNR_PICK_ROWS),2,h,PINK);
    }
    if (v->order_mode) {
        button(24,"A",v->order_mode==2?LOC("Soltar","Drop"):LOC("Mover","Move"),CYA);
        button(W/4,"X",LOC("Automático","Auto"),0xa7aaff);
        int x=W/2+6;
        slab(x,445,62,24,5,0xffbb4a);
        label(x+31,457,"START",15,INK,1);
        label(x+72,457,LOC("Guardar","Save"),18,ICE,0);
        button(W-136,"B",LOC("Cancelar","Cancel"),PINK);
    } else {
        button(W-260,"A",LOC("Elegir","Select"),CYA);
        back();
    }
    scale(100);
}
