#include "Fm08UefaHistory.h"
#include "Fm08UefaRuntime.h"
#include "Fm08UefaAllocationNative.h"
#include <windows.h>

static unsigned char __fastcall stock(const void *comp,void *unused,const void **w,const void **r,const void **t)
{
    const void *const *vt;(void)unused;if(!comp)return 0;vt=*(const void *const *const *)comp;
    return ((fm08_history_original)vt[0x1B0/4])(comp,NULL,w,r,t);
}
static int __cdecl check(void *ctx,const void *comp,const fm08_uefa_history_pair *p)
{
    fm08_uefa_runtime_final_pair again={0};(void)ctx;
    __try {
        return p&&fm08_uefa_allocation_native_mode()==1&&fm08_uefa_runtime_read_final_pair(comp,&again)
            &&again.epoch==p->epoch&&again.season==p->season&&*(const unsigned int *)0x01911160==p->token
            &&*(const int *)((const unsigned char *)p->winner+0x14)==again.winner
            &&*(const int *)((const unsigned char *)p->runner+0x14)==again.runner;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return 0;}
}
static int __cdecl prepare(void *ctx,const void *value,fm08_uefa_history_pair *out)
{
    const unsigned char *comp=value,*w,*r;fm08_uefa_runtime_final_pair pair={0};int uid,mode;(void)ctx;
    __try {
        if(!comp||*(const unsigned int *)comp!=0x015F6D4Cu)return 0;
        uid=*(const int *)(comp+0x14);if(uid!=1301394&&uid!=1301396&&uid!=99000001)return 0;
        mode=fm08_uefa_allocation_native_mode();if(!mode)return 0;if(mode!=1)return -1;
        if(((const void *(__fastcall *)(void *,void *,int))0x00C21500)((void *)0x01B1ECD0,NULL,uid)!=comp
            ||!fm08_uefa_runtime_read_final_pair(comp,&pair))return -1;
        w=((const unsigned char *(__fastcall *)(void *,void *,int))0x00C21640)((void *)0x01B1ECD0,NULL,pair.winner);
        r=((const unsigned char *(__fastcall *)(void *,void *,int))0x00C21640)((void *)0x01B1ECD0,NULL,pair.runner);
        if(!w||!r||w==r||*(const unsigned int *)w!=0x015A9E0Cu||*(const unsigned int *)r!=0x015A9E0Cu
            ||*(const int *)(w+0x14)!=pair.winner||*(const int *)(r+0x14)!=pair.runner)return -1;
        out->winner=w;out->runner=r;out->season=pair.season;out->epoch=pair.epoch;
        out->token=*(const unsigned int *)0x01911160;return check(NULL,comp,out)?1:-1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return -1;}
}
static int __cdecl current(void *ctx,const void *value,const fm08_uefa_history_pair *p)
{
    const unsigned char *comp=value,*history;unsigned int date;int year;(void)ctx;
    __try {
        if(!check(NULL,comp,p))return -1;
        date=*(const unsigned int *)0x01B1EE14;year=(int)(date>>16);
        /* Our fixed finals are in spring of phase_season+1. Do not silently
         * guess D74EF0's special first-nine-days year adjustment. */
        if(year!=p->season+1||(date&65535u)<9u)return -1;
        history=*(const unsigned char *const *)(comp+0x2C);if(!history)return 0;
        if(*(const unsigned int *)history!=0x0159579Cu||*(const void *const *)(history+0x1C)!=comp
            ||*(const short *)(history+0x20)>year)return -1;
        return *(const short *)(history+0x20)==year
            &&*(const void *const *)(history+0x24)==p->winner&&*(const void *const *)(history+0x28)==p->runner?1:0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
static void __cdecl commit(void *ctx,const void *comp)
{(void)ctx;((void (__fastcall *)(const void *,void *))0x00D74EF0)(comp,NULL);}
int __cdecl fm08_uefa_history_native_configure(void)
{
    fm08_uefa_history_api a={2,NULL,prepare,check,stock,current,commit};return fm08_uefa_history_configure(&a);
}
