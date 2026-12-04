#include "Fm08UefaDomesticRulesNative.h"
#include "Fm08UefaDomesticRules.h"
#include "Fm08UefaSummaryCache.h"
#include "Fm08UefaAllocationNative.h"
#include "Fm08UefaRuntime.h"
#include <windows.h>
typedef unsigned char byte;
static const int cup_uids[3]={1301394,1301396,99000001};
static const byte *find_comp(int uid)
{return ((const byte *(__fastcall *)(void *,void *,int))0x00C21500)((void *)0x01B1ECD0,NULL,uid);}
static int __cdecl check(void *ctx,const fm08_uefa_domestic_rules_prepared *p)
{
    fm08_uefa_runtime_status s={0};(void)ctx;
    if(!p||fm08_uefa_allocation_native_mode()!=1)return 0;
    fm08_uefa_runtime_read_status(&s);
    return s.world_epoch==p->source.epoch&&*(const unsigned int *)0x01911160==p->source.token
        &&fm08_uefa_summary_cache_generation_check(p->source.epoch,p->source.token,p->source.generation);
}
static int __cdecl prepare(void *ctx,const void *stage,fm08_uefa_domestic_rules_prepared *out)
{
    fm08_uefa_domestic_rules_prepared p={0};const byte *s=stage,*comp,*nation;int mode,uid,c,result;
    fm08_uefa_allocation_view actual;unsigned int epoch,token;(void)ctx;
    __try{
        mode=fm08_uefa_allocation_native_mode();if(mode!=1)return mode;
        if(!s||*(const unsigned int *)s!=0x015FF21Cu)return 0;
        comp=*(const byte *const *)(s+0x30);if(!comp)return -1;
        uid=*(const int *)(comp+0x14);for(c=0;c<3;++c)if(uid==cup_uids[c])return 0;
        if(uid<=0||find_comp(uid)!=comp)return -1;
        nation=*(const byte *const *)(comp+0x64);
        if(!nation||*(const unsigned int *)nation!=0x015AA73Cu)return 0;
        if(comp[0xE9]!=0||comp[0xF6]==1)return 0;
        if(!fm08_uefa_runtime_read_allocation(&actual,&epoch))return -1;
        token=*(const unsigned int *)0x01911160;
        result=fm08_uefa_rules_cache_prepare(actual.season,*(const int *)(nation+0x14),epoch,token,&p.source);
        if(result!=1)return result;
        /* Exact frozen top-league identity, never infer it from similar names,
         * reserve divisions or whichever domestic table is currently visible. */
        if(p.source.row.league<=0||p.source.row.league!=uid)return 0;
        p.stage=s;p.competition=comp;p.teams=(signed char)s[0x38];
        for(c=0;c<3;++c){p.cups[c]=find_comp(cup_uids[c]);
            if(!p.cups[c]||*(const unsigned int *)p.cups[c]!=0x015F6D4Cu)return -1;}
        if(!check(NULL,&p))return -1;*out=p;return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
static int __cdecl text_ready(void *ctx,const void *object,int *polish)
{
    const byte *comp=object;unsigned int epoch,token,serial;int uid,c;fm08_uefa_runtime_status s={0};(void)ctx;
    __try{
        if(!comp||!polish||fm08_uefa_allocation_native_mode()!=1||*(const unsigned int *)comp!=0x015F6D4Cu)return 0;
        uid=*(const int *)(comp+0x14);for(c=0;c<3&&uid!=cup_uids[c];++c){}
        if(c==3||find_comp(uid)!=comp)return 0;
        fm08_uefa_runtime_read_status(&s);epoch=s.world_epoch;token=*(const unsigned int *)0x01911160;
        serial=(unsigned int)fm08_uefa_summary_publication.generation;
        if(!fm08_uefa_summary_cache_generation_check(epoch,token,serial))return 0;
        *polish=fm08_uefa_summary_publication.polish?1:0;return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
int __cdecl fm08_uefa_domestic_rules_native_configure(void)
{
    fm08_uefa_domestic_rules_api api={0};api.abi=1;api.prepare=prepare;api.check=check;api.text_ready=text_ready;
    api.rules=(fm08_phase_rules_fn)0x00DCB240;api.seed=(fm08_domestic_seed_fn)0x00E1C930;
    api.line=(fm08_phase_line_fn)0x00DD4160;api.format=(fm08_domestic_format_fn)0x00DD52E0;
    api.text=(fm08_domestic_text_fn)0x00F51DA0;api.ref=(fm08_domestic_ref_fn)0x00F55DB0;
    return fm08_uefa_domestic_rules_configure(&api);
}
