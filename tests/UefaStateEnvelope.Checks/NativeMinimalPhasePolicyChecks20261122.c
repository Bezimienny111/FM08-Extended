#include "Fm08UefaDraw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
static int checks;
static char last[1200];
static void log_line(const char *format,...){va_list a;va_start(a,format);vsnprintf(last,sizeof last,format,a);va_end(a);}
static void need(int value,const char *label){if(!value){fprintf(stderr,"FAIL %s: %s\n",label,last);exit(1);}++checks;}
static int rnd(void *ctx,int upper){unsigned *p=ctx;*p=*p*1664525u+1013904223u;return (int)((*p>>8)%(unsigned)upper);}
static int domestic(const complg_draw_t *d,const compdraw_team_t *t,const int *s){int n=0,i,j;for(i=0;i<36;i++)for(j=0;j<d->rows;j++){int v=d->plan[j*64+i],o=(v<0?-v:v)-1;if(o>i&&t[s[i]].nation==t[s[o]].nation)n++;}return n;}
int main(int argc,char **argv)
{
    complg_draw_t p[3],accepted[3];int phase[437],allslots[3][36],c,i;FILE *f;
    if(argc!=4||!(f=fopen(argv[1],"rb")))return 2;if(fread(p,sizeof p,1,f)!=1)return 3;fclose(f);
    if(!(f=fopen(argv[2],"rb")))return 4;if(fread(phase,sizeof phase,1,f)!=1)return 5;fclose(f);
    for(c=0;c<3;c++){
        compdraw_team_t t[36];int steps,n;unsigned rng=42;complg_draw_t changed;
        for(i=0;i<36;i++){int at=2+(c*36+i)*4;t[i].uid=phase[at];t[i].nation=phase[at+1];t[i].coef=37-phase[at+3];}
        need(fm08_uefa_draw_minimal(&p[c],t,36,c==0?679:0,rnd,&rng,allslots[c],&steps,log_line,&accepted[c]),"new DLL draw publication succeeds on actual2008field");
        n=domestic(&p[c],t,allslots[c]);need(n==(c==0?1:0),"actual minimum1/0/0 domestic fixtures");
        need(fm08_uefa_verify(&accepted[c],t,36,c==0?679:0,allslots[c],log_line),"new DLL independently replays minimum on persisted accepted plan");
        need(accepted[c].have==(0x23F|(n?0x100|(n<<16):0))&&accepted[c].own==(n?p[c].rows:0),"persisted policyV1/count marker exact; no exception limit for zero domestic games");
        need(!memcmp(p[c].plan,accepted[c].plan,sizeof p[c].plan),"fixed homeaway/day/pot matrix unchanged");
        changed=accepted[c];changed.have^=0x01000000;
        need(!fm08_uefa_verify(&changed,t,36,c==0?679:0,allslots[c],log_line),"unknown policy flags refuse");
        if(c==0){
            int x,y,found=0;
            changed=accepted[c];changed.have+=1<<16;
            need(!fm08_uefa_verify(&changed,t,36,679,allslots[c],log_line),"forged domestic count refuses");
            for(x=0;x<36&&!found;x++)for(y=x+1;y<36&&!found;y++)if(x/9==y/9){
                int candidate[36],tmp,count;memcpy(candidate,allslots[c],sizeof candidate);tmp=candidate[x];candidate[x]=candidate[y];candidate[y]=tmp;
                count=domestic(&p[c],t,candidate);changed=accepted[c];changed.have=0x23F|0x100|(count<<16);
                if(count>1&&count<=144&&compdraw_verify(&changed,t,36,679,candidate,log_line)){
                    need(!fm08_uefa_verify(&changed,t,36,679,candidate,log_line),"otherwise-valid draw with MORE domestic games than the true minimum refuses");found=1;
                }
            }
            need(found,"actual field provides independent nonminimal-but-otherwise-valid counterexample");
        }
        printf("CUP%d persisted domestic%d flags%X steps%d\n",p[c].uid,n,accepted[c].have,steps);
    }
    if(!(f=fopen(argv[3],"wb")))return 6;need(fwrite(accepted,sizeof accepted,1,f)==1&&fclose(f)==0,"persist accepted plan records for subsequent codec/readback checks");
    printf("PASS %d actual-field DLL minimum-policy and persistence checks; NOT FM runtime\n",checks);return 0;
}
