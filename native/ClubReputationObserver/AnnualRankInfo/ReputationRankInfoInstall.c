#include "ReputationRankInfoInstall.h"
#include "ReputationRankInfoRuntime.h"
#include "ReputationRankInfoConstructor.h"
#include "RankInfoSites.h"
#include <string.h>

volatile LONG fm08_reputation_rankinfo_install_result;
static unsigned char *trampolines;static LONG prepared,committed;
static void branch(unsigned char *out,unsigned int source,const void *target)
{unsigned int relative=(unsigned int)target-source-5;out[0]=0xE9;memcpy(out+1,&relative,4);}
int __cdecl fm08_reputation_rankinfo_preflight(const unsigned char *image,unsigned int bytes)
{
    static const unsigned char year_clear[6]={0xFF,0x92,0x54,3,0,0},year_return[3]={0xC2,0x10,0};
    const IMAGE_DOS_HEADER *dos;const IMAGE_NT_HEADERS32 *pe;unsigned i;
    if(!image||bytes!=0x1804000u)return 0;dos=(const IMAGE_DOS_HEADER *)image;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<0x40||dos->e_lfanew>0x1000)return 0;
    pe=(const IMAGE_NT_HEADERS32 *)(image+dos->e_lfanew);
    if(pe->Signature!=IMAGE_NT_SIGNATURE||pe->FileHeader.Machine!=IMAGE_FILE_MACHINE_I386
        ||pe->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC||pe->OptionalHeader.ImageBase!=0x400000
        ||pe->OptionalHeader.SizeOfImage!=bytes
        ||*(const unsigned int *)(image+0x15F6D4C-0x400000+0x284)!=0xD73AE0)return 0;
    for(i=0;i<FM08_REP_CHECK_SITES;++i)if(memcmp(image+rank_sites[i].address-0x400000,rank_sites[i].original,32))return 0;
    if(memcmp(image+0xD80944-0x400000,rank_constructor_clear_call,5)||memcmp(image+0xD8095D-0x400000,rank_constructor_return,3))return 0;
    if(memcmp(image+0xD64992-0x400000,year_clear,6)||memcmp(image+0xD64AEA-0x400000,year_return,3))return 0;
    return 1;
}
int __cdecl fm08_reputation_rankinfo_build_trampoline(unsigned int site,unsigned int address,unsigned char *out,unsigned int bytes)
{
    const rank_site *s;if(site>=FM08_REP_PATCH_SITES||!address||!out||bytes<32)return 0;s=&rank_sites[site];
    memcpy(out,s->original,s->prefix);branch(out+s->prefix,address+s->prefix,(void *)(s->address+s->prefix));return 1;
}
static void __cdecl drain_yield(void *unused){(void)unused;Sleep(10);}
int __cdecl fm08_reputation_rankinfo_install_prepare(const fm08_reputation_rankinfo_dispatch_api *a,fm08_rep_call_year year)
{
    fm08_reputation_rankinfo_calls_api calls={0};fm08_reputation_rankinfo_dispatch_api dispatch;
    unsigned char *image=(unsigned char *)GetModuleHandleW(NULL);unsigned i;DWORD old;
    if(prepared||!a||!year||image!=(unsigned char *)0x400000||!fm08_reputation_rankinfo_preflight(image,0x1804000u))return -1;
    if(!fm08_reputation_rankinfo_runtime_configure()||a->owner!=fm08_reputation_rankinfo_runtime_owner())return -2;
    trampolines=VirtualAlloc(NULL,FM08_REP_PATCH_SITES*32,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!trampolines)return -3;
    for(i=0;i<FM08_REP_PATCH_SITES;++i)if(!fm08_reputation_rankinfo_build_trampoline(i,(unsigned int)(trampolines+32*i),trampolines+32*i,32))return -4;
    if(!VirtualProtect(trampolines,FM08_REP_PATCH_SITES*32,PAGE_EXECUTE_READ,&old)||!FlushInstructionCache(GetCurrentProcess(),trampolines,FM08_REP_PATCH_SITES*32))return -5;
    calls.abi=1;calls.gate.abi=1;calls.gate.context=a->context;calls.gate.owner=a->owner;calls.gate.frame=a->frame;calls.gate.yield=drain_yield;
    calls.lookup=(fm08_rep_call_one)(trampolines+32);calls.replace=(fm08_rep_call_one)(trampolines+64);
    calls.clear=(fm08_rep_call_zero)(trampolines+96);calls.teardown=(fm08_rep_call_zero)(trampolines+128);calls.year=year;calls.hold=a->hold;
    if(!fm08_reputation_rankinfo_calls_configure(&calls))return -6;
    if(!fm08_reputation_rankinfo_constructor_configure(a->owner,(fm08_rep_original_constructor)(trampolines+160),a->hold))return -7;
    dispatch=*a;dispatch.original=(fm08_rep_original_query)trampolines;
    if(!fm08_reputation_rankinfo_dispatch_configure(&dispatch))return -7;
    InterlockedExchange(&prepared,1);return 1;
}
int __cdecl fm08_reputation_rankinfo_install_commit(void)
{
    const void *targets[FM08_REP_PATCH_SITES]={(void *)fm08_reputation_rankinfo_dispatch,(void *)fm08_reputation_rankinfo_lookup,
        (void *)fm08_reputation_rankinfo_replace,(void *)fm08_reputation_rankinfo_clear,(void *)fm08_reputation_rankinfo_teardown,
        (void *)fm08_reputation_rankinfo_constructor};
    DWORD protection[FM08_REP_PATCH_SITES],ignored;unsigned i,opened=0,changed=0;unsigned char patch[5];int result=-8;
    if(!prepared||InterlockedCompareExchange(&committed,1,0))return -8;
    /* YEAR belongs to the existing guard now. Recheck all new sites before
     * making any writable; a trace module on the getter is not compatible. */
    for(i=0;i<FM08_REP_PATCH_SITES;++i)if(memcmp((const void *)rank_sites[i].address,rank_sites[i].original,32))goto done;
    for(i=0;i<FM08_REP_PATCH_SITES;++i){
        if(!VirtualProtect((void *)rank_sites[i].address,5,PAGE_EXECUTE_READWRITE,&protection[i]))goto rollback;
        ++opened;
    }
    for(i=0;i<FM08_REP_PATCH_SITES;++i){
        branch(patch,rank_sites[i].address,targets[i]);memcpy((void *)rank_sites[i].address,patch,5);++changed;
        if(!FlushInstructionCache(GetCurrentProcess(),(const void *)rank_sites[i].address,5)
            ||memcmp((const void *)rank_sites[i].address,patch,5))goto rollback;
    }
    result=1;goto restore;
rollback:
    while(changed){--changed;memcpy((void *)rank_sites[changed].address,rank_sites[changed].original,5);
        if(!FlushInstructionCache(GetCurrentProcess(),(const void *)rank_sites[changed].address,5))result=-9;}
restore:
    while(opened){--opened;if(!VirtualProtect((void *)rank_sites[opened].address,5,protection[opened],&ignored))result=-10;}
done:
    InterlockedExchange(&fm08_reputation_rankinfo_install_result,result);return result;
}
