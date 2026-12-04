#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "RankArchiveFixture.h"

typedef struct {unsigned char bytes[8];unsigned count,at,errors;} owned_stream;
static unsigned checks,failures;
static void check(int ok){++checks;if(!ok)++failures;}
static void __fastcall write_byte(owned_stream *s,void *unused,unsigned value)
{(void)unused;if(s->count>=8||value>255){s->errors++;return;}s->bytes[s->count++]=(unsigned char)value;}
static void __fastcall read_byte(owned_stream *s,void *unused,unsigned char *target)
{(void)unused;if(s->at>=s->count){s->errors++;return;}*target=s->bytes[s->at++];}
static unsigned char *code(const unsigned char *raw,unsigned bytes,const unsigned *calls,unsigned count,UINT_PTR target)
{
    unsigned char *p;unsigned i;DWORD old;
    p=(unsigned char *)VirtualAlloc(NULL,bytes+1,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if(!p)exit(3);memcpy(p,raw,bytes);p[bytes]=0xC3;
    for(i=0;i<count;++i){int delta=(int)(target-(UINT_PTR)(p+calls[i]+5));check(p[calls[i]]==0xE8);memcpy(p+calls[i]+1,&delta,4);}
    check(VirtualProtect(p,bytes+1,PAGE_EXECUTE_READ,&old)!=0);check(FlushInstructionCache(GetCurrentProcess(),p,bytes+1)!=0);return p;
}
static void __declspec(naked) run(void *entry,void *reg_esi,void *reg_edi)
{
    (void)entry;(void)reg_esi;(void)reg_edi;
    __asm{
        push ebx
        push ebp
        push esi
        push edi
        mov esi,[esp+24]
        mov edi,[esp+28]
        /* Original E17CEF establishes EBP=source before the copied loop. */
        mov ebp,edi
        call dword ptr[esp+20]
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
int main(void)
{
    unsigned char *save=code(save_raw,sizeof save_raw,save_calls,4,(UINT_PTR)write_byte);
    unsigned char *load=code(load_raw,sizeof load_raw,load_calls,4,(UINT_PTR)read_byte);
    unsigned char *copy=code(copy_raw,sizeof copy_raw,NULL,0,0);
    unsigned char source[0xA0],restored[0xA0],copied[0xA0],expected[0xA0];owned_stream s;unsigned i,j;
    for(i=0;i<sizeof archive_cases/sizeof archive_cases[0];++i){
        memset(source,0xA7,sizeof source);memcpy(source+0x51,archive_cases[i],8);memset(&s,0,sizeof s);
        run(save,source,&s);check(s.count==8&&!s.errors);
        for(j=0;j<4;++j){check(s.bytes[j]==source[0x51+j*2]);check(s.bytes[j+4]==source[0x52+j*2]);}
        memset(restored,0x3B,sizeof restored);memcpy(expected,restored,sizeof expected);memcpy(expected+0x51,source+0x51,8);
        run(load,&s,restored);check(s.at==8&&!s.errors);check(!memcmp(restored,expected,sizeof restored));
        memset(copied,0x3B,sizeof copied);run(copy,copied,source);check(!memcmp(copied,expected,sizeof copied));
    }
    printf("{\"status\":\"%s\",\"checks\":%u,\"actual_xml_round_cases\":%u,\"failures\":%u}\n",
        failures?"FAIL":"PASS_ORIGINAL_X86_EIGHT_ROUND_BYTES_SAVE_LOAD_COPY_OWNED_NOT_FULL_ARCHIVE",
        checks,(unsigned)(sizeof archive_cases/sizeof archive_cases[0]),failures);
    VirtualFree(save,0,MEM_RELEASE);VirtualFree(load,0,MEM_RELEASE);VirtualFree(copy,0,MEM_RELEASE);return failures?1:0;
}
