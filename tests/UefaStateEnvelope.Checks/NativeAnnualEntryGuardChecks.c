#include "Fm08UefaPrivateInstall.h"
#include "Fm08UefaAnnualBoundary.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char byte;
static byte *guard_code;
static byte *guard_seh_epilogue;
static unsigned int decision,checks,path,before_stack,after_stack,predicate_df,predicate_manager,predicate_unused,predicate_args[4];
static unsigned int registers[8],after_registers[8],original_args[4],flags_before,flags_after,original_flags;
static unsigned int old_fs,after_fs,seh_link,seh_handler,seh_level,seh_esi,seh_edi;
static unsigned int selector_manager,selector_unused,selector_arg,selector_calls,selector_stack_before,selector_stack_after;
static __declspec(naked) void __fastcall selector_mock(void *comp,void *unused,unsigned int arg)
{
    (void)comp;(void)unused;(void)arg;
    __asm {mov selector_manager,ecx
        mov selector_unused,edx
        mov eax,[esp+4]
        mov selector_arg,eax
        inc selector_calls
        ret 4}
}
static __declspec(naked) void invoke_selector(void)
{
    __asm {mov selector_stack_before,esp
        push offset selector_mock
        push 12345678h
        call fm08_uefa_private_call_selector
        add esp,8
        mov selector_stack_after,esp
        ret}
}
#define CHECK(v,label) do{++checks;if(!(v)){printf("FAIL %s line%d\n",label,__LINE__);return 1;}}while(0)
static __declspec(naked) int __fastcall predicate(void *manager,void *unused,void *comp,unsigned int a,unsigned int b,unsigned int c)
{
    (void)manager;(void)unused;(void)comp;(void)a;(void)b;(void)c;
    __asm {
        mov predicate_manager, ecx
        mov predicate_unused, edx
        mov eax, [esp+4]
        mov predicate_args[0], eax
        mov eax, [esp+8]
        mov predicate_args[4], eax
        mov eax, [esp+12]
        mov predicate_args[8], eax
        mov eax, [esp+16]
        mov predicate_args[12], eax
        pushfd
        pop eax
        and eax, 400h
        mov predicate_df, eax
        mov eax, decision
        mov ecx, 11111111h
        mov edx, 22222222h
        mov ebx, 33333333h
        mov esi, 44444444h
        mov edi, 55555555h
        mov ebp, 66666666h
        clc
        std
        ret 16
    }
}
static __declspec(naked) void original(void)
{
    __asm {
        mov path, 1
        mov registers[0], eax
        mov registers[4], ecx
        mov registers[8], edx
        mov registers[12], ebx
        mov registers[16], esi
        mov registers[20], edi
        mov registers[24], ebp
        pushfd
        pop original_flags
        mov eax, [esp+4]
        mov original_args[0], eax
        mov eax, [esp+8]
        mov original_args[4], eax
        mov eax, [esp+12]
        mov original_args[8], eax
        mov eax, [esp+16]
        mov original_args[12], eax
        mov eax, registers[0]
        ret 16
    }
}
static __declspec(naked) void native_seh_continuation(void)
{
    __asm {
        mov path, 2
        mov seh_esi, esi
        mov seh_edi, edi
        mov eax, fs:[0]
        mov edx, [eax]
        mov seh_link, edx
        mov edx, [eax+4]
        mov seh_handler, edx
        mov edx, [eax+8]
        mov seh_level, edx
        mov eax, [esp+3Ch]
        mov original_args[0], eax
        mov eax, [esp+40h]
        mov original_args[4], eax
        mov eax, [esp+44h]
        mov original_args[8], eax
        mov eax, [esp+48h]
        mov original_args[12], eax
        // Exact native D648F0 epilogue after its 28-byte prologue, with no
        // intervening C/native/global read. Restore the real owned FS chain.
        jmp guard_seh_epilogue
    }
}
static void invoke(void)
{
    __asm {
        pushad
        mov eax, fs:[0]
        mov old_fs, eax
        mov eax, 0A1A2A3A4h
        mov ecx, 11223344h
        mov edx, 55667788h
        mov ebx, 10203040h
        mov esi, 50607080h
        mov edi, 90A0B0C0h
        mov ebp, 0D0E0F000h
        mov before_stack, esp
        push 11223301h
        push 0AABBCC00h
        push 0CCDDEE01h
        push 1234AABBh
        std
        stc
        pushfd
        pop flags_before
        call guard_code
        mov after_registers[0], eax
        mov after_registers[4], ecx
        mov after_registers[8], edx
        mov after_registers[12], ebx
        mov after_registers[16], esi
        mov after_registers[20], edi
        mov after_registers[24], ebp
        pushfd
        pop flags_after
        cld
        mov after_stack, esp
        mov eax, fs:[0]
        mov after_fs, eax
        popad
    }
}
static void jump(byte *at,const void *target)
{int delta=(int)((const byte *)target-(at+5));at[0]=0xE9;memcpy(at+1,&delta,4);}
int main(int argc,char **argv)
{
    static const unsigned int expected[7]={0xA1A2A3A4,0x11223344,0x55667788,0x10203040,0x50607080,0x90A0B0C0,0xD0E0F000};
    static const unsigned int args[4]={0x1234AABB,0xCCDDEE01,0xAABBCC00,0x11223301};
    static const byte prefix[7]={0x6A,0xFF,0x68,0x30,0x33,0x1C,0x01};
    byte native_prefix[28];DWORD protection;int d;FILE *file;byte *trampoline,*resume;
    if(argc!=3){puts("usage: NativeAnnualEntryGuardChecks pinned-D648F0-first28.bin pinned-D648F0-last19.bin");return 2;}
    CHECK(fm08_uefa_annual_boundary_control.enabled==0,"annual boundary is default disabled and not armed by installer source");
    CHECK(fm08_uefa_private_annual_entry((void *)1,NULL,(void *)1,1,0,1)==2,
        "disabled production predicate delegates before dereferencing any native pointer or binding");
    CHECK(fm08_uefa_private_install(NULL,0)==-1,"private installer refuses this owned non-FM executable before patching any native site");
    guard_code=VirtualAlloc(NULL,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);CHECK(guard_code!=NULL,"owned executable guard allocation");
    CHECK(!fm08_uefa_private_annual_guard(NULL,46,(const void *)predicate,(const void *)original)
        &&!fm08_uefa_private_annual_guard(guard_code,45,(const void *)predicate,(const void *)original)
        &&!fm08_uefa_private_annual_guard(guard_code,46,NULL,(const void *)original)
        &&!fm08_uefa_private_annual_guard(guard_code,46,(const void *)predicate,NULL),"builder rejects invalid pointers/capacity before writing");
    CHECK(fm08_uefa_private_annual_guard(guard_code,4096,(const void *)predicate,(const void *)original)==46
        &&VirtualProtect(guard_code,4096,PAGE_EXECUTE_READ,&protection)&&FlushInstructionCache(GetCurrentProcess(),guard_code,46),
        "exact46-byte wholecaller machine guard builds in owned memory");
    for(d=-1;d<=2;++d){
        decision=(unsigned int)d;path=0;memset(original_args,0,sizeof original_args);memset(registers,0,sizeof registers);
        invoke();
        CHECK(!predicate_df&&predicate_manager==0x11223344&&!predicate_unused&&!memcmp(predicate_args,args,sizeof args),
            "fastcall predicate receives original manager/EDX0/four32-bit copied args with DF clear");
        CHECK(before_stack==after_stack&&(flags_after&0x401)==(flags_before&0x401)&&after_fs==old_fs
            &&!memcmp(after_registers,expected,sizeof expected),"both guard branches preserve all GPRs, CF/DF, FS and total RET16 stack");
        CHECK(path==(unsigned int)(d>0),"positive delegates; synthetic nonpositive returns wholecaller RET16");
        if(d>0)CHECK(!memcmp(registers,expected,sizeof expected)&&!memcmp(original_args,args,sizeof args)
            &&(original_flags&0x401)==0x401,"native continuation receives exact restored registers/flags and untouched original argument words");
        else CHECK(!original_args[0],"synthetic rejection does not enter any original clear/year/setup/build continuation");
    }
    CHECK(VirtualProtect(guard_code,4096,PAGE_READWRITE,&protection),"owned guard page writable for pinned SEH trampoline case");
    file=fopen(argv[1],"rb");CHECK(file&&fread(native_prefix,sizeof native_prefix,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0
        &&!memcmp(native_prefix,prefix,7),"read pinned exact D648F0 prologue and original seven-byte prefix");
    trampoline=guard_code+64;resume=guard_code+96;
    guard_seh_epilogue=guard_code+160;
    file=fopen(argv[2],"rb");CHECK(file&&fread(guard_seh_epilogue,19,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0,
        "read exact pinned native FS-restoring RET16 epilogue for owned code execution");
    memcpy(trampoline,native_prefix,7);jump(trampoline+7,resume);
    memcpy(resume,native_prefix+7,21);jump(resume+21,(const void *)native_seh_continuation);
    CHECK(fm08_uefa_private_annual_guard(guard_code,46,(const void *)predicate,trampoline)==46
        &&VirtualProtect(guard_code,4096,PAGE_EXECUTE_READ,&protection)&&FlushInstructionCache(GetCurrentProcess(),guard_code,179),
        "actual original prefix trampoline replays whole SEH prologue with a safe owned continuation");
    decision=1;path=0;invoke();
    CHECK(path==2&&before_stack==after_stack&&after_fs==old_fs&&seh_link==old_fs&&seh_handler==0x011C3330&&seh_level==0xFFFFFFFF
        &&seh_esi==0x50607080&&seh_edi==0x11223344&&!memcmp(original_args,args,sizeof args),
        "pinned SEH prologue installs/restores exact frame, carries manager/ESI/args and returns native RET16 without FM reads");
    CHECK(VirtualProtect(guard_code,4096,PAGE_READWRITE,&protection)
        &&fm08_uefa_private_annual_guard(guard_code,46,(const void *)fm08_uefa_private_annual_entry,trampoline)==46
        &&VirtualProtect(guard_code,4096,PAGE_EXECUTE_READ,&protection)&&FlushInstructionCache(GetCurrentProcess(),guard_code,46),
        "production default-disabled predicate binds to the same owned original SEH trampoline");
    path=0;invoke();CHECK(path==2&&before_stack==after_stack&&after_fs==old_fs&&fm08_uefa_annual_boundary_control.enabled==0,
        "default-disabled production wrapper preserves old original behavior and never arms annual control");
    invoke_selector();invoke_selector();invoke_selector();
    CHECK(selector_calls==3&&selector_manager==0x12345678&&!selector_unused&&!selector_arg,
        "three pump calls pass canonical receiver, EDX0 and explicit stackarg0 to RET4 selector");
    CHECK(selector_stack_before==selector_stack_after,"corrected native selector ABI preserves exact caller stack after RET4");
    printf("PASS %u annual entry machine checks SOURCE/OWNED x86; production owner barrier SOURCE_COMPILED_NOT_FM\n",checks);return 0;
}
