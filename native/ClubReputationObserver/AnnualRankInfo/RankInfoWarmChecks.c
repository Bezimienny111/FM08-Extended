/* Entire original D6C930,owned virtual getter. No XML/native process access. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "RankInfoWarmFixture.h"
static unsigned char host[0x208],before[0x208];
static UINT_PTR vtable[0x288/4];static void *warm_code;
static unsigned pattern,checks,failures,calls,rows,bad,count_calls;
static int maximum_value,row_mode,return_value;
#define CHECK(x) do{++checks;if(!(x))++failures;}while(0)
static unsigned char __fastcall get(void *self,void *unused,int index,void *out,signed char *maximum)
{
    (void)unused;++calls;if(self!=host)++bad;
    if(maximum){++count_calls;if(out||index!=-1||rows)++bad;*maximum=(signed char)maximum_value;}
    else {unsigned index_word=(unsigned)index;
        if(!out||!count_calls||(unsigned char)index!=rows||(index_word&0xFFFFFF00u)!=(pattern&0xFFFFFF00u))++bad;
        memset(out,row_mode?0xFF:0,16);*(short *)out=(short)(row_mode?-32768:32767);++rows;
    }
    return (unsigned char)return_value;
}
__declspec(naked) static void original_warm(void)
{__asm{
    push edi
    sub esp,80
    mov edi,esp
    mov eax,pattern
    mov ecx,20
    cld
    rep stosd
    add esp,48
    lea ecx,host
    call dword ptr warm_code
    add esp,32
    pop edi
    ret
}}
int main(void)
{
    static const unsigned patterns[]={0,0xA7A7A7A7u,0xFFFFFFFFu,0x12345678u};
    DWORD old;unsigned i,cases=0;int n,mode,result;
    warm_code=VirtualAlloc(NULL,sizeof warm_raw,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!warm_code)return 3;
    memcpy(warm_code,warm_raw,sizeof warm_raw);CHECK(VirtualProtect(warm_code,sizeof warm_raw,PAGE_EXECUTE_READ,&old)!=0);CHECK(FlushInstructionCache(GetCurrentProcess(),warm_code,sizeof warm_raw)!=0);
    vtable[0x284/4]=(UINT_PTR)get;
    for(i=0;i<4;++i)for(n=-128;n<=127;++n)for(mode=0;mode<2;++mode)for(result=0;result<2;++result){
        pattern=patterns[i];maximum_value=n;row_mode=mode;return_value=result;calls=rows=bad=count_calls=0;
        memset(host,0xA7,sizeof host);*(UINT_PTR *)host=(UINT_PTR)vtable;memcpy(before,host,sizeof host);
        original_warm();CHECK(!bad);CHECK(count_calls==1);CHECK(rows==(unsigned)(n>0?n:0));CHECK(calls==rows+1);CHECK(!memcmp(host,before,sizeof host));++cases;
    }
    printf("{\"Status\":\"%s\",\"Checks\":%u,\"Cases\":%u,\"Failures\":%u}\n",failures?"FAIL":"PASS_WHOLE_ORIGINAL_WARMER_IGNORES_ROW_CONTENT_AND_RETURN_AL",checks,cases,failures);
    VirtualFree(warm_code,0,MEM_RELEASE);return failures?1:0;
}
