#ifndef LNR_BATTERY_MINUTE_H
#define LNR_BATTERY_MINUTE_H
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#ifndef D6_BATT_CACHE
#define D6_BATT_CACHE "/tmp/lnr6_power.bin"
#endif
/* CLOCK_MONOTONIC and tmpfs are shared across the menu -> game -> menu
 * exec chain. Only the visible menu can take a reading. No worker thread. */
typedef struct { long long stamp; int pct,plug; } D6Gauge;
static int d6_gauge_value(int raw) {
    if (raw <= 64) return 0;
    if (raw <= 153) return (raw-64)*50/89;
    if (raw < 180) return 50+(raw-153)*50/27;
    return 100;
}
static int d6_gauge_update(long long now, int (*adc)(int), int *plug, long long *due) {
    static D6Gauge state={-1,-1,0};
    static int loaded;
    if (!loaded) {
        loaded=1;
        FILE *f=fopen(D6_BATT_CACHE,"rb");
        if (f) {
            D6Gauge old;
            if (fread(&old,sizeof old,1,f)==1 && old.stamp>=0 && old.stamp<=now &&
                old.pct>=0 && old.pct<=100 && (unsigned)old.plug<2)
                state=old;
            fclose(f);
        }
    }
    long long age=(state.stamp>=0 && now>=state.stamp)?now-state.stamp:600000;
    if (age>=60000) {
        int raw=adc(0);
        if (raw<0 || raw>255) {
            *plug=0; *due=now+60000;
            state.pct=-1; state.plug=0; state.stamp=now;
            return -1;
        }
        int next=d6_gauge_value(raw), chg=adc(1)>=64;
        int diff=next-state.pct;
        /* Ignore two-point ADC jitter. Follow genuine changes, plug changes,
         * deep discharge, full charge and long periods away immediately. */
        if (age<180000 && state.pct>10 && state.pct<100 && next>10 && next<100 &&
            state.plug==chg && diff>=-2 && diff<=2)
            next=state.pct;
        state=(D6Gauge){now,next,chg};
        FILE *f=fopen(D6_BATT_CACHE ".new","wb");
        if (f) {
            int ok=fwrite(&state,sizeof state,1,f)==1;
            if (fclose(f) || !ok || rename(D6_BATT_CACHE ".new",D6_BATT_CACHE))
                unlink(D6_BATT_CACHE ".new");
        }
    }
    *plug=state.plug; *due=state.stamp+60000;
    return state.pct;
}
#endif
