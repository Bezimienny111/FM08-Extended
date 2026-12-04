#include <windows.h>
#include <stdio.h>
#include <intrin.h>
static volatile long coefficient_projection_busy;
static unsigned int checks,holds,collects,results,seen_caller,expected_caller,before_sp,after_sp;
static void *seen_comp,*seen_node,*seen_array,*seen_stats,*seen_unused;
#define CHECK(x,n) do{++checks;if(!(x)){printf("FAIL %s\n",n);return 1;}}while(0)
__declspec(noreturn) static void annual_hold(int r,int u,int y)
{(void)r;(void)u;(void)y;++holds;RaiseException(0xE0001234,0,0,NULL);for(;;)Sleep(1);}
static int __fastcall fm08_uefa_runtime_collect(void *c,void *u,void *n,void *a)
{++collects;seen_comp=c;seen_unused=u;seen_node=n;seen_array=a;return 17;}
static void __cdecl fm08_uefa_runtime_result_from_caller(void *c,void *s,unsigned int caller)
{++results;seen_comp=c;seen_stats=s;seen_caller=caller;}
// Exact function bodies extracted from the source under test with hashes.
#include "PrivateProjectionWrappers.inc"
static __declspec(naked) void invoke_result(void)
{
    __asm {mov before_sp,esp
        push 34567890h
        mov ecx,12345678h
        mov edx,23456789h
        call fm08_uefa_private_result
after_call:
        mov expected_caller,offset after_call
        mov after_sp,esp
        ret}
}
int main(void)
{
    int result,failed=0;
    result=fm08_uefa_private_collect((void *)1,(void *)2,(void *)3,(void *)4);
    CHECK(result==17&&collects==1&&seen_comp==(void *)1&&seen_unused==(void *)2&&seen_node==(void *)3&&seen_array==(void *)4,"collector delegates exact ABI/arguments");
    invoke_result();CHECK(before_sp==after_sp&&results==1&&seen_comp==(void *)0x12345678&&seen_stats==(void *)0x34567890,"result wrapper RET4 and args");
    CHECK(seen_caller==expected_caller,"result authenticates ACTUAL native caller not new wrapper return address");
    coefficient_projection_busy=1;
    __try {fm08_uefa_private_collect((void *)1,0,0,0);}__except(EXCEPTION_EXECUTE_HANDLER){failed++;}
    __try {invoke_result();}__except(EXCEPTION_EXECUTE_HANDLER){failed++;}
    CHECK(failed==2&&holds==2&&collects==1&&results==1,"busy generic reentry held before Runtime callbacks");
    printf("PASS %u extracted projection reentry/caller x86 checks SOURCE_OWNED_NOT_FM\n",checks);return 0;
}
