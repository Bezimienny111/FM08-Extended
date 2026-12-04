#include "ReputationInstall.h"
#include "../UefaModern/Fm08UefaPrivateLoad.h"
#include <string.h>
fm08_rep_observer fm08_reputation_events;
volatile LONG fm08_reputation_install_result;
static LONG claimed;
static const unsigned char original[]={0x66,0x8b,0x44,0x24,0x04,0x66,0x89,0x41,0x70,0xc2,0x04,0x00};
int fm08_rep_preflight(const unsigned char *image,uint32_t size)
{
    const IMAGE_DOS_HEADER *dos;const IMAGE_NT_HEADERS32 *pe;
    if(!image || size!=0x1804000u)return 0;
    dos=(const IMAGE_DOS_HEADER *)image;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0x40 || dos->e_lfanew>0x1000)return 0;
    pe=(const IMAGE_NT_HEADERS32 *)(image+dos->e_lfanew);
    return pe->Signature==IMAGE_NT_SIGNATURE && pe->FileHeader.Machine==IMAGE_FILE_MACHINE_I386
        && pe->OptionalHeader.Magic==IMAGE_NT_OPTIONAL_HDR32_MAGIC
        && pe->OptionalHeader.ImageBase==0x400000 && pe->OptionalHeader.SizeOfImage==size
        && !memcmp(image+0x89cfa0,original,sizeof(original));
}
int fm08_rep_install_at_startup(void)
{
    unsigned char *image=(unsigned char *)GetModuleHandleW(NULL),*site;
    fm08_rep_binding b;DWORD prior,ignored;unsigned char branch[5];uint32_t relative;
    if(InterlockedCompareExchange(&claimed,0,0))return -1;
    if(image!=(unsigned char *)0x400000 || !fm08_rep_preflight(image,0x1804000u))return -2;
    if(InterlockedCompareExchange(&claimed,1,0))return -1;
    /* This diagnostic admits ONLY generation1 after a completed enhanced load.
     * Later loads are refused instead of mixing careers in the event stream. */
    fm08_rep_initialize(&fm08_reputation_events,1);
    b.observer=&fm08_reputation_events;b.packed_date=(const uint32_t *)0x1b1ee14;
    b.generation=&fm08_uefa_private_modern_load_control.generation;
    b.load_phase=&fm08_uefa_private_modern_load_control.phase;
    b.load_active=&fm08_uefa_private_modern_load_control.active;
    fm08_rep_bind(&b,0xc9cfa5);site=image+0x89cfa0;
    branch[0]=0xe9;relative=(uint32_t)((uintptr_t)fm08_rep_entry-(uintptr_t)(site+5));
    memcpy(branch+1,&relative,4);
    if(!VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&prior))return -3;
    memcpy(site,branch,5);
    if(!FlushInstructionCache(GetCurrentProcess(),site,5) || memcmp(site,branch,5)){
        memcpy(site,original,5);(void)FlushInstructionCache(GetCurrentProcess(),site,5);
        (void)VirtualProtect(site,5,prior,&ignored);fm08_reputation_events.enabled=0;return -4;
    }
    if(!VirtualProtect(site,5,prior,&ignored)){fm08_reputation_events.enabled=0;return -5;}
    return 1;
}
