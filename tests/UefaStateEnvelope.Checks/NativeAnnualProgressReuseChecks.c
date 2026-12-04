#include "Fm08UefaAnnualBoundary.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static fm08_uefa_annual_boundary_state saved;
static fm08_uefa_runtime_full_snapshot captured,live;
static unsigned int token,date;
static int calls,checks;
#define CHECK(x) do{if(!(x)){printf("FAIL line%d\n",__LINE__);return 1;}++checks;}while(0)
static unsigned int __cdecl get_token(void){return token;}
static unsigned int __cdecl get_date(void){return date;}
static int __cdecl ready(void){return 1;}
static void __cdecl yield(void){++calls;}
static int __cdecl export_full(fm08_uefa_runtime_full_snapshot *p,unsigned int n)
{if(n!=sizeof *p)return 0;memcpy(p,&live,n);return 1;}
static int __cdecl ack(const fm08_uefa_qualifying_state *p,unsigned int n,unsigned int e,unsigned int w)
{(void)p;(void)n;(void)e;(void)w;++calls;return 0;}
static int __cdecl prepare(const fm08_uefa_qualifying_state *p,const fm08_uefa_qualifier_metadata *m,
    compdraw_rnd_t r,void *c,complg_log_t l)
{(void)p;(void)m;(void)r;(void)c;(void)l;++calls;return 0;}
static int __cdecl random_value(void *c,int bound){(void)c;(void)bound;++calls;return 0;}
static void __cdecl log_value(const char *f,...){(void)f;}
static fm08_uefa_annual_boundary_api api={get_token,get_date,yield,export_full,ack,prepare,
    random_value,NULL,log_value,ready,NULL,NULL,NULL,NULL};
static void reset(void)
{
    fm08_uefa_annual_boundary_control=saved;
    fm08_uefa_annual_boundary_control.active=0;
    fm08_uefa_annual_boundary_control.phase=2;
    fm08_uefa_annual_boundary_control.result=1;
    token=saved.world_token;date=saved.date;live=captured;calls=0;
}
static int read_file(const char *path,void *out,unsigned int bytes,long offset)
{FILE *f=fopen(path,"rb");int ok=f&&fseek(f,offset,SEEK_SET)==0&&fread(out,bytes,1,f)==1;if(f)fclose(f);return ok;}
int main(int argc,char **argv)
{
    int i,result;
    CHECK(argc==3);
    CHECK(read_file(argv[1],&saved,sizeof saved,0)&&read_file(argv[2],&captured,sizeof captured,64));
    CHECK(saved.abi==2&&saved.decision==3&&saved.source_year==2007&&saved.target_year==2008
        &&captured.annual.drawn==17&&captured.annual.revision==2&&!captured.annual.completed);
    reset();result=fm08_uefa_annual_boundary_begin_with_api(1301396,&live,&api);
    CHECK(result==2&&!calls&&fm08_uefa_annual_boundary_control.generation==saved.generation);
    CHECK(fm08_uefa_annual_boundary_begin_with_api(99000001,&live,&api)==2&&!calls);
    for(i=0;i<9;++i){
        reset();
        if(i==0)fm08_uefa_annual_boundary_control.decision=1;
        if(i==1)++token;
        if(i==2)++date;
        if(i==3)++fm08_uefa_annual_boundary_control.target_year;
        if(i==4)++live.retired_events;
        if(i==5)++live.phase.status.world_epoch;
        if(i==6)++live.phase.cards[0].points[0];
        if(i==7)live.annual.revision|=1u<<27;
        if(i==8)++fm08_uefa_annual_boundary_control.plan.direct[0][0];
        result=fm08_uefa_annual_boundary_begin_with_api(1301396,&live,&api);
        CHECK(result<0&&!calls);
    }
    printf("PASS %d actual-state annual-progress reuse checks; no FM process access, no RNG/prepare/ACK rerun\n",checks);
    return 0;
}
