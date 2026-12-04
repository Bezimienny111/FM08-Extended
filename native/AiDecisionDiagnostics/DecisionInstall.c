#include "DecisionInstall.h"
#include <string.h>
#include <limits.h>
typedef char ai_control_size[sizeof(fm08_ai_diagnostic_control)==44?1:-1];
typedef char ai_context_size[sizeof(fm08_ai_context)==32?1:-1];
typedef char ai_event_size[sizeof(fm08_ai_event)==52?1:-1];
__declspec(dllexport) fm08_ai_collector fm08_ai_events;
__declspec(dllexport) fm08_ai_diagnostic_control fm08_ai_control={FM08_AI_CONTROL_ABI,sizeof(fm08_ai_control)};
static LONG install_claim;
static const unsigned char screen_call[5]={0xE8,0x98,0xA6,0x4E,0x00};
static const unsigned char pending_call[5]={0xE8,0x90,0xD2,0xFD,0xFF};
static const unsigned char person_lookup[12]={0x8B,0x44,0x24,0x04,0x83,0xF8,0xFF,0x8B,0x49,0x38,0x74,0x24};
static const unsigned char team_lookup[5]={0xE9,0xBB,0xBF,0xFF,0xFF};
int fm08_ai_diagnostic_preflight(const unsigned char *image,uint32_t size)
{
    IMAGE_DOS_HEADER *dos;IMAGE_NT_HEADERS32 *pe;
    if(!image || size!=0x1804000u)return 0;
    dos=(IMAGE_DOS_HEADER *)image;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0x40 || dos->e_lfanew>0x1000)return 0;
    pe=(IMAGE_NT_HEADERS32 *)(image+dos->e_lfanew);
    if(pe->Signature!=IMAGE_NT_SIGNATURE || pe->FileHeader.Machine!=IMAGE_FILE_MACHINE_I386
        || pe->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC
        || pe->OptionalHeader.ImageBase!=0x400000 || pe->OptionalHeader.SizeOfImage!=size)return 0;
    return !memcmp(image+0xC223,screen_call,5) && !memcmp(image+0x5015FB,pending_call,5)
        && !memcmp(image+0x821650,person_lookup,sizeof person_lookup)
        && !memcmp(image+0x821640,team_lookup,sizeof team_lookup);
}
void __cdecl fm08_ai_diagnostic_disable(void)
{
    InterlockedExchange(&fm08_ai_control.gate,0);
    fm08_ai_events.enabled=0;fm08_ai_control.world_token=0;
    InterlockedExchange(&fm08_ai_control.phase,0);
}
int __cdecl fm08_ai_generation_begin(uint32_t generation)
{
    if(generation && generation==fm08_ai_control.generation && fm08_ai_control.phase==1
        && fm08_ai_control.gate==0)
        return InterlockedCompareExchange(&fm08_ai_control.in_flight,0,0)==0?1:0;
    fm08_ai_diagnostic_disable();
    if(!generation || generation==UINT_MAX || generation<=fm08_ai_control.generation){
        InterlockedIncrement(&fm08_ai_control.invalid_transitions);return -1;
    }
    fm08_ai_control.generation=generation;
    InterlockedIncrement(&fm08_ai_control.transitions);
    InterlockedExchange(&fm08_ai_control.phase,1);
    return InterlockedCompareExchange(&fm08_ai_control.in_flight,0,0)==0?1:0;
}
int __cdecl fm08_ai_generation_ready(uint32_t generation,uint32_t token,int stable)
{
    if(stable && generation==fm08_ai_control.generation && token && token==fm08_ai_control.world_token
        && fm08_ai_control.phase==2 && fm08_ai_control.gate==1)return 1;
    if(!stable){InterlockedExchange(&fm08_ai_control.gate,0);fm08_ai_events.enabled=0;return 0;}
    if(!token || fm08_ai_control.phase!=1 || generation!=fm08_ai_control.generation
        || !generation){fm08_ai_diagnostic_disable();InterlockedIncrement(&fm08_ai_control.invalid_transitions);return -1;}
    if(InterlockedCompareExchange(&fm08_ai_control.in_flight,0,0)!=0)return 0;
    /* Gate remains closed. Any entrant holding an old sampled generation will
     * reject it after incrementing its lease counter; no state is read first. */
    fm08_ai_initialize(&fm08_ai_events,generation);fm08_ai_control.world_token=token;
    InterlockedExchange(&fm08_ai_control.phase,2);
    InterlockedExchange(&fm08_ai_control.gate,1);return 1;
}
int __cdecl fm08_ai_observation_acquire(void)
{
    uint32_t generation=fm08_ai_control.generation;LONG active;
    if(!generation || fm08_ai_control.gate!=1 || fm08_ai_control.phase!=2)return 0;
    active=InterlockedCompareExchange(&fm08_ai_control.in_flight,0,0);
    if(active<0 || active>=1024 || InterlockedCompareExchange(&fm08_ai_control.in_flight,active+1,active)!=active){
        InterlockedIncrement(&fm08_ai_control.admission_drops);return 0;
    }
    MemoryBarrier();
    if(fm08_ai_control.gate!=1 || fm08_ai_control.phase!=2 || generation!=fm08_ai_control.generation){
        InterlockedDecrement(&fm08_ai_control.in_flight);InterlockedIncrement(&fm08_ai_control.admission_drops);return 0;
    }
    return 1;
}
void __cdecl fm08_ai_observation_release(void)
{InterlockedDecrement(&fm08_ai_control.in_flight);}
int fm08_ai_diagnostic_install_before_entry(int enabled,int entry_held)
{
    unsigned char *image=(unsigned char *)GetModuleHandleW(NULL);
    unsigned char *sites[2]={(unsigned char *)0x40C223,(unsigned char *)0x9015FB};
    fm08_ai_raw_target targets[2]={fm08_ai_screen_wrapper,fm08_ai_pending_wrapper};
    const unsigned char *originals[2]={screen_call,pending_call};
    unsigned char patches[2][5];DWORD prior[2],ignored;uint32_t i,protected_count=0;
    int32_t relative;int result=-1;fm08_ai_wrapper_binding b;
    if(!enabled)return 0;
    if(!entry_held || image!=(unsigned char *)0x400000)return -2;
    if(!fm08_ai_diagnostic_preflight(image,0x1804000u))return -3;
    if(InterlockedCompareExchange(&install_claim,1,0))return -4;
    memset(&b,0,sizeof b);memset(&fm08_ai_events,0,sizeof fm08_ai_events);
    fm08_ai_events.abi=FM08_AI_ABI;fm08_ai_events.bytes=sizeof fm08_ai_events;
    b.collector=&fm08_ai_events;b.packed_date=(const uint32_t *)0x01B1EE14;
    b.generation=(const uint32_t *)&fm08_ai_control.generation;b.database=(void *)0x01B1ECD0;
    b.person_by_index=(fm08_ai_lookup)(uintptr_t)0xC21650;b.team_by_uid=(fm08_ai_lookup)(uintptr_t)0xC21640;
    b.screen_target=(fm08_ai_raw_target)(uintptr_t)0x8F68C0;b.pending_target=(fm08_ai_raw_target)(uintptr_t)0x8DE890;
    b.enter=fm08_ai_observation_acquire;b.leave=fm08_ai_observation_release;
    fm08_ai_wrapper_bind(&b);fm08_ai_diagnostic_disable();
    for(i=0;i<2;++i){
        patches[i][0]=0xE8;relative=(int32_t)((uintptr_t)targets[i]-(uintptr_t)(sites[i]+5));
        memcpy(patches[i]+1,&relative,4);
        if(!VirtualProtect(sites[i],5,PAGE_EXECUTE_READWRITE,&prior[i])){result=-5;goto restore_protection;}
        ++protected_count;
    }
    if(!fm08_ai_diagnostic_preflight(image,0x1804000u)){result=-6;goto restore_protection;}
    for(i=0;i<2;++i)memcpy(sites[i],patches[i],5);
    for(i=0;i<2;++i)if(!FlushInstructionCache(GetCurrentProcess(),sites[i],5) || memcmp(sites[i],patches[i],5)){
        uint32_t n;for(n=0;n<2;++n){memcpy(sites[n],originals[n],5);(void)FlushInstructionCache(GetCurrentProcess(),sites[n],5);}
        result=-7;goto restore_protection;
    }
    InterlockedExchange(&fm08_ai_control.installed,1);result=1;
restore_protection:
    for(i=0;i<protected_count;++i)if(!VirtualProtect(sites[i],5,prior[i],&ignored) && result==1)result=-8;
    if(result!=1)fm08_ai_diagnostic_disable();
    return result;
}
