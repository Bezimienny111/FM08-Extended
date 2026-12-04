#include "DomesticPermitInstall.h"
#include <string.h>

static LONG install_claim;
static const unsigned char original_call[5]={0xE8,0x2B,0x61,0x45,0x00};
static const unsigned char person_prefix[12]={0x8B,0x44,0x24,0x04,0x83,0xF8,0xFF,0x8B,0x49,0x38,0x74,0x24};
static const unsigned char team_prefix[5]={0xE9,0xBB,0xBF,0xFF,0xFF};
static const unsigned char club_prefix[16]={0x8B,0x44,0x24,0x04,0x83,0xF8,0xFF,0x74,0x0C,0x89,0x44,0x24,0x04,0x8B,0x49,0x10};
static const unsigned char nation_prefix[16]={0x8B,0x44,0x24,0x04,0x83,0xF8,0xFF,0x74,0x0C,0x89,0x44,0x24,0x04,0x8B,0x49,0x30};
int fm08_domestic_permit_preflight(const unsigned char *image,uint32_t bytes)
{
    const IMAGE_DOS_HEADER *dos;const IMAGE_NT_HEADERS32 *pe;
    if(!image || bytes!=0x1804000u)return 0;
    __try{
        dos=(const IMAGE_DOS_HEADER *)image;
        if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0x40 || dos->e_lfanew>0x1000)return 0;
        pe=(const IMAGE_NT_HEADERS32 *)(image+dos->e_lfanew);
        if(pe->Signature!=IMAGE_NT_SIGNATURE || pe->FileHeader.Machine!=IMAGE_FILE_MACHINE_I386 ||
           pe->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC ||
           pe->OptionalHeader.ImageBase!=0x400000u || pe->OptionalHeader.SizeOfImage!=bytes)return 0;
        return !memcmp(image+0x502340,original_call,sizeof(original_call)) &&
            !memcmp(image+0x821650,person_prefix,sizeof(person_prefix)) &&
            !memcmp(image+0x821640,team_prefix,sizeof(team_prefix)) &&
            !memcmp(image+0x81D4C0,club_prefix,sizeof(club_prefix)) &&
            !memcmp(image+0x821520,nation_prefix,sizeof(nation_prefix));
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
int fm08_domestic_permit_install_before_entry(int on,int held,
    const uint32_t *generation,const unsigned char *ready,
    int (__cdecl *enter)(void),void (__cdecl *leave)(void))
{
    unsigned char *image=(unsigned char *)GetModuleHandleW(NULL),*site=(unsigned char *)0x902340;
    unsigned char patch[5];DWORD prior,ignored;int32_t relative;int result;
    fm08_domestic_permit_binding b;
    if(!on)return 0;
    if(!held || image!=(unsigned char *)0x400000 || !generation || !ready || !enter || !leave)return -2;
    if(!fm08_domestic_permit_preflight(image,0x1804000u))return -3;
    if(InterlockedCompareExchange(&install_claim,1,0))return -4;
    memset(&b,0,sizeof(b));b.database=(void *)0x1B1ECD0;
    b.person_by_index=(fm08_permit_lookup)(uintptr_t)0xC21650;
    b.team_by_uid=(fm08_permit_lookup)(uintptr_t)0xC21640;
    b.club_by_uid=(fm08_permit_lookup)(uintptr_t)0xC1D4C0;
    b.nation_by_uid=(fm08_permit_lookup)(uintptr_t)0xC21520;
    b.packed_date=(const uint32_t *)0x1B1EE14;b.generation=generation;b.world_ready=ready;
    b.transfer_manager=(const void *)0x1923EA8;b.enter=enter;b.leave=leave;
    /* Keep a valid native passthrough even if a later patch/protection step
     * fails. Enable the approval branch only after the complete install. */
    if(!fm08_domestic_permit_wrapper_bind(&b,(fm08_permit_raw_target)(uintptr_t)0xD58470,0))return -5;
    patch[0]=0xE8;relative=(int32_t)((uintptr_t)fm08_domestic_permit_decision_wrapper-(uintptr_t)(site+5));
    memcpy(patch+1,&relative,4);
    if(!VirtualProtect(site,5,PAGE_EXECUTE_READWRITE,&prior))return -6;
    result=-7;
    if(fm08_domestic_permit_preflight(image,0x1804000u)){
        memcpy(site,patch,5);
        if(FlushInstructionCache(GetCurrentProcess(),site,5) && !memcmp(site,patch,5))result=1;
        else{memcpy(site,original_call,5);(void)FlushInstructionCache(GetCurrentProcess(),site,5);result=-8;}
    }
    if(!VirtualProtect(site,5,prior,&ignored) && result==1)result=-9;
    if(result==1 && !fm08_domestic_permit_wrapper_bind(&b,(fm08_permit_raw_target)(uintptr_t)0xD58470,1))result=-10;
    return result;
}
