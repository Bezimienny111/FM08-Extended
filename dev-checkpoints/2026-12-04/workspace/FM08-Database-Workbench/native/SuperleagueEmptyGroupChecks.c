/* Original D68CB0 inactive/empty path in an owned process, with owned callouts only. */
#include <windows.h>
#include <wincrypt.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef char empty_check_x86[sizeof(void *)==4?1:-1];
static unsigned checks,constructs,destructs,metadata_calls,unexpected;
static unsigned result_value,bad_stack,bad_registers,fs_before,fs_after,init_this,final_this,metadata_this;
static unsigned char group_data[128],before_group[128],nation_data[464];
static uintptr_t continent_data[1],continent_vtable[5];
static const unsigned char expected_sha[32]={0x0b,0xc3,0x6c,0xce,0x22,0xc9,0x9d,0x21,0x8e,0xa9,0xa5,0xdd,0xe1,0x03,0x33,0x24,0x44,0x39,0x6a,0xc7,0xc6,0x79,0x9c,0x76,0xbe,0x6c,0xc4,0x5f,0xaf,0x8b,0x60,0x78};
#define NEED(x) do{if(!(x)){fprintf(stderr,"Failure line%d\n",__LINE__);return 1;}++checks;}while(0)

static int authentic(const unsigned char *raw,DWORD bytes)
{
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;BYTE digest[32];DWORD length=32;int ok=0;
    if(!CryptAcquireContextA(&provider,0,MS_ENH_RSA_AES_PROV_A,PROV_RSA_AES,CRYPT_VERIFYCONTEXT|CRYPT_SILENT))return 0;
    if(CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)&&CryptHashData(hash,raw,bytes,0)&&
       CryptGetHashParam(hash,HP_HASHVAL,digest,&length,0)&&length==32&&!memcmp(digest,expected_sha,32))ok=1;
    if(hash)CryptDestroyHash(hash);CryptReleaseContext(provider,0);return ok;
}

__declspec(naked) static void owned_construct(void)
{
    __asm { inc constructs
        mov init_this,ecx
        ret }
}
__declspec(naked) static void owned_destruct(void)
{
    __asm { inc destructs
        mov final_this,ecx
        mov eax,0x1234ab00
        ret }
}
__declspec(naked) static void owned_unexpected(void)
{
    __asm { inc unexpected
        xor eax,eax
        ret }
}
__declspec(naked) static void owned_metadata(void)
{
    __asm { inc metadata_calls
        mov metadata_this,ecx
        mov eax,123
        ret }
}

/* No exception is induced. This is not a test of the native C++ EH handler. */
static EXCEPTION_DISPOSITION __cdecl owned_exception_handler(EXCEPTION_RECORD *record,
    void *frame,CONTEXT *context,void *dispatcher)
{
    (void)record;(void)frame;(void)context;(void)dispatcher;++unexpected;
    return ExceptionContinueSearch;
}

__declspec(naked) static void invoke(void *code,void *group,void *output)
{
    __asm {
        push ebp
        mov ebp,esp
        push ebx
        push esi
        push edi
        mov edx,fs:[0]
        mov fs_before,edx
        mov ebx,0x11223344
        mov esi,0x55667788
        mov edi,0x76543210
        mov ecx,group
        push output
        call code
        mov result_value,eax
        mov eax,fs:[0]
        mov fs_after,eax
        lea edx,[ebp-12]
        cmp esp,edx
        setne dl
        movzx edx,dl
        mov bad_stack,edx
        xor edx,edx
        cmp ebx,0x11223344
        setne dl
        cmp esi,0x55667788
        setne al
        movzx eax,al
        or edx,eax
        cmp edi,0x76543210
        setne al
        movzx eax,al
        or edx,eax
        mov bad_registers,edx
        lea esp,[ebp-12]
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}

int main(int argc,char **argv)
{
    unsigned char raw[510],*code;FILE *input;DWORD old_protect;
    const unsigned offsets[]={0x1f,0x3e,0x51,0x61,0x76,0xa1,0xce,0xd5,0x1e5};
    unsigned i,kind,nation_case,argument_case,cases=0;uintptr_t target,output[4]={0};
    if(argc!=2)return 2;
    input=fopen(argv[1],"rb");if(!input)return 2;
    NEED(fread(raw,1,510,input)==510&&fgetc(input)==EOF);fclose(input);
    NEED(authentic(raw,510));
    code=(unsigned char *)VirtualAlloc(0,510,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);NEED(code!=0);
    memcpy(code,raw,510);
    for(i=0;i<9;++i){
        NEED(code[offsets[i]]==0xe8);
        target=offsets[i]==0x1f?(uintptr_t)owned_construct:
               (offsets[i]==0x76||offsets[i]==0x1e5)?(uintptr_t)owned_destruct:(uintptr_t)owned_unexpected;
        *(uint32_t *)(code+offsets[i]+1)=(uint32_t)(target-(uintptr_t)(code+offsets[i]+5));
    }
    NEED(code[2]==0x68);*(uintptr_t *)(code+3)=(uintptr_t)owned_exception_handler;
    NEED(VirtualProtect(code,510,PAGE_EXECUTE_READ,&old_protect));NEED(FlushInstructionCache(GetCurrentProcess(),code,510));
    continent_data[0]=(uintptr_t)continent_vtable;continent_vtable[4]=(uintptr_t)owned_metadata;
    for(kind=0;kind<=10;++kind)for(nation_case=0;nation_case<(kind==9?3u:1u);++nation_case)for(argument_case=0;argument_case<2;++argument_case){
        memset(group_data,0xa5,sizeof(group_data));memset(nation_data,0,sizeof(nation_data));
        group_data[8]=0;group_data[0x14]=0;group_data[0x2d]=(unsigned char)kind;
        *(uintptr_t *)(group_data+0xc)=nation_case?(uintptr_t)nation_data:0;
        *(uintptr_t *)(group_data+0x28)=0xdeadbeef;
        *(uintptr_t *)(nation_data+0xc8)=nation_case==2?(uintptr_t)continent_data:0;
        memcpy(before_group,group_data,sizeof(group_data));
        constructs=destructs=metadata_calls=unexpected=0;init_this=final_this=metadata_this=0;
        invoke(code,group_data,argument_case?output:0);
        NEED(!bad_stack&&!bad_registers);NEED(fs_before==fs_after);
        NEED(constructs==1&&destructs==1&&init_this==final_this);
        NEED(result_value==0x1234ab01);NEED(!unexpected);
        NEED(metadata_calls==(nation_case==2?1u:0u));
        NEED(nation_case!=2||metadata_this==(uintptr_t)continent_data);
        NEED(!memcmp(before_group,group_data,sizeof(group_data)));++cases;
    }
    NEED(cases==26);NEED(VirtualFree(code,0,MEM_RELEASE));
    printf("{\"Status\":\"PASS_RAW510_INACTIVE_EMPTY_GROUP_PATH_OWNED_X86_NOT_FM\",\"Checks\":%u,\"Cases\":%u,\"RawBytes\":510,\"ReturnPop\":4,\"BooleanResultRegister\":\"AL\",\"NativeStringHelpersExecuted\":false,\"NativeEHValidated\":false,\"GameStarted\":false,\"HooksInstalled\":false}\n",checks,cases);
    return 0;
}
