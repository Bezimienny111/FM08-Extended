#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static unsigned checks,seen_this,seen_first,seen_second,calls,bad_stack,bad_registers;
static unsigned registration_calls,registration_group;
static unsigned short archive_version;
static int owned_group;
#define NEED(x) do{if(!(x)){fprintf(stderr,"Failure line%d\n",__LINE__);return 1;}++checks;}while(0)

/* Only record the native bootstrap arguments. Never execute DA12F0 itself. */
__declspec(naked) static void capture_bootstrap(void)
{
    __asm {
        mov seen_this,ecx
        mov eax,[esp+4]
        mov seen_first,eax
        mov eax,[esp+8]
        mov seen_second,eax
        inc calls
        mov eax,1
        ret 8
    }
}

__declspec(naked) static void capture_registration(void)
{
    __asm {
        inc registration_calls
        mov registration_group,ecx
        mov eax,77
        ret
    }
}

__declspec(naked) static void invoke_bootstrap(void *code,unsigned edi_input,unsigned eax_input)
{
    __asm {
        push ebp
        mov ebp,esp
        push ebx
        push esi
        push edi
        mov ebx,0x11223344
        mov esi,0x55667788
        mov edi,edi_input
        mov eax,eax_input
        call code
        lea edx,[ebp-12]
        cmp esp,edx
        setne dl
        movzx edx,dl
        mov bad_stack,edx
        xor edx,edx
        cmp ebx,0x11223344
        setne dl
        cmp esi,0x55667788
        setne cl
        movzx ecx,cl
        or edx,ecx
        cmp edi,edi_input
        setne cl
        movzx ecx,cl
        or edx,ecx
        mov bad_registers,edx
        lea esp,[ebp-12]
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}

/* Original caller reads first bootstrap arg at ESP+30 and group local at +10. */
__declspec(naked) static void invoke_registration_gate(void *code,const void *group,unsigned flag)
{
    __asm {
        push ebp
        mov ebp,esp
        sub esp,0x34
        mov eax,group
        mov [esp+0x0c],eax
        mov eax,flag
        mov [esp+0x2c],eax
        call code
        lea edx,[ebp-0x34]
        cmp esp,edx
        setne dl
        movzx edx,dl
        mov bad_stack,edx
        mov esp,ebp
        pop ebp
        ret
    }
}

static int read_exact(const char *path,unsigned char *out,unsigned count)
{
    FILE *f=fopen(path,"rb");int ok;
    if(!f)return 0;
    ok=fread(out,1,count,f)==count&&fgetc(f)==EOF;fclose(f);return ok;
}

int main(int argc,char **argv)
{
    unsigned char new_raw[13],load_raw[22],gate_raw[17],*new_code,*load_code,*gate_code;
    unsigned i,j;const unsigned versions[]={0,99,100,101,65535};
    const unsigned seeds[]={0,0x1234ab55,0xffffffff};
    if(argc!=4||sizeof(void *)!=4)return 2;
    NEED(read_exact(argv[1],new_raw,13));NEED(read_exact(argv[2],load_raw,22));NEED(read_exact(argv[3],gate_raw,17));
    NEED(!memcmp(new_raw,"\x6a\x01\x57\xb9\xb0\xfa\xb1\x01\xe8\xf2\x34\x93\x00",13));
    NEED(!memcmp(load_raw,"\x66\x83\x3d\x2c\x1b\x8f\x01\x64\x8b\xcf\x1a\xc0\xfe\xc0\x50\x6a\x01\xe8\x26\xf9\xff\xff",22));
    NEED(!memcmp(gate_raw,"\x8a\x44\x24\x30\x84\xc0\x75\x09\x8b\x4c\x24\x10\xe8\x92\x2a\xfc\xff",17));
    new_code=(unsigned char *)VirtualAlloc(0,14,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);
    load_code=(unsigned char *)VirtualAlloc(0,23,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);
    gate_code=(unsigned char *)VirtualAlloc(0,18,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);
    NEED(new_code&&load_code&&gate_code);
    memcpy(new_code,new_raw,13);new_code[13]=0xc3;
    memcpy(load_code,load_raw,22);load_code[22]=0xc3;
    memcpy(gate_code,gate_raw,17);gate_code[17]=0xc3;
    *(uint32_t *)(new_code+9)=(uint32_t)capture_bootstrap-((uint32_t)new_code+13);
    *(uint32_t *)(load_code+3)=(uint32_t)&archive_version;
    *(uint32_t *)(load_code+18)=(uint32_t)capture_bootstrap-((uint32_t)load_code+22);
    *(uint32_t *)(gate_code+13)=(uint32_t)capture_registration-((uint32_t)gate_code+17);
    NEED(FlushInstructionCache(GetCurrentProcess(),new_code,14));
    NEED(FlushInstructionCache(GetCurrentProcess(),load_code,23));
    NEED(FlushInstructionCache(GetCurrentProcess(),gate_code,18));
    for(i=0;i<3;++i){
        calls=0;invoke_bootstrap(new_code,0,seeds[i]);
        NEED(calls==1&&!bad_stack&&!bad_registers);NEED(seen_this==0x01b1fab0);
        NEED(seen_first==0&&seen_second==1);
        registration_calls=0;invoke_registration_gate(gate_code,&owned_group,seen_first);
        NEED(!bad_stack&&registration_calls==1&&registration_group==(uint32_t)&owned_group);
    }
    for(i=0;i<5;++i)for(j=0;j<3;++j){
        archive_version=(unsigned short)versions[i];calls=0;
        invoke_bootstrap(load_code,(uint32_t)&owned_group,seeds[j]);
        NEED(calls==1&&!bad_stack&&!bad_registers);NEED(seen_this==(uint32_t)&owned_group);
        NEED(seen_first==1);NEED((seen_second&255)==(unsigned)(versions[i]>=100));
        NEED((seen_second&0xffffff00)==(seeds[j]&0xffffff00));
        registration_calls=0;invoke_registration_gate(gate_code,&owned_group,seen_first);
        NEED(!bad_stack&&registration_calls==0);
    }
    printf("{\"Status\":\"PASS_RAW_BOOTSTRAP_CALLERS_AND_REGISTRATION_GATE_OWNED_X86_NOT_FM\",\"Checks\":%u,\"NewCallerBytes\":13,\"LoadCallerBytes\":22,\"RegistrationCallerBytes\":17,\"NewFirstArg\":0,\"LoadFirstArg\":1,\"NativeManagerLiteral\":28441264,\"DA12F0Executed\":false,\"GameStarted\":false,\"SuppressionInstalled\":false}\n",checks);
    return 0;
}
