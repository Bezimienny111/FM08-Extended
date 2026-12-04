/* Original reputation arithmetic and x87 conversion in owned memory only.
 * Surrounding virtual-player context and actual match use are NOT replayed. */
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "VirtualStrengthFixture.h"
static void *base_code,*combined_code,*clamp_code,*trunc_code;
static unsigned char scale_bytes[8],offset_bytes[8];
static int input_rep,input_limited,input_base,input_draw;
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL:%u:%s rep=%d limited=%d base=%d draw=%d\n",__LINE__,#x,input_rep,input_limited,input_base,input_draw);return 1;}}while(0)
__declspec(naked) static int original_base(void)
{
    __asm{
        push ebx
        push edi
        sub esp,64
        mov eax,input_rep
        call dword ptr base_code
        mov eax,input_rep
        mov ebx,input_limited
        call dword ptr combined_code
        mov eax,edi
        add esp,64
        pop edi
        pop ebx
        ret
    }
}
__declspec(naked) static int original_clamp(void)
{
    __asm{
        push edi
        mov edi,input_base
        mov eax,input_draw
        call dword ptr clamp_code
        mov eax,edi
        pop edi
        ret
    }
}
static unsigned char *copy_code(const unsigned char *raw,unsigned bytes,int append_ret)
{
    unsigned char *p=VirtualAlloc(NULL,bytes+1,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!p)return NULL;
    memcpy(p,raw,bytes);if(append_ret)p[bytes]=0xc3;
    return p;
}
static int seal(void *p,unsigned bytes)
{
    DWORD old;
    return VirtualProtect(p,bytes,PAGE_EXECUTE_READ,&old) && FlushInstructionCache(GetCurrentProcess(),p,bytes);
}
static int predicted_clamp(int base,int draw)
{
    int value=base-20+draw;
    if(value>150)value=(value-150)/3+150;
    return value<1?1:(value>200?200:value);
}
int main(void)
{
    unsigned rep,limited,draw;int base,combined,expected,actual;
    uint32_t address;int32_t displacement;
    base_code=copy_code(base_raw,sizeof base_raw,1);
    combined_code=copy_code(combined_raw,sizeof combined_raw,1);
    clamp_code=copy_code(clamp_raw,sizeof clamp_raw,1);
    trunc_code=copy_code(trunc_raw,sizeof trunc_raw,0);
    CHECK(base_code && combined_code && clamp_code && trunc_code);
    memcpy(scale_bytes,scale_raw,8);memcpy(offset_bytes,offset_raw,8);
    address=(uint32_t)scale_bytes;memcpy((unsigned char *)combined_code+scale_operand,&address,4);
    address=(uint32_t)offset_bytes;memcpy((unsigned char *)combined_code+offset_operand,&address,4);
    displacement=(int32_t)((unsigned char *)trunc_code-((unsigned char *)combined_code+trunc_operand+4));
    memcpy((unsigned char *)combined_code+trunc_operand,&displacement,4);
    CHECK(seal(base_code,sizeof base_raw+1) && seal(combined_code,sizeof combined_raw+1) && seal(clamp_code,sizeof clamp_raw+1) && seal(trunc_code,sizeof trunc_raw));
    for(rep=0;rep<=10000;++rep){
        base=(int)rep/40-30;combined=(base+expected_trunc[rep])/2;
        expected=base>combined?base:combined;
        for(limited=0;limited<2;++limited){
            input_rep=(int)rep;input_limited=(int)limited;
            actual=original_base();
            combined=limited?(expected/2>80?80:expected/2):expected;
            CHECK(actual==combined);
            for(draw=0;draw<40;++draw){
                input_base=actual;input_draw=(int)draw;
                CHECK(original_clamp()==predicted_clamp(actual,(int)draw));
            }
        }
    }
    /* Print conditional examples;no context,donor or RNG use is asserted. */
    printf("{\"examples\":[");
    for(rep=0;rep<sizeof example_reps/sizeof *example_reps;++rep){
        input_rep=example_reps[rep];input_limited=0;base=original_base();
        input_base=base;input_draw=0;actual=original_clamp();input_draw=39;combined=original_clamp();
        printf("%s{\"reputation\":%d,\"branch_bl\":0,\"base\":%d,\"post_noise_min\":%d,\"post_noise_max\":%d}",rep?",":"",input_rep,base,actual,combined);
    }
    printf("]}\n");
    CHECK(VirtualFree(base_code,0,MEM_RELEASE));CHECK(VirtualFree(combined_code,0,MEM_RELEASE));
    CHECK(VirtualFree(clamp_code,0,MEM_RELEASE));CHECK(VirtualFree(trunc_code,0,MEM_RELEASE));
    printf("{\"status\":\"PASS_ORIGINAL_VIRTUAL_REPUTATION_ARITHMETIC_NOT_FULL_PLAYER_OR_MATCH\",\"checks\":%u,\"reputation_inputs\":10001,\"branch_values\":2,\"noise_inputs\":40}\n",checks);
    return 0;
}
