#include "RankInfoQueryTraceInstall.h"
#include "../../UefaModern/Fm08UefaPrivateLoad.h"
#include <string.h>
volatile LONG fm08_rankinfo_query_trace_install_result;
static LONG claimed;
static const unsigned char expected[]={0x83,0xEC,0x20,0x53,0x55,0x8B,0x6C,0x24,0x34,0x85,0xED,0x8B,0xD9,0x57,0x89,0x5C,
    0x24,0x14,0x74,0x20,0x8A,0x83,0x04,0x02,0x00,0x00,0x3C,0xFF,0x7E,0x16,0x8B,0x7C};
/* Generated/checked against pinned original bytes before any package build. */
int __cdecl fm08_rank_query_trace_preflight(const unsigned char *image,uint32_t bytes)
{
    const IMAGE_DOS_HEADER *dos;const IMAGE_NT_HEADERS32 *pe;
    if(!image||bytes!=0x1804000u)return 0;dos=(const IMAGE_DOS_HEADER *)image;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<0x40||dos->e_lfanew>0x1000)return 0;
    pe=(const IMAGE_NT_HEADERS32 *)(image+dos->e_lfanew);
    return pe->Signature==IMAGE_NT_SIGNATURE&&pe->FileHeader.Machine==IMAGE_FILE_MACHINE_I386
        &&pe->OptionalHeader.Magic==IMAGE_NT_OPTIONAL_HDR32_MAGIC&&pe->OptionalHeader.ImageBase==0x400000
        &&pe->OptionalHeader.SizeOfImage==bytes
        &&*(const uint32_t *)(image+0x15F6D4C-0x400000+0x284)==0xD73AE0
        &&!memcmp(image+0xD73AE0-0x400000,expected,sizeof expected);
}
int __cdecl fm08_rank_query_trace_install_at_startup(void)
{
    unsigned char *image=(unsigned char *)GetModuleHandleW(NULL),*site;fm08_rank_query_trace_binding b;
    DWORD old,ignored;unsigned char branch[5];uint32_t relative;
    if(InterlockedCompareExchange(&claimed,0,0))return -1;
    if(image!=(unsigned char *)0x400000||!fm08_rank_query_trace_preflight(image,0x1804000u))return -2;
    if(InterlockedCompareExchange(&claimed,1,0))return -1;
    b.date=(const uint32_t *)0x1B1EE14;b.token=(const uint32_t *)0x1911160;
    b.generation=&fm08_uefa_private_modern_load_control.generation;b.phase=&fm08_uefa_private_modern_load_control.phase;
    b.active=&fm08_uefa_private_modern_load_control.active;b.load_thread=&fm08_uefa_private_modern_load_control.thread;
    b.epoch=&fm08_uefa_private_modern_load_control.epoch;
    if(!fm08_rank_query_trace_bind(&b,0xD73AE5))return -3;
    site=image+0xD73AE0-0x400000;branch[0]=0xE9;relative=(uint32_t)((uintptr_t)fm08_rank_query_trace_entry-(uintptr_t)(site+5));memcpy(branch+1,&relative,4);
    if(!VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&old))return -4;
    memcpy(site,branch,5);
    if(!FlushInstructionCache(GetCurrentProcess(),site,5)||memcmp(site,branch,5)){
        memcpy(site,expected,5);(void)FlushInstructionCache(GetCurrentProcess(),site,5);
        (void)VirtualProtect(site,5,old,&ignored);fm08_rankinfo_query_trace.enabled=0;return -5;
    }
    if(!VirtualProtect(site,5,old,&ignored)){fm08_rankinfo_query_trace.enabled=0;return -6;}return 1;
}
