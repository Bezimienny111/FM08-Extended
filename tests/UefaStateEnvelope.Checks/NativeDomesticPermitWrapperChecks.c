#define main fm08_owned_resolver_fixture_checks
#include "NativeDomesticPermitResolverChecks.c"
#undef main
#include "../../native/EnglandDomesticPermit/DomesticPermitWrapper.h"

__declspec(align(16)) static byte host_fx[512],before_fx[512],after_fx[512],native_fx[512];
static uint32_t host_esp,entry_esp,after_esp,before_flags,after_flags,native_flags;
static uint32_t after_regs[8],native_regs[8],after_error,native_error,native_return,native_calls;
static uint32_t call_site=0x902340;
static int lease_entered,lease_left,lease_allow;
static int __cdecl enter_fixture(void){++lease_entered;return lease_allow;}
static void __cdecl leave_fixture(void){++lease_left;SetLastError(0x55555555);}

__declspec(naked) static void native_fixture(void)
{
    __asm{
        pushfd
        pushad
        mov eax,[esp+36]
        mov native_return,eax
        mov esi,esp
        mov edi,offset native_regs
        mov ecx,8
        cld
        rep movsd
        mov eax,[esp+32]
        mov native_flags,eax
        mov eax,fs:[34h]
        mov native_error,eax
        fxsave native_fx
        popad
        popfd
        mov eax,native_calls
        lea eax,[eax+1]
        mov native_calls,eax
        mov eax,10203040h
        mov fs:[34h],eax
        mov eax,0ABCDEF55h
        mov ecx,11223344h
        mov edx,0CAFEBABEh
        ret 16
    }
}
__declspec(naked) static void continuation_fixture(void)
{
    __asm{
        pushfd
        pushad
        lea eax,[esp+36]
        mov after_esp,eax
        mov esi,esp
        mov edi,offset after_regs
        mov ecx,8
        cld
        rep movsd
        mov eax,[esp+32]
        mov after_flags,eax
        mov eax,fs:[34h]
        mov after_error,eax
        fxsave after_fx
        fxrstor host_fx
        mov esp,host_esp
        popad
        popfd
        ret
    }
}
__declspec(naked) static void invoke_fixture(void)
{
    __asm{
        pushfd
        pushad
        mov host_esp,esp
        fxsave host_fx
        sub esp,0B0h
        mov entry_esp,esp
        mov edi,esp
        mov esi,offset frame
        mov ecx,44
        cld
        rep movsd
        add esp,4
        fninit
        fld1
        fldpi
        pcmpeqd xmm0,xmm0
        mov eax,1234ABCDh
        mov fs:[34h],eax
        mov eax,12345678h
        mov edx,0DDDDDDDDh
        mov ebx,0BBBBBBBBh
        mov ebp,0EEEEEEEEh
        mov esi,offset pending
        mov ecx,offset rules
        mov edi,0FFFFFFFFh
        std
        stc
        pushfd
        pop before_flags
        fxsave before_fx
        jmp dword ptr call_site
    }
}
static void call_code(byte *destination,void (*target)(void),byte opcode)
{
    int delta=(int)((byte *)target-(destination+5));destination[0]=opcode;memcpy(destination+1,&delta,4);
}
int main(void)
{
    const fm08_domestic_permit_counts *c;volatile unsigned layout_bytes=sizeof(fm08_domestic_permit_view);
    CHECK(layout_bytes==56);
    CHECK(VirtualAlloc((void *)0x900000,0x10000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE)==(void *)0x900000);
    call_code((byte *)0x902340,fm08_domestic_permit_decision_wrapper,0xE8);
    call_code((byte *)0x902345,continuation_fixture,0xE9);
    CHECK(FlushInstructionCache(GetCurrentProcess(),(void *)0x902340,10));
    setup();native_calls=0;
    CHECK(fm08_domestic_permit_wrapper_bind(&binding,native_fixture,1));
    invoke_fixture();c=fm08_domestic_permit_wrapper_counts();
    CHECK(native_calls==0 && c->approved==1 && c->deferred==0 && c->unresolved==0);
    CHECK(c->sample_lock==0 && c->sample_serial==1 && c->person_uid==100 && c->owner_uid==200 && c->buyer_uid==300 && c->packed_date==today);
    CHECK(after_regs[7]==0x12345601 && after_regs[6]==(uint32_t)rules && after_regs[5]==0xDDDDDDDD);
    CHECK(after_regs[0]==0xFFFFFFFF && after_regs[1]==(uint32_t)pending && after_regs[2]==0xEEEEEEEE && after_regs[4]==0xBBBBBBBB);
    CHECK(after_esp==entry_esp+20);
    CHECK(after_flags==before_flags && !memcmp(before_fx,after_fx,sizeof(before_fx)));
    CHECK(after_error==0x1234ABCD);
    setup();native_calls=0;
    CHECK(fm08_domestic_permit_wrapper_bind(&binding,native_fixture,0));
    invoke_fixture();c=fm08_domestic_permit_wrapper_counts();
    CHECK(native_calls==1 && c->approved==0 && c->deferred==1 && c->unresolved==0);
    CHECK(native_return==0x902345 && native_error==0x1234ABCD);
    CHECK(native_regs[1]==(uint32_t)pending && native_regs[6]==(uint32_t)rules && native_regs[7]==0x12345678);
    CHECK(native_flags==before_flags && !memcmp(before_fx,native_fx,sizeof(before_fx)));
    CHECK(after_regs[7]==0xABCDEF55 && after_regs[6]==0x11223344 && after_regs[5]==0xCAFEBABE);
    CHECK(after_esp==entry_esp+20 && after_error==0x10203040);
    CHECK(after_flags==before_flags && !memcmp(before_fx,after_fx,sizeof(before_fx)));
    setup();native_calls=0;P(event,8)=NULL;
    CHECK(fm08_domestic_permit_wrapper_bind(&binding,native_fixture,1));
    invoke_fixture();c=fm08_domestic_permit_wrapper_counts();
    CHECK(native_calls==1 && c->unresolved==1 && c->approved==0);
    CHECK(after_regs[7]==0xABCDEF55 && after_esp==entry_esp+20);
    CHECK(after_flags==before_flags && !memcmp(before_fx,after_fx,sizeof(before_fx)));
    setup();native_calls=0;U(rules,0)=0x12345678;
    CHECK(fm08_domestic_permit_wrapper_bind(&binding,native_fixture,1));
    invoke_fixture();c=fm08_domestic_permit_wrapper_counts();
    CHECK(native_calls==1 && c->deferred==1 && c->approved==0 && c->unresolved==0);
    CHECK(after_regs[7]==0xABCDEF55 && native_return==0x902345);
    CHECK(!fm08_domestic_permit_wrapper_bind(&binding,NULL,1));
    setup();native_calls=0;lease_entered=lease_left=0;lease_allow=1;
    binding.enter=enter_fixture;binding.leave=leave_fixture;
    CHECK(fm08_domestic_permit_wrapper_bind(&binding,native_fixture,1));
    invoke_fixture();c=fm08_domestic_permit_wrapper_counts();
    CHECK(native_calls==0 && c->approved==1 && lease_entered==1 && lease_left==1);
    CHECK(after_error==0x1234ABCD && after_esp==entry_esp+20);
    setup();native_calls=0;lease_entered=lease_left=0;lease_allow=0;
    binding.enter=enter_fixture;binding.leave=leave_fixture;
    CHECK(fm08_domestic_permit_wrapper_bind(&binding,native_fixture,1));
    invoke_fixture();c=fm08_domestic_permit_wrapper_counts();
    CHECK(native_calls==1 && c->unresolved==1 && lease_entered==1 && lease_left==0);
    CHECK(after_error==0x10203040 && after_regs[7]==0xABCDEF55);
    printf("PASS %u owned scoped wrapper checks; actual902345 return in owned fixture, no FM installation\n",checks);
    return 0;
}
