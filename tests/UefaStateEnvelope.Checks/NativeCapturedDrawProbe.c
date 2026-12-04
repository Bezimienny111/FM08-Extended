/* Offline-only bounded search experiment. Reads captured bytes, never opens FM. */
#include "Fm08UefaDraw.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <time.h>

int experiment_budget=20000;
static char message[2048];
static void logger(const char *format,...){va_list args;va_start(args,format);vsnprintf(message,sizeof message,format,args);va_end(args);}
static int random_next(void *context,int bound){unsigned *s=(unsigned *)context;*s=*s*1664525u+1013904223u;return (int)((*s>>8)%(unsigned)bound);}
int main(int argc,char **argv)
{
    unsigned char proposal[1748];complg_draw_t plans[3];FILE *f;
    int cup,seed,nseeds,holder;
    if(argc!=5||sizeof(void *)!=4||sizeof(complg_draw_t)!=1104)return 2;
    f=fopen(argv[1],"rb");if(!f||fread(proposal,sizeof proposal,1,f)!=1)return 3;fclose(f);
    f=fopen(argv[2],"rb");if(!f||fread(plans,sizeof plans,1,f)!=1)return 4;fclose(f);
    experiment_budget=atoi(argv[3]);nseeds=atoi(argv[4]);
    if(experiment_budget<20000||experiment_budget>2000000||nseeds<1||nseeds>100)return 5;
    holder=*(int *)(proposal+8);
    puts("cup,seed,budget,success,steps,milliseconds,verified,message");
    for(cup=0;cup<3;++cup)for(seed=1;seed<=nseeds;++seed){
        compdraw_team_t teams[36];int i,slots[36],steps=0,ok,verified=0;unsigned random=(unsigned)seed;clock_t begin;
        for(i=0;i<36;++i){const int *t=(const int *)(proposal+8+(cup*36+i)*16);teams[i].uid=t[0];teams[i].nation=t[1];teams[i].coef=37-t[3];}
        message[0]=0;begin=clock();ok=fm08_uefa_draw(&plans[cup],teams,36,cup==0?holder:0,random_next,&random,slots,&steps,logger);
        if(ok)verified=fm08_uefa_verify(&plans[cup],teams,36,cup==0?holder:0,slots,logger);
        printf("%d,%d,%d,%d,%d,%ld,%d,\"%s\"\n",plans[cup].uid,seed,experiment_budget,ok,steps,(long)((clock()-begin)*1000/CLOCKS_PER_SEC),verified,message);fflush(stdout);
        if(ok&&!verified)return 6;
    }
    return 0;
}
