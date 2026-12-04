#include "compdraw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

int fm08_uefa_pattern_draw_minimal(const complg_draw_t *,const compdraw_team_t *,int,int,
    compdraw_rnd_t,void *,int *,int *,complg_log_t,int *,int *);
static int checks;
static char last[1200];
static void logger(const char *format,...){va_list args;va_start(args,format);vsnprintf(last,sizeof last,format,args);va_end(args);}
static void need(int ok,const char *label){if(!ok){fprintf(stderr,"FAIL %s: %s\n",label,last);exit(1);}++checks;}
typedef struct{unsigned state;int calls;} rng_state;
static int next(void *p,int n){rng_state *r=p;++r->calls;r->state=r->state*1664525u+1013904223u;return (int)((r->state>>8)%(unsigned)n);}
static int bad(void *p,int n){(void)p;return n;}
static int pairs(const complg_draw_t *d,const compdraw_team_t *t,const int *slot){int x,j,n=0;for(x=0;x<36;++x)for(j=0;j<d->rows;++j){int v=d->plan[j*64+x],y=(v<0?-v:v)-1;if(y>x&&t[slot[x]].nation==t[slot[y]].nation)++n;}return n;}
static int untouched(const int *slot){int i;for(i=0;i<36;++i)if(slot[i]!=-777)return 0;return 1;}
int main(int argc,char **argv)
{
    FILE *f;complg_draw_t plans[3];int phase[437],cup,seed;
    if(argc!=3||!(f=fopen(argv[1],"rb")))return 2;
    if(fread(plans,sizeof plans,1,f)!=1)return 3;fclose(f);
    if(!(f=fopen(argv[2],"rb")))return 4;if(fread(phase,sizeof phase,1,f)!=1)return 5;fclose(f);
    need(sizeof(void *)==4&&sizeof(complg_draw_t)==1104&&phase[0]==1&&phase[1]==2008,"actual held2008 field/plan x86 layout");
    for(cup=0;cup<3;++cup){
        compdraw_team_t t[36];complg_draw_t verify=plans[cup];int i,first[36],slot[36],steps,count,minimum;
        verify.own=verify.rows;
        for(i=0;i<36;++i){int at=2+(cup*36+i)*4;t[i].uid=phase[at];t[i].nation=phase[at+1];t[i].coef=37-phase[at+3];}
        for(seed=1;seed<=3;++seed){rng_state rng={(unsigned)seed,0};memset(slot,0xFD,sizeof slot);
            need(fm08_uefa_pattern_draw_minimal(&plans[cup],t,36,679,next,&rng,slot,&steps,logger,&count,&minimum),"actual three-cup minimum-cost exact cover");
            need(compdraw_verify(&verify,t,36,679,slot,logger)&&pairs(&plans[cup],t,slot)==count&&count==minimum,"independent actual pair count and foreigncountry/pots/holder/calendar verifier");
            need(rng.calls==(plans[cup].pots*(plans[cup].block-1)),"one reference-sized RNG shuffle, no rerolls across cost budgets");
            if(cup==0)need(count==1,"ENG5pot1 exact minimum1; zero impossible by10outside endpoints versus8");
            if(seed==1)memcpy(first,slot,sizeof first);
            printf("CUP %d seed%d minimalpairs%d steps%d rng%d\n",plans[cup].uid,seed,count,steps,rng.calls);
        }
        {rng_state rng={1,0};need(fm08_uefa_pattern_draw_minimal(&plans[cup],t,36,679,next,&rng,slot,&steps,logger,&count,&minimum)&&!memcmp(slot,first,sizeof first),"same exact inputs/RNG produce same minimal draw");}
        for(i=0;i<36;++i)slot[i]=-777;
        need(!fm08_uefa_pattern_draw_minimal(&plans[cup],t,36,679,bad,NULL,slot,&steps,logger,&count,&minimum)&&untouched(slot),"bad RNG refuses without publishing partial assignment");
        if(cup==0){rng_state rng={1,0};need(!compdraw_run(&plans[cup],t,36,679,next,&rng,slot,&steps,logger)&&rng.calls==0,"legacy strict draw still rejects actual ENG5 case before RNG");}
    }
    printf("PASS %d actual2008-fields owned x86 checks; NOT runtime activated\n",checks);return 0;
}
