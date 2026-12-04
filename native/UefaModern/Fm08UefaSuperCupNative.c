#include "Fm08UefaSuperCupBinding.h"
#include "Fm08UefaAllocationNative.h"
#include "Fm08UefaPrivateLoad.h"
#include <windows.h>
#include <stdlib.h>
typedef unsigned char byte;
static const byte *lookup(int uid,int team)
{return ((const byte *(__fastcall *)(void *,void *,int))(team?0x00C21640:0x00C21500))((void *)0x01B1ECD0,NULL,uid);}
static int canonical(const byte *comp)
{return comp&&*(const unsigned int *)comp==0x0160D61Cu&&*(const int *)(comp+0x14)==1301397&&lookup(1301397,0)==comp;}
static int __cdecl check(void *unused,const void *raw,const fm08_uefa_supercup_binding *b)
{
    fm08_uefa_runtime_status s={0};const byte *comp=raw;(void)unused;
    __try {
        if(!b||!canonical(comp)||!fm08_uefa_runtime_ready()||fm08_uefa_allocation_native_mode()!=1)return 0;
        fm08_uefa_runtime_read_status(&s);
        return s.world_mode==2&&!s.last_error&&s.world_epoch==b->pair.epoch
            &&*(const unsigned int *)0x01911160==b->token
            &&*(const unsigned short *)(comp+0xD8)==b->pair.season
            &&lookup(b->pair.champions,1)==b->champions&&lookup(b->pair.europe,1)==b->europe;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static int current_histories(int year,fm08_uefa_supercup_history_row rows[3])
{
    static const int uids[3]={1301394,1301396,99000001};int c,w,r;
    const byte *comp,*h,*winner,*runner;
    // Conference has no imported prior history at first initialization.
    // Its committed same-year row distinguishes a completed career season
    // from first-season dataset provenance; do not guess from CL alone.
    for(c=2;c>=0;--c){
        comp=lookup(uids[c],0);if(!comp||*(const unsigned int *)comp!=0x015F6D4Cu)return -1;
        h=*(const byte *const *)(comp+0x2C);
        if(!h)return c==2?0:-1;
        if(*(const unsigned int *)h!=0x0159579Cu||*(const void *const *)(h+0x1C)!=comp)return -1;
        rows[c].season=*(const short *)(h+0x20);
        if(rows[c].season>year)return -1;
        if(c==2&&rows[c].season<year)return 0;
        if(rows[c].season!=year)return -1;
        winner=*(const byte *const *)(h+0x24);runner=*(const byte *const *)(h+0x28);
        if(!winner||!runner||*(const unsigned int *)winner!=0x015A9E0Cu||*(const unsigned int *)runner!=0x015A9E0Cu)return -1;
        w=*(const int *)(winner+0x14);r=*(const int *)(runner+0x14);
        if(w<=0||r<=0||w==r||lookup(w,1)!=winner||lookup(r,1)!=runner)return -1;
        rows[c].winner=w;rows[c].runner=r;
    }
    return 1;
}
static int __cdecl prepare(void *unused,const void *raw,fm08_uefa_supercup_binding *b)
{
    const byte *comp=raw,*h,*cl,*el;fm08_uefa_runtime_full_snapshot *f=NULL;
    fm08_uefa_supercup_pair p={0};fm08_uefa_supercup_history_row histories[3]={{0}};int r=0,year;(void)unused;
    __try {
        if(!canonical(comp)||!fm08_uefa_supercup_initial_seed.count||!fm08_uefa_runtime_ready())return 0;
        if(fm08_uefa_allocation_native_mode()!=1)return 0;
        // Native SuperCup creation can precede EUR_SEEDING initialization and
        // the adoption of the three canonical modern cups. export_full then
        // correctly has no year; this exact untouched fresh window is WAIT,
        // not a corrupt/loaded source. Preserve the stock early build and let
        // the existing post-initial-plan sync bind the reviewed participants.
        if(fm08_uefa_runtime_initial_source_pending()){
            if(fm08_uefa_private_load_control.active||fm08_uefa_private_load_control.generation
                ||fm08_uefa_private_world_load_control.active||fm08_uefa_private_world_load_control.generation
                ||fm08_uefa_private_modern_load_control.active||fm08_uefa_private_modern_load_control.generation)return -1;
            return 0;
        }
        f=malloc(sizeof *f);if(!f)return -1;
        if(!fm08_uefa_runtime_export_full(f,sizeof *f)){free(f);return -1;}
        year=*(const unsigned short *)(comp+0xD8);
        if(year==f->phase_season&&(f->annual_flags&4u)){
            r=current_histories(year,histories);
            if(r>0)r=fm08_uefa_supercup_select_history(f,year,histories,&p);
        }
        if(!r)r=fm08_uefa_supercup_select(f,&fm08_uefa_supercup_initial_seed,year,&p);
        free(f);f=NULL;if(r!=1)return r;
        cl=lookup(1301394,0);el=lookup(1301396,0);
        if(!cl||!el)return -1;
        if(p.source_kind==FM08_SUPERCUP_ACTUAL_FINALS||p.source_kind==FM08_SUPERCUP_NATIVE_HISTORY){
            h=*(const byte *const *)(cl+0x2C);
            if(!h||*(const unsigned int *)h!=0x0159579Cu||*(const void *const *)(h+0x1C)!=cl
                ||*(const short *)(h+0x20)!=p.season||*(const void *const *)(h+0x24)!=lookup(p.champions,1))return -1;
            h=*(const byte *const *)(el+0x2C);
            if(!h||*(const unsigned int *)h!=0x0159579Cu||*(const void *const *)(h+0x1C)!=el
                ||*(const short *)(h+0x20)!=p.season||*(const void *const *)(h+0x24)!=lookup(p.europe,1))return -1;
        }
        b->pair=p;b->champions=lookup(p.champions,1);b->europe=lookup(p.europe,1);
        b->token=*(const unsigned int *)0x01911160;
        if(!b->champions||!b->europe||b->champions==b->europe
            ||*(const unsigned int *)b->champions!=0x015A9E0Cu||*(const unsigned int *)b->europe!=0x015A9E0Cu)return -1;
        return check(NULL,comp,b)?1:-1;
    }__except(EXCEPTION_EXECUTE_HANDLER){if(f)free(f);return -1;}
}
static int __cdecl inspect(void *unused,const void *raw,const fm08_uefa_supercup_binding *b)
{
    const byte *comp=raw,*stage,*seats,*h;const void *a,*z;(void)unused;
    __try {
        if(!check(NULL,comp,b))return -1;
        h=*(const byte *const *)(comp+0x2C);
        if(h){
            if(*(const unsigned int *)h!=0x0159579Cu||*(const void *const *)(h+0x1C)!=comp)return -1;
            if(*(const short *)(h+0x20)>=b->pair.season)return 2;
        }
        if(comp[0xD4]!=1||!*(const void *const *)(comp+0xD0))return -1;
        stage=**(const byte *const *const *)(comp+0xD0);
        if(!stage||*(const unsigned int *)stage!=0x015F6914u||*(const void *const *)(stage+0x30)!=comp
            ||stage[0x18]!=0||*(const short *)(stage+0x3C)!=2)return -1;
        seats=*(const byte *const *)(stage+0x38);if(!seats)return -1;
        a=*(const void *const *)seats;z=*(const void *const *)(seats+8);
        return (a==b->champions&&z==b->europe)||(a==b->europe&&z==b->champions)?1:0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
/* Bounded passive scan: never loads another calendar year. A pre-existing
 * fixture (even unplayed) forbids rebuilding its owning stage. */
static int no_fixture(const byte *comp,int year)
{
    const byte *root=*(const byte *const *)0x01B1FAB8,*history,*manager;
    const void *const *years;int n,cap,i,day,c,k,count,categories=*(const signed char *)0x01B1FB38;
    unsigned int scanned=0;int seen=0;
    if(!root||root[0x5CC]!=1||categories<1||categories>127)return 0;
    history=*(const byte *const *)(root+0x5E0);
    if(!history||*(const unsigned int *)history!=0x015FC470u)return 0;
    n=*(const short *)(history+8);cap=*(const short *)(history+12);years=*(const void *const *const *)(history+4);
    if(n<0||n>301||cap<n||(n&&!years))return 0;
    for(i=-1;i<n;++i){
        manager=i<0?root:years[i];if(!manager)return 0;
        if(*(const unsigned short *)(manager+0x5CA)!=year)continue;
        if(seen++||manager[0x5CC]!=(i<0?1:0))return 0;
        for(day=0;day<366;++day){
            const byte *const *buckets=*(const byte *const *const *)(manager+4*day);if(!buckets)return 0;
            for(c=0;c<categories;++c){
                const byte *a=buckets[c];const byte *const *items;
                if(!a||*(const unsigned int *)a!=0x015FC378u)return 0;
                count=*(const short *)(a+8);cap=*(const short *)(a+12);items=*(const byte *const *const *)(a+4);
                if(count<0||cap<count||(count&&!items)||scanned+(unsigned int)count>1000000u)return 0;
                scanned+=(unsigned int)count;
                for(k=0;k<count;++k)if(!items[k]||*(const void *const *)(items[k]+8)==comp)return 0;
            }
        }
    }
    return seen==1;
}
static int __cdecl refresh(void *unused,void *raw,const fm08_uefa_supercup_binding *b)
{
    byte *comp=raw;(void)unused;
    __try {
        if(!check(NULL,comp,b)||(int)(*(const unsigned int *)0x01B1EE14>>16)!=b->pair.season
            ||inspect(NULL,comp,b)!=0||!no_fixture(comp,b->pair.season))return 0;
        /* Verified original COMP reset owns disposal of old stages/statistics.
         * Original init(0) rebuilds and runs stock callbacks; fixture scheduling
         * is verified separately in runtime. No manually allocated arrays. */
        ((void (__fastcall *)(void *,void *))0x00D77BA0)(comp,NULL);
        ((void (__fastcall *)(void *,void *,int))0x00D7D0F0)(comp,NULL,0);
        fm08_uefa_private_log("UEFA Super Cup season%d source%d verified participants CL%d EL%d; native reset/init owns stage and scheduling\n",
            b->pair.season,b->pair.source_kind,b->pair.champions,b->pair.europe);
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static void __cdecl failure(void *unused,int reason)
{
    (void)unused;fm08_uefa_private_log("UEFA Super Cup binding refused reason%d; game thread held before unsafe continuation\n",reason);
    for(;;)Sleep(100);
}
int __cdecl fm08_uefa_supercup_native_configure(void)
{
    fm08_uefa_supercup_api a={1,NULL,prepare,check,(void (__fastcall *)(void *,void *))0x00E1E900,
        (unsigned int (__fastcall *)(void *,void *,const void **))0x005AAA60,inspect,refresh,failure};
    return fm08_uefa_supercup_configure(&a);
}
static int completed_current(const byte *comp)
{
    const byte *history,*stage,*seats,*winner,*runner,*a,*b;
    fm08_uefa_runtime_status status={0};int year,prior,w,r,x,y;
    if(!canonical(comp))return -1;
    fm08_uefa_runtime_read_status(&status);
    if(status.world_mode!=2||status.last_error||!status.world_epoch)return -1;
    year=*(const unsigned short *)(comp+0xD8);history=*(const byte *const *)(comp+0x2C);
    if(!history)return 0;
    if(*(const unsigned int *)history!=0x0159579Cu||*(const void *const *)(history+0x1C)!=comp)return -1;
    prior=*(const short *)(history+0x20);
    if(prior<1901||prior>year)return -1;
    if(prior<year)return 0;
    winner=*(const byte *const *)(history+0x24);runner=*(const byte *const *)(history+0x28);
    if(!winner||!runner||*(const unsigned int *)winner!=0x015A9E0Cu||*(const unsigned int *)runner!=0x015A9E0Cu
        ||comp[0xD4]!=1||!*(const void *const *)(comp+0xD0))return -1;
    stage=**(const byte *const *const *)(comp+0xD0);
    if(!stage||*(const unsigned int *)stage!=0x015F6914u||*(const void *const *)(stage+0x30)!=comp
        ||stage[0x18]!=0||*(const short *)(stage+0x3C)!=2)return -1;
    seats=*(const byte *const *)(stage+0x38);if(!seats)return -1;
    a=*(const byte *const *)seats;b=*(const byte *const *)(seats+8);
    if(!a||!b||*(const unsigned int *)a!=0x015A9E0Cu||*(const unsigned int *)b!=0x015A9E0Cu)return -1;
    w=*(const int *)(winner+0x14);r=*(const int *)(runner+0x14);x=*(const int *)(a+0x14);y=*(const int *)(b+0x14);
    if(lookup(w,1)!=winner||lookup(r,1)!=runner||lookup(x,1)!=a||lookup(y,1)!=b)return -1;
    return fm08_uefa_supercup_played_pair(year,prior,w,r,x,y);
}
int __cdecl fm08_uefa_supercup_native_sync(void)
{
    const byte *comp;int played;
    __try {
        if(!fm08_uefa_supercup_initial_seed.count||!fm08_uefa_runtime_ready()
            ||fm08_uefa_private_load_control.active||fm08_uefa_private_world_load_control.active
            ||fm08_uefa_private_modern_load_control.active)return 0;
        comp=lookup(1301397,0);if(!comp)return 0;
        // Once the next league phase owns the runtime image, its initial-holder
        // provenance cannot reconstruct the PREVIOUS completed SuperCup source.
        // Validate and preserve that exact native result before source selection.
        played=completed_current(comp);if(played)return played>0?0:-1;
        return fm08_uefa_supercup_sync((void *)comp);
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
