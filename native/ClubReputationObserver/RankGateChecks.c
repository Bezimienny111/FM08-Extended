#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "RankGateFixture.h"
static unsigned char seat[8],round_data[0x30];
static unsigned char high_rank,low_rank,disabled;
static void *common_code,*third_code;
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL:%u:%s\n",__LINE__,#x);return 1;}}while(0)
__declspec(naked) static int common(void)
{
    __asm{
        push edi
        sub esp,32
        mov al,low_rank
        mov byte ptr [esp+0dh],al
        mov al,high_rank
        mov byte ptr [esp+0eh],al
        mov al,disabled
        mov byte ptr [esp+0fh],al
        mov edi,offset seat
        call dword ptr common_code
        add esp,32
        pop edi
        ret
    }
}
__declspec(naked) static int third_prefix(void)
{
    __asm{
        mov edx,offset round_data
        mov al,byte ptr [seat+6]
        mov cl,low_rank
        call dword ptr third_code
        ret
    }
}
static void *clone(const unsigned char *raw,unsigned bytes,const unsigned *offsets,unsigned count,unsigned width)
{
    static const unsigned char success[]={0xb8,1,0,0,0,0xc3},failure[]={0x33,0xc0,0xc3};
    unsigned char *p=VirtualAlloc(NULL,bytes+9,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    unsigned i;int32_t displacement;
    if(!p)return NULL;memcpy(p,raw,bytes);memcpy(p+bytes,success,6);memcpy(p+bytes+6,failure,3);
    for(i=0;i<count;++i){
        displacement=(int32_t)(bytes+6-offsets[i]-width);
        if(width==4)memcpy(p+offsets[i],&displacement,4);
        else{if(displacement>127)return NULL;p[offsets[i]]=(unsigned char)displacement;}
    }
    if(!FlushInstructionCache(GetCurrentProcess(),p,bytes+9))return NULL;
    return p;
}
int main(void)
{
    unsigned i;int eligible,podium;unsigned legitimate=0,prevented=0;
    common_code=clone(common_raw,sizeof common_raw,common_branches,sizeof common_branches/sizeof *common_branches,4);
    third_code=clone(third_raw,sizeof third_raw,third_branches,sizeof third_branches/sizeof *third_branches,1);
    CHECK(common_code && third_code);
    /* Reproduce the actual default Q1 current/high/low0/0/0 and1/1/1. */
    for(i=0;i<2;++i){seat[6]=high_rank=low_rank=(unsigned char)i;disabled=0;CHECK(common()==1);}
    for(i=0;i<sizeof rank_cases/sizeof *rank_cases;++i){
        const rank_case *c=&rank_cases[i];
        seat[6]=c->current;high_rank=c->high;low_rank=c->low;disabled=0;
        *(unsigned short *)(round_data+0x2a)=(unsigned short)c->matches;
        eligible=common();
        if(c->current==2){CHECK(!third_prefix());podium=0;}
        else podium=eligible && (c->current==0 || (c->current==1 && c->winner_low==0));
        CHECK(podium==(c->stage==5));
        if(c->stage==5)++legitimate;else ++prevented;
        disabled=1;CHECK(!common());disabled=0;
    }
    CHECK(legitimate==6 && prevented==62);
    /* Explicit guard bounds, not a model substituting for original branches. */
    high_rank=low_rank=0;seat[6]=255;CHECK(!common());seat[6]=3;CHECK(!common());
    high_rank=0;low_rank=9;seat[6]=0;CHECK(!common());
    seat[6]=low_rank=2;*(unsigned short *)(round_data+0x2a)=2;CHECK(!third_prefix());
    *(unsigned short *)(round_data+0x2a)=1;CHECK(third_prefix());
    CHECK(VirtualFree(common_code,0,MEM_RELEASE));CHECK(VirtualFree(third_code,0,MEM_RELEASE));
    printf("{\"status\":\"PASS_ORIGINAL_X86_PODIUM_GATE_AND_SF_THIRD_PREFIX_OWNED_NOT_FM\",\"checks\":%u,\"actual_xml_rank_records\":68,\"nonfinal_rank_records_without_podium\":62,\"real_final_rank_records_eligible\":6}\n",checks);
    return 0;
}
