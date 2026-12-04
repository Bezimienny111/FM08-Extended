#include "Fm08UefaSummaryNative.h"
#include "Fm08UefaSummaryCache.h"
#include "Fm08UefaAllocationNative.h"
#include "Fm08UefaRuntime.h"
#include <windows.h>
typedef unsigned char byte;
static int __cdecl mode(void *ctx){(void)ctx;return fm08_uefa_allocation_native_mode();}
static int __cdecl check(void *ctx,const fm08_uefa_summary_prepared *p)
{
    fm08_uefa_runtime_status status={0};
    if(!p||mode(ctx)!=1)return 0;fm08_uefa_runtime_read_status(&status);
    return status.world_epoch==p->epoch&&*(const unsigned int *)0x01911160==p->token
        &&fm08_uefa_summary_cache_check(p);
}
static int __cdecl prepare(void *ctx,int season,int nation,fm08_uefa_summary_prepared *out)
{
    fm08_uefa_runtime_status status={0};unsigned int token;int result;
    (void)ctx;__try{
        if(mode(NULL)!=1)return -1;fm08_uefa_runtime_read_status(&status);
        token=*(const unsigned int *)0x01911160;
        result=fm08_uefa_summary_cache_prepare(season,nation,status.world_epoch,token,out);
        if(result!=1)return result;return check(NULL,out)?1:-1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
static const void *__cdecl team(void *ctx,int uid)
{
    const byte *value;(void)ctx;
    value=((const byte *(__fastcall *)(void *,void *,int))0x00C21640)((void *)0x01B1ECD0,NULL,uid);
    return value&&*(const unsigned int *)value==0x015A9E0Cu&&*(const int *)(value+0x14)==uid?value:NULL;
}
static const void *__cdecl competition(void *ctx,int uid)
{
    const byte *value;(void)ctx;
    value=((const byte *(__fastcall *)(void *,void *,int))0x00C21500)((void *)0x01B1ECD0,NULL,uid);
    return value&&*(const unsigned int *)value==0x015F6D4Cu&&*(const int *)(value+0x14)==uid?value:NULL;
}
int __cdecl fm08_uefa_summary_native_configure(void)
{
    fm08_uefa_summary_transport_api api={0};api.abi=1;api.mode=mode;api.prepare=prepare;api.check=check;
    api.team=team;api.competition=competition;
    api.panel_vtable=(const void *)0x0156E9A4;api.nation_vtable=(const void *)0x015AA73C;api.source_array_vtable=(const void *)0x0161099C;
    api.render=(fm08_summary_render_fn)0x009C7C50;api.text=(fm08_summary_text_fn)0x00F51DA0;
    return fm08_uefa_summary_transport_configure(&api);
}
