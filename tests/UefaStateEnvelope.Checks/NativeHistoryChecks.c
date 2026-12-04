#include "Fm08UefaHistory.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
static int checks,mode=1,valid=1,stock_calls,bad,history_state,write_calls,write_ok=1;
static const void *w,*r,*t;static unsigned int before_stack,after_stack,answer;
static void need(int yes,const char *why){++checks;if(!yes){fprintf(stderr,"FAIL %s\n",why);exit(1);}}
static int __cdecl prepare(void *ctx,const void *comp,fm08_uefa_history_pair *p)
{
    need(ctx==(void *)17&&comp==(void *)19,"provider context and receiver");
    p->winner=(void *)101;p->runner=(void *)102;p->season=2007;p->epoch=3;p->token=77;
    if(bad==1)p->winner=NULL;if(bad==2)p->runner=p->winner;if(bad==3)p->season=0;
    if(bad==4)p->epoch=0;if(bad==5)p->token=0;return mode;
}
static int __cdecl check(void *ctx,const void *comp,const fm08_uefa_history_pair *p)
{need(ctx==(void *)17&&comp==(void *)19&&p->winner==(void *)101,"same source before out publication");return valid;}
static unsigned char __fastcall stock(const void *comp,void *unused,const void **a,const void **b,const void **c)
{(void)unused;need(comp==(void *)19&&a&&b&&c,"original receives all arguments");++stock_calls;*a=(void *)1;*b=(void *)2;*c=(void *)3;return 7;}
static int __cdecl current(void *ctx,const void *comp,const fm08_uefa_history_pair *p)
{need(ctx==(void *)17&&comp==(void *)19&&p->winner==(void *)101&&p->runner==(void *)102,"current history checks exact native final pair");return history_state;}
static void __cdecl commit(void *ctx,const void *comp)
{need(ctx==(void *)17&&comp==(void *)19,"native history writer receives canonical receiver");++write_calls;if(write_ok)history_state=1;}
static void __declspec(naked) invoke(void)
{
    __asm {
        mov before_stack,esp
        lea eax,t
        push eax
        lea eax,r
        push eax
        lea eax,w
        push eax
        mov ecx,19
        mov edx,12345678h
        call fm08_uefa_history_winners
        movzx eax,al
        mov answer,eax
        mov after_stack,esp
        ret
    }
}
int main(void)
{
    fm08_uefa_history_api api={2,(void *)17,prepare,check,stock,current,commit},wrong=api;int i;
    need(!fm08_uefa_history_configure(NULL),"null config refused");wrong.abi=3;
    need(!fm08_uefa_history_configure(&wrong),"unknown ABI refused");
    need(fm08_uefa_history_configure(&api),"configured");need(!fm08_uefa_history_configure(&api),"no reconfigure");
    invoke();need(answer==1&&w==(void *)101&&r==(void *)102&&!t,"actual final pair and no invented third place");
    need(before_stack==after_stack,"real x86 RET12 exact");need(!stock_calls,"modern result does not use legacy fallback");
    mode=0;invoke();need(answer==7&&w==(void *)1&&r==(void *)2&&t==(void *)3&&stock_calls==1,"stock class result preserved");
    need(before_stack==after_stack,"stock RET12 exact");mode=-1;w=(void *)31;r=(void *)32;t=(void *)33;
    invoke();need(answer==0&&w==(void *)31&&r==(void *)32&&t==(void *)33,"invalid modern state writes no result");mode=1;
    for(i=1;i<=5;++i){bad=i;invoke();need(answer==0&&w==(void *)31&&r==(void *)32&&t==(void *)33,"malformed final pair cannot change outputs");}
    bad=0;valid=0;invoke();need(answer==0&&w==(void *)31,"changed world refused");valid=1;
    need(!fm08_uefa_history_winners((void *)19,NULL,NULL,&r,&t),"missing winner output refused");
    need(!fm08_uefa_history_winners((void *)19,NULL,&w,&w,&t),"aliased output slots refused");
    need(stock_calls==1&&fm08_uefa_history_events[2]==1,"only verified modern call projects a result");
    need(fm08_uefa_history_finish((void *)19)==1&&write_calls==1&&history_state==1,
        "actual missing/stale history finalized through native writer exactly once");
    need(fm08_uefa_history_finish((void *)19)==2&&write_calls==1,"matching history cannot be archived and re-awarded again");
    mode=0;need(!fm08_uefa_history_finish((void *)19)&&write_calls==1,"classic receiver is not finalized by mod");mode=-1;
    need(fm08_uefa_history_finish((void *)19)==-1&&write_calls==1,"unready world cannot write");mode=1;
    history_state=-1;need(fm08_uefa_history_finish((void *)19)==-1&&write_calls==1,"foreign/future native history is refused");
    history_state=0;valid=0;need(fm08_uefa_history_finish((void *)19)==-1&&write_calls==1,"changed world does not call writer");valid=1;
    for(i=1;i<=5;++i){bad=i;need(fm08_uefa_history_finish((void *)19)==-1&&write_calls==1,"malformed final cannot be stored");}bad=0;
    write_ok=0;need(fm08_uefa_history_finish((void *)19)==-1&&write_calls==2&&history_state==0,
        "native writer refusal is not claimed as a successful trophy");
    need(fm08_uefa_history_events[5]==1&&fm08_uefa_history_events[6]==1&&fm08_uefa_history_events[7]>=8,
        "separate committed/already/refused history diagnostics");
    printf("PASS %d history getter, native commit idempotence/refusal and x86 RET12 checks\n",checks);return 0;
}
