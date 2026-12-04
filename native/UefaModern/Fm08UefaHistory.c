#include "Fm08UefaHistory.h"
#include <windows.h>

static fm08_uefa_history_api api;static int configured;
volatile long fm08_uefa_history_events[8];
int __cdecl fm08_uefa_history_configure(const fm08_uefa_history_api *a)
{
    if(configured||!a||a->abi!=2||!a->prepare||!a->check||!a->stock||!a->current||!a->commit)return 0;
    api=*a;configured=1;return 1;
}
unsigned char __fastcall fm08_uefa_history_winners(const void *comp,void *unused,
    const void **winner,const void **runner,const void **third)
{
    fm08_uefa_history_pair p={0};int mode;(void)unused;
    InterlockedIncrement(&fm08_uefa_history_events[0]);
    if(!configured)return 0;
    mode=api.prepare(api.context,comp,&p);
    if(!mode){InterlockedIncrement(&fm08_uefa_history_events[1]);return api.stock(comp,NULL,winner,runner,third);}
    if(mode!=1||!winner||!runner||!third||winner==runner||winner==third||runner==third
        ||!p.winner||!p.runner||p.winner==p.runner||p.season<1900||p.season>2200||!p.epoch||!p.token
        ||!api.check(api.context,comp,&p)){
        InterlockedIncrement(&fm08_uefa_history_events[3]);return 0;
    }
    /* Only the three caller-owned out slots are written. Native D74EF0 and
     * DB37E0 retain history allocation, rollover and serialization ownership. */
    *winner=p.winner;*runner=p.runner;*third=NULL;
    InterlockedIncrement(&fm08_uefa_history_events[2]);return 1;
}
int __cdecl fm08_uefa_history_finish(const void *comp)
{
    fm08_uefa_history_pair p={0};int mode,current;
    InterlockedIncrement(&fm08_uefa_history_events[4]);
    if(!configured)return -1;
    mode=api.prepare(api.context,comp,&p);if(!mode)return 0;
    if(mode!=1||!p.winner||!p.runner||p.winner==p.runner||p.season<1900||p.season>2200
        ||!p.epoch||!p.token||!api.check(api.context,comp,&p))goto refused;
    current=api.current(api.context,comp,&p);
    if(current==1){InterlockedIncrement(&fm08_uefa_history_events[6]);return 2;}
    if(current||!api.check(api.context,comp,&p))goto refused;
    api.commit(api.context,comp);
    if(!api.check(api.context,comp,&p)||api.current(api.context,comp,&p)!=1)goto refused;
    InterlockedIncrement(&fm08_uefa_history_events[5]);return 1;
refused:InterlockedIncrement(&fm08_uefa_history_events[7]);return -1;
}
