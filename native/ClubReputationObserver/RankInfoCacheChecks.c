#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "RankInfoCacheFixture.h"

static unsigned checks,failures,gets,clears,wrong_receiver,misses;
static unsigned char host[0x208],rows[11][16];
static UINT_PTR list_vtable[12],host_vtable[0xD6];
static void *clear_code;
static void check(int ok){++checks;if(!ok)++failures;}
static void *__fastcall get_row(void *self,void *unused,unsigned index)
{
    (void)unused;++gets;if(self!=host+0x1F4){++wrong_receiver;return NULL;}
    return index<11?rows[index]:NULL;
}
static void __fastcall clear_rows(void *self,void *unused,unsigned a,unsigned b)
{
    (void)unused;++clears;
    if(self!=host+0x1F4||a!=1||b!=1)++wrong_receiver;
    host[0x1FC]=0;memset(rows,0,sizeof rows);
}
static void __declspec(naked) run_clear(void *entry,void *self)
{
    (void)entry;(void)self;
    __asm{
        push ebx
        push esi
        mov esi,[esp+16]
        xor ebx,ebx
        call dword ptr[esp+12]
        pop esi
        pop ebx
        ret
    }
}
static void __fastcall reset_owned(void *self,void *unused)
{(void)unused;if(self!=host)++wrong_receiver;run_clear(clear_code,self);}
static void __declspec(naked) run_annual(void *entry,void *self)
{
    (void)entry;(void)self;
    __asm{
        push esi
        mov esi,[esp+12]
        mov edx,[esi]
        call dword ptr[esp+8]
        pop esi
        ret
    }
}
static void *code(const unsigned char *raw,unsigned bytes,const unsigned char *tail,unsigned tail_bytes)
{
    unsigned char *p;DWORD old;
    p=(unsigned char *)VirtualAlloc(NULL,bytes+tail_bytes,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if(!p)exit(3);memcpy(p,raw,bytes);memcpy(p+bytes,tail,tail_bytes);
    check(VirtualProtect(p,bytes+tail_bytes,PAGE_EXECUTE_READ,&old)!=0);
    check(FlushInstructionCache(GetCurrentProcess(),p,bytes+tail_bytes)!=0);return p;
}
typedef unsigned char (__fastcall *query_fn)(void *,void *,int,void *,signed char *);
typedef void (__fastcall *writer_fn)(void *,void *,unsigned,unsigned,unsigned,unsigned,unsigned);
int main(void)
{
    /* Only the omitted XML-miss path is replaced by a local epilogue returning AL=0. */
    static const unsigned char miss_tail[]={0xFF,0x05,0,0,0,0,0x30,0xC0,0x5E,0x5F,0x5D,0x5B,0x83,0xC4,0x20,0xC2,0x0C,0};
    static const unsigned char ret_tail[]={0xC3};
    unsigned char tail[sizeof miss_tail],out[16],expected[16];signed char max;
    unsigned season,cup,level,before;query_fn query;writer_fn writer;void *annual;
    memcpy(tail,miss_tail,sizeof tail);{UINT_PTR address=(UINT_PTR)&misses;memcpy(tail+2,&address,4);}
    query=(query_fn)code(query_raw,sizeof query_raw,tail,sizeof tail);
    writer=(writer_fn)code(writer_raw,sizeof writer_raw,ret_tail,0);
    clear_code=code(clear_raw,sizeof clear_raw,ret_tail,1);
    annual=code(annual_raw,sizeof annual_raw,ret_tail,1);
    memset(host,0xA7,sizeof host);memset(list_vtable,0,sizeof list_vtable);memset(host_vtable,0,sizeof host_vtable);
    list_vtable[0x2C/4]=(UINT_PTR)get_row;list_vtable[0x18/4]=(UINT_PTR)clear_rows;host_vtable[0x354/4]=(UINT_PTR)reset_owned;
    *(void **)host=host_vtable;*(void **)(host+0x1F4)=list_vtable;
    for(season=0;season<2;++season)for(cup=0;cup<3;++cup){
        host[0x204]=11;host[0x1FC]=11;
        for(level=0;level<11;++level){
            unsigned label=0x12340000+level,type=level?2:1,sub=0xABC00000+level;
            memset(rows[level],0xA7,16);memset(expected,0xA7,16);
            *(unsigned short *)expected=(unsigned short)counts[season][cup][level];
            memcpy(expected+4,&label,4);expected[8]=(unsigned char)type;expected[9]=0;
            memcpy(expected+12,&sub,4);
            writer(rows[level],NULL,(unsigned)counts[season][cup][level],label,type,0,sub);
            check(!memcmp(rows[level],expected,16));
            memset(out,0x5B,16);max=-7;before=gets;
            check(query(host,NULL,(int)level,out,&max)==1);
            check(gets==before+2&&max==11&&!memcmp(out,expected,16));
        }
        max=-7;before=gets;check(query(host,NULL,-1,NULL,&max)==1);check(max==11&&gets==before);
        /* Signed-byte negative and out-of-cache requests enter the omitted parser branch. */
        for(level=0;level<3;++level){
            int index=level==0?-1:level==1?11:128;
            memset(out,0x5B,16);memset(expected,0x5B,16);before=misses;
            check(query(host,NULL,index,out,NULL)==0);check(misses==before+1&&!memcmp(out,expected,16));
        }
        before=clears;run_annual(annual,host);
        check(clears==before+1&&!wrong_receiver);check(host[0x204]==0xFF&&host[0x1FC]==0&&host[0xF5]==0xFF&&host[0x13D]==0);
        memset(expected,0,16);check(!memcmp(rows[0],expected,16)&&!memcmp(rows[10],expected,16));
        max=-7;before=misses;check(query(host,NULL,-1,NULL,&max)==0);check(max==-7&&misses==before+1);
    }
    check(!wrong_receiver);check(clears==6&&gets==132&&misses==24);
    printf("{\"status\":\"%s\",\"checks\":%u,\"seasons\":2,\"cups\":3,\"cached_rows\":66,\"cache_get_calls\":%u,\"annual_clear_calls\":%u,\"owned_parser_misses\":%u,\"failures\":%u}\n",
        failures?"FAIL":"PASS_ORIGINAL_X86_RANKINFO_CACHE_WRITER_ANNUAL_DISPATCH_AND_CLEAR_SLICES",checks,gets,clears,misses,failures);
    VirtualFree((void *)query,0,MEM_RELEASE);VirtualFree((void *)writer,0,MEM_RELEASE);VirtualFree(clear_code,0,MEM_RELEASE);VirtualFree(annual,0,MEM_RELEASE);
    return failures?1:0;
}
