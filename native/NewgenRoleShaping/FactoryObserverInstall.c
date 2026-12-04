#include "FactoryObserverInstall.h"
#include <string.h>

fm08_newgen_factory_observer fm08_newgen_factory_events;
static LONG installed;
void fm08_newgen_factory_observer_bind(fm08_newgen_factory_observer *,const uint32_t *,uint32_t);
void fm08_newgen_factory_observer_entry(void);
void fm08_newgen_registration_bind(uint32_t,uint32_t,uint32_t,uint32_t);
void fm08_newgen_register_first(void);
void fm08_newgen_register_second(void);
void fm08_newgen_register_third(void);

static const struct { uint32_t start, call; unsigned char bytes[28]; } registration_sites[] = {
    { 0x883F0Au, 0x883F21u, {0x8B,0xE8,0x8B,0x45,0x00,0x6A,0x01,0x56,0x8B,0xCD,0x89,0x6C,0x24,0x24,0xFF,0x90,0xA4,0x02,0x00,0x00,0x50,0x8B,0xCB,0xE8,0x5A,0xBA,0xFF,0xFF} },
    { 0x8840BAu, 0x8840D0u, {0x8B,0xF8,0x8B,0x17,0x6A,0x01,0x56,0x8B,0xCF,0x89,0x7C,0x24,0x24,0xFF,0x92,0xA4,0x02,0x00,0x00,0x50,0x8B,0xCD,0xE8,0xAB,0xB8,0xFF,0xFF} },
    { 0x8843B4u, 0x8843C8u, {0x8B,0x10,0x6A,0x00,0x56,0x8B,0xC8,0x89,0x44,0x24,0x24,0xFF,0x92,0xA4,0x02,0x00,0x00,0x50,0x8B,0xCF,0xE8,0xB3,0xB5,0xFF,0xFF} }
};
static void (*const registration_entries[])(void) = {
    fm08_newgen_register_first, fm08_newgen_register_second, fm08_newgen_register_third
};


int fm08_newgen_factory_observer_preflight(const unsigned char *image,uint32_t size)
{
    static const unsigned char tail[6]={0x8B,0x46,0x04,0x8B,0x48,0x04};
    static const uint32_t calls[]={0x8828F8,0x882957,0x8829A7,0x8829F7,
        0x882A47,0x882A97,0x882AE9,0x882B37,0x883BC8,0x883F05,
        0x8840B5,0x8843AF,0x884491};
    uint32_t i,offset;
    int32_t relative;
    if(!image || size!=0x1804000u)return 0;
    if(memcmp(image+0x482523,tail,sizeof tail))return 0;
    for(i=0;i<sizeof calls/sizeof calls[0];++i){
        offset=calls[i]-0x400000u;
        if(image[offset]!=0xE8)return 0;
        memcpy(&relative,image+offset+1,4);
        if(calls[i]+5+(uint32_t)relative!=0x881BC0u)return 0;
    }
    for(i=0;i<sizeof registration_sites/sizeof registration_sites[0];++i) {
        uint32_t start=registration_sites[i].start;
        if(memcmp(image+start-0x400000u,registration_sites[i].bytes,
                  registration_sites[i].call+5-start)) return 0;
    }
    if(memcmp(image+0x47FB54,"\xC2\x0C\x00",3)) return 0;
    return 1;
}

static int install_branch(unsigned char *site,uintptr_t target,unsigned char opcode,SIZE_T bytes)
{
    unsigned char patch[6]={0,0,0,0,0,0x90};
    uint32_t relative=(uint32_t)(target-(uintptr_t)(site+5));
    DWORD prior,ignored;
    BOOL flushed;
    patch[0]=opcode;
    memcpy(patch+1,&relative,4);
    if(!VirtualProtect(site,bytes,PAGE_EXECUTE_READWRITE,&prior)) return 0;
    memcpy(site,patch,bytes);
    flushed=FlushInstructionCache(GetCurrentProcess(),site,bytes);
    if(!VirtualProtect(site,bytes,prior,&ignored)) return 0;
    return flushed && !memcmp(site,patch,bytes);
}

int fm08_newgen_factory_observer_install_before_entry(void)
{
    unsigned char *image=(unsigned char *)GetModuleHandleW(NULL);
    IMAGE_DOS_HEADER *dos;
    IMAGE_NT_HEADERS32 *pe;
    uint32_t i;
    if(InterlockedCompareExchange(&installed,0,0)!=0)return -1;
    /* Full EXE SHA and owned-startup timing are enforced by the existing host.
     * Independently refuse a relocated/foreign image or changed hook/callsite. */
    if(image!=(unsigned char *)0x400000)return -2;
    dos=(IMAGE_DOS_HEADER *)image;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0x40 || dos->e_lfanew>0x1000)return -3;
    pe=(IMAGE_NT_HEADERS32 *)(image+dos->e_lfanew);
    if(pe->Signature!=IMAGE_NT_SIGNATURE || pe->FileHeader.Machine!=IMAGE_FILE_MACHINE_I386
       || pe->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC
       || pe->OptionalHeader.ImageBase!=0x400000
       || !fm08_newgen_factory_observer_preflight(image,pe->OptionalHeader.SizeOfImage))return -4;
    if(InterlockedCompareExchange(&installed,-10,0)!=0)return -1;
    memset(&fm08_newgen_factory_events,0,sizeof fm08_newgen_factory_events);
    fm08_newgen_factory_events.abi=FM08_NEWGEN_OBSERVER_ABI;
    fm08_newgen_factory_events.bytes=sizeof fm08_newgen_factory_events;
    fm08_newgen_factory_observer_bind(&fm08_newgen_factory_events,
        (const uint32_t *)0x1B1EE14,0x882529);
    fm08_newgen_registration_bind(0x87F980,0x883F26,0x8840D5,0x8843CD);
    if(!install_branch((unsigned char *)0x882523,(uintptr_t)fm08_newgen_factory_observer_entry,0xE9,6)) return -5;
    for(i=0;i<sizeof registration_sites/sizeof registration_sites[0];++i)
        if(!install_branch((unsigned char *)registration_sites[i].call,
                           (uintptr_t)registration_entries[i],0xE8,5)) return -6;
    fm08_newgen_factory_events.enabled=1;
    InterlockedExchange(&installed,1);
    return 1;
}
