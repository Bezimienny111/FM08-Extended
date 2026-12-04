/* Original E47D20 dispatch and reset caller in owned memory; no FM callbacks. */
#include <windows.h>
#include <wincrypt.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef char require_x86[sizeof(void *)==4?1:-1];
static unsigned checks,bad_stack,bad_registers,callback_count,overflow;
static unsigned char group_data[48],settings_data[68],manager_data[1532],seed_data[4];
static uintptr_t manager_pointer;
static unsigned selectors[5],flags[5];
static uintptr_t callback_this[5],callback_group[5];
static const unsigned char expected_sha[32]={0xd5,0xf0,0xa4,0x5b,0x7d,0xe3,0x2d,0xc2,0x02,0xed,0x92,0x5e,0x5f,0x40,0xd7,0xae,0x43,0x65,0xcc,0xf2,0x2b,0x56,0x8f,0xb7,0x3e,0xa4,0x73,0xe7,0x02,0x3c,0xdb,0x5c};
#define NEED(x) do{if(!(x)){fprintf(stderr,"Failure line%d\n",__LINE__);return 1;}++checks;}while(0)
static int authentic(const unsigned char *data)
{
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;BYTE digest[32];DWORD length=32;int ok=0;
    if(!CryptAcquireContextA(&provider,0,MS_ENH_RSA_AES_PROV_A,PROV_RSA_AES,CRYPT_VERIFYCONTEXT|CRYPT_SILENT))return 0;
    if(CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)&&CryptHashData(hash,data,195,0)&&
       CryptGetHashParam(hash,HP_HASHVAL,digest,&length,0)&&length==32&&!memcmp(digest,expected_sha,32))ok=1;
    if(hash)CryptDestroyHash(hash);CryptReleaseContext(provider,0);return ok;
}
static void __cdecl record(uintptr_t self,uintptr_t group,unsigned selector,unsigned flag)
{
    if(callback_count>=5){++overflow;return;}
    callback_this[callback_count]=self;callback_group[callback_count]=group;
    selectors[callback_count]=selector;flags[callback_count]=flag&255;++callback_count;
}
__declspec(naked) static void owned_callout(void)
{
    __asm {
        push dword ptr [esp+12]
        push dword ptr [esp+12]
        push dword ptr [esp+12]
        push ecx
        call record
        add esp,16
        ret 12
    }
}
__declspec(naked) static void invoke(void *code,void *group,void *seed,unsigned caller)
{
    __asm {
        push ebp
        mov ebp,esp
        push ebx
        push esi
        push edi
        mov ebx,0x11223344
        mov esi,0x55667788
        mov edi,group
        mov ecx,seed
        cmp caller,0
        jne via_caller
        push group
    via_caller:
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
        setne al
        movzx eax,al
        or edx,eax
        cmp edi,group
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
    unsigned char raw[195],*code,bits;FILE *input;DWORD old_protect;
    const unsigned offsets[]={0x10,0x31,0x43,0x5d,0x77,0x91},modes[]={0,1,2,255};
    unsigned i,mask,mode,present,caller,count,first,cases=0,wanted[5],wanted_flags[5];uintptr_t target;
    if(argc!=2)return 2;input=fopen(argv[1],"rb");if(!input)return 2;
    NEED(fread(raw,1,195,input)==195&&fgetc(input)==EOF);fclose(input);NEED(authentic(raw));
    code=(unsigned char *)VirtualAlloc(0,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);NEED(code!=0);
    memcpy(code,raw,157);memcpy(code+0x100,raw+157,12);memcpy(code+0x120,raw+169,7);
    memcpy(code+0x140,raw+176,19);code[0x140+19]=0xc3;
    for(i=0;i<6;++i){
        NEED(code[offsets[i]]==0xe8);target=i?(uintptr_t)owned_callout:(uintptr_t)(code+0x100);
        *(uint32_t *)(code+offsets[i]+1)=(uint32_t)(target-(uintptr_t)(code+offsets[i]+5));
    }
    manager_pointer=(uintptr_t)manager_data;*(uintptr_t *)(manager_data+0x5f4)=(uintptr_t)seed_data;
    *(uintptr_t *)(code+0x142)=(uintptr_t)&manager_pointer;
    *(uint32_t *)(code+0x148)=(uint32_t)((uintptr_t)(code+0x120)-(uintptr_t)(code+0x14c));
    *(uint32_t *)(code+0x14f)=(uint32_t)((uintptr_t)code-(uintptr_t)(code+0x153));
    NEED(VirtualProtect(code,4096,PAGE_EXECUTE_READ,&old_protect));NEED(FlushInstructionCache(GetCurrentProcess(),code,4096));
    for(mode=0;mode<4;++mode)for(mask=0;mask<256;++mask)for(present=0;present<2;++present)for(caller=0;caller<2;++caller){
        memset(group_data,0,sizeof(group_data));memset(settings_data,0,sizeof(settings_data));
        group_data[0x14]=1;group_data[0x15]=(unsigned char)modes[mode];
        *(uintptr_t *)(group_data+0x28)=modes[mode]==2?0xdeadbeef:(uintptr_t)settings_data;
        bits=(unsigned char)mask;*(uintptr_t *)(settings_data+0x40)=present?(uintptr_t)&bits:0;
        count=0;first=1;
        if(modes[mode]!=2&&present){
            if(mask&0x81){wanted[count]=0;wanted_flags[count++]=0;}
            if(mask&0x10){wanted[count]=2;wanted_flags[count++]=first;first=0;}
            if(mask&0x40){wanted[count]=4;wanted_flags[count++]=first;first=0;}
            if(mask&0x08){wanted[count]=1;wanted_flags[count++]=first;first=0;}
            if(mask&0x20){wanted[count]=3;wanted_flags[count++]=first;}
        }
        callback_count=overflow=0;invoke(caller?code+0x140:code,group_data,seed_data,caller);
        NEED(!bad_stack&&!bad_registers&&!overflow);NEED(callback_count==count);
        for(i=0;i<count;++i){
            NEED(callback_this[i]==(uintptr_t)seed_data&&callback_group[i]==(uintptr_t)group_data);
            NEED(selectors[i]==wanted[i]&&flags[i]==wanted_flags[i]);
        }
        NEED(group_data[8]==0&&group_data[0x14]==1&&group_data[0x15]==modes[mode]);++cases;
    }
    NEED(cases==4096);NEED(VirtualFree(code,0,MEM_RELEASE));
    printf("{\"Status\":\"PASS_RAW_SEEDING_DISPATCH_AND_RESET_CALLER_OWNED_X86_NOT_FM\",\"Checks\":%u,\"Cases\":%u,\"RawBytes\":195,\"ReturnPop\":4,\"CalloutReturnPop\":12,\"OriginalE47390Executed\":false,\"EmptyGroupCount\":0,\"GameStarted\":false}\n",checks,cases);
    return 0;
}
