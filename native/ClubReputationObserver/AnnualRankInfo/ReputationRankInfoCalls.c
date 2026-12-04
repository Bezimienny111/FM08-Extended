#include "ReputationRankInfoCalls.h"
#include "ReputationRankInfoConstructor.h"
#include <windows.h>
#include <intrin.h>
#pragma intrinsic(_ReturnAddress)
#include <string.h>

static fm08_reputation_rankinfo_calls_api api;static int configured;
/* These are the original mutator's own incoming COMP arguments,not a lookup
 * through a possibly changing database. Foreign COMP caches are stock. */
static int selected_comp(const void *comp)
{int uid;if(!comp)return 0;uid=*(const int *)((const unsigned char *)comp+0x14);return uid==1301394||uid==1301396||uid==99000001;}
int __cdecl fm08_reputation_rankinfo_calls_configure(const fm08_reputation_rankinfo_calls_api *a)
{
    if(configured||!a||a->abi!=1||a->gate.abi!=1||!a->gate.owner||!a->gate.frame||!a->gate.yield
        ||!a->lookup||!a->replace||!a->clear||!a->teardown||!a->year||!a->hold)return 0;
    api=*a;configured=1;return 1;
}
__declspec(noreturn) static void held(int kind)
{
    if(configured)api.hold(-240,kind);
    /* A misbehaving hold callback is never permission to resume old pointers. */
    for(;;)Sleep(10);
}
/* All originals are ABI-typed. Save their entire EAX result and LastError
 * across bookkeeping. Original exceptions propagate with admission closed. */
#define GUARDED(kind,call) \
    DWORD before=GetLastError(),after;unsigned int native_result=0;int entered,normal=0; \
    if(!configured)held(kind); \
    entered=fm08_reputation_rankinfo_gate_enter(&api.gate,kind); \
    if(entered<0){SetLastError(before);held(kind);} \
    SetLastError(before); \
    __try{native_result=(call);normal=1;} \
    __finally{after=GetLastError(); \
        if(entered==1&&fm08_reputation_rankinfo_gate_leave(&api.gate,normal)!=1&&normal){SetLastError(after);held(kind);} \
        SetLastError(after);} \
    return native_result

unsigned int __fastcall fm08_reputation_rankinfo_lookup(void *self,void *unused,unsigned int year)
{(void)unused;GUARDED(FM08_REP_LOOKUP,api.lookup(self,NULL,year));}
unsigned int __fastcall fm08_reputation_rankinfo_replace(void *self,void *unused,unsigned int value)
{(void)unused;GUARDED(FM08_REP_REPLACE,api.replace(self,NULL,value));}
unsigned int __fastcall fm08_reputation_rankinfo_clear(void *self,void *unused)
{
    DWORD constructor_error=GetLastError();int construction=fm08_reputation_rankinfo_constructor_clear(self,(unsigned int)_ReturnAddress());
    (void)unused;SetLastError(constructor_error);if(construction)return api.clear(self,NULL);
    if(configured&&!selected_comp(self))return api.clear(self,NULL);
    {GUARDED(FM08_REP_CLEAR,api.clear(self,NULL));}
}
unsigned int __fastcall fm08_reputation_rankinfo_teardown(void *self,void *unused)
{(void)unused;GUARDED(FM08_REP_TEARDOWN,api.teardown(self,NULL));}
unsigned int __fastcall fm08_reputation_rankinfo_year(void *self,void *unused,void *comp,unsigned int a,unsigned int b,unsigned int c)
{
    unsigned int value;DWORD error=GetLastError();(void)unused;
    if(configured&&fm08_reputation_rankinfo_initial_year_call(self,comp,a,b,c,api.year,&value))return value;
    SetLastError(error);if(configured&&!selected_comp(comp))return api.year(self,NULL,comp,a,b,c);
    {GUARDED(FM08_REP_YEAR,api.year(self,NULL,comp,a,b,c));}
}
int __cdecl fm08_reputation_rankinfo_calls_warm(unsigned int caller)
{return configured&&fm08_reputation_rankinfo_gate_warm(&api.gate,caller);}
int __cdecl fm08_reputation_rankinfo_calls_reader(void)
{return configured&&fm08_reputation_rankinfo_gate_reader(&api.gate);}
fm08_reputation_rankinfo_owner *__cdecl fm08_reputation_rankinfo_calls_owner(void)
{return configured?api.gate.owner:NULL;}
