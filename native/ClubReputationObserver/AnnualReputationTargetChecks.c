/* Original annual reputation target/x87/third/quarter arithmetic,owned only. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "AnnualReputationTargetFixture.h"
static void *target_code,*trunc_code,*up_code,*down_code;
static unsigned char constants[5][4],team[0x80];
static int input_min,input_span,input_count,input_rank,input_old,input_target;
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x))++failures;}while(0)
__declspec(naked) static int original_target(void)
{__asm{
    push ebp
    push ebx
    sub esp,32
    mov eax,input_min
    mov [esp+0Ch],eax
    mov eax,input_span
    mov [esp+18h],eax
    mov eax,input_count
    mov ebp,eax
    mov ebx,input_rank
    call dword ptr target_code
    add esp,32
    pop ebx
    pop ebp
    ret
}}
__declspec(naked) static int original_up(void)
{__asm{
    push ebp
    xor ebp,ebp
    mov eax,input_old
    mov ecx,input_target
    call dword ptr up_code
    mov eax,ecx
    pop ebp
    ret
}}
__declspec(naked) static int original_down(void)
{__asm{
    push ebp
    push edi
    xor ebp,ebp
    lea edi,team
    mov ecx,input_target
    call dword ptr down_code
    mov eax,ebp
    pop edi
    pop ebp
    ret
}}
static unsigned char *copy_code(const unsigned char *raw,unsigned n,int tail)
{unsigned char *p=VirtualAlloc(NULL,n+1,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!p)exit(3);memcpy(p,raw,n);if(tail)p[n]=0xC3;return p;}
static void seal(void *p,unsigned n)
{DWORD previous;CHECK(VirtualProtect(p,n,PAGE_EXECUTE_READ,&previous)!=0);CHECK(FlushInstructionCache(GetCurrentProcess(),p,n)!=0);}
int main(void)
{
    unsigned i;INT32 delta;
    target_code=copy_code(target_raw,sizeof target_raw,1);trunc_code=copy_code(trunc_raw,sizeof trunc_raw,0);
    up_code=copy_code(up_raw,sizeof up_raw,1);down_code=copy_code(down_raw,sizeof down_raw,1);
    memcpy(constants,constant_raw,sizeof constants);
    for(i=0;i<sizeof constant_operands/sizeof constant_operands[0];++i){UINT_PTR p=(UINT_PTR)constants[constant_operands[i].index];memcpy((unsigned char *)target_code+constant_operands[i].offset,&p,4);}
    delta=(INT32)((UINT_PTR)trunc_code-(UINT_PTR)((unsigned char *)target_code+trunc_operand+4));memcpy((unsigned char *)target_code+trunc_operand,&delta,4);
    seal(target_code,sizeof target_raw+1);seal(trunc_code,sizeof trunc_raw);seal(up_code,sizeof up_raw+1);seal(down_code,sizeof down_raw+1);
    for(i=0;i<sizeof target_cases/sizeof target_cases[0];++i){const target_case *r=&target_cases[i];input_min=r->minimum;input_span=r->span;input_count=r->count;input_rank=r->rank;CHECK(original_target()==r->target);}
    for(i=0;i<sizeof actual_cases/sizeof actual_cases[0];++i){const actual_case *r=&actual_cases[i];int result;
        input_min=4842;input_span=4319;input_count=20;input_rank=r->rank;input_old=r->old;input_target=original_target();
        CHECK(input_target==r->target);memset(team,0xA7,sizeof team);*(short *)(team+0x70)=(short)input_old;
        result=input_target>input_old?original_up():original_down();CHECK(result==r->requested);
    }
    for(i=0;i<=10000;++i){input_old=(int)i;input_target=10000;CHECK(original_up()==(int)i+(10000-(int)i)/3);*(short *)(team+0x70)=(short)i;input_target=0;CHECK(original_down()==(int)i-(int)i/4);}
    printf("{\"status\":\"%s\",\"checks\":%u,\"actual_annual_requests\":16,\"target_cases\":%u,\"failures\":%u}\n",failures?"FAIL":"PASS_ORIGINAL_ANNUAL_TARGET_AND16_ACTUAL_ADJUSTMENTS_OWNED",checks,(unsigned)(sizeof target_cases/sizeof target_cases[0]),failures);
    VirtualFree(target_code,0,MEM_RELEASE);VirtualFree(trunc_code,0,MEM_RELEASE);VirtualFree(up_code,0,MEM_RELEASE);VirtualFree(down_code,0,MEM_RELEASE);return failures?1:0;
}
