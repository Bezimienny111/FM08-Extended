#include "Fm08UefaClubInfo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int checks;
static void need(int ok,const char *why){++checks;if(!ok){fprintf(stderr,"FAIL %s\n",why);exit(1);}}
static void read_exact(const char *path,void *out,size_t n)
{FILE *f=fopen(path,"rb");need(f!=NULL,"fixture open");need(fread(out,1,n,f)==n&&fgetc(f)==EOF,"fixture length");fclose(f);}
static int mode_value,prepare_result=1,check_value=1,original_calls,lookup_calls,team_null;
static int context_marker,team_marker,cup_marker,stock_marker;
static fm08_uefa_club_info_value prepared;
static int __cdecl mode(void *ctx){need(ctx==&context_marker,"owned API context");return mode_value;}
static const void *__cdecl team(void *ctx,void *properties)
{need(ctx==&context_marker&&properties==&context_marker,"request-local properties ABI");return team_null?NULL:&team_marker;}
static int __cdecl prepare(void *ctx,const void *t,fm08_uefa_club_info_value *p)
{need(ctx==&context_marker&&t==&team_marker,"prepare gets exact team");*p=prepared;return prepare_result;}
static int __cdecl check(void *ctx,const fm08_uefa_club_info_value *p)
{need(ctx==&context_marker&&!memcmp(p,&prepared,sizeof *p),"checked copied value");return check_value;}
static const void *__cdecl competition(void *ctx,int uid,int season)
{need(ctx==&context_marker&&uid==prepared.cup_uid&&season==prepared.season,"season-bound COMP lookup");++lookup_calls;return &cup_marker;}
static const void *__fastcall original(void *properties,void *unused)
{need(properties==&context_marker&&!unused,"original ECX ABI");++original_calls;return &stock_marker;}
int main(int argc,char **argv)
{
    static const int cups[3]={1301394,1301396,99000001};
    fm08_uefa_qualifying_state s,base,before;fm08_uefa_qualifier_metadata m,mbefore;
    fm08_uefa_qualifying_node info;fm08_uefa_club_info_api a={0};
    int i,j,n,count,out,expected[1024],field[128],wins[64],extra[16],played=0,progress;
    need(argc==3,"arguments");read_exact(argv[1],&s,sizeof s);read_exact(argv[2],&m,sizeof m);
    before=s;mbefore=m;need(fm08_uefa_qualifier_metadata_valid(&s,&m),"actual paused source metadata");
    for(i=0;i<m.count;++i){out=-777;need(fm08_uefa_club_info_project(&s,&m,m.clubs[i].uid,m.clubs[i].nation,&out)==1
        &&(out==cups[0]||out==cups[1]||out==cups[2]),"every actual entrant receives a current cup");}
    need(!memcmp(&s,&before,sizeof s)&&!memcmp(&m,&mbefore,sizeof m),"projection is source-readonly");
    out=-777;need(fm08_uefa_club_info_project(&s,&m,2147483000,m.clubs[0].nation,&out)==1&&out==0,"European nonentrant has no invented place");
    out=-777;need(fm08_uefa_club_info_project(&s,&m,2147483000,2147483000,&out)==0&&out==-777,"other continent remains stock");
    out=-777;need(fm08_uefa_club_info_project(&s,&m,m.clubs[0].uid,m.clubs[0].nation+1,&out)==-1&&out==-777,"identity mismatch no output");
    m.season++;need(fm08_uefa_club_info_project(&s,&m,m.clubs[0].uid,m.clubs[0].nation,&out)==-1,"season mismatch refused");m=mbefore;
    need(fm08_uefa_qualifying_init(s.season,s.shape,&s.direct[0][0],&base),"own clean graph from actual allocated cohort");
    memset(expected,-1,sizeof expected);
    for(n=0;n<22;++n){need(fm08_uefa_qualifying_node_info(&base,n,&info),"initial node");
        for(i=0;i<info.direct;++i){for(j=0;j<m.count&&m.clubs[j].uid!=base.direct[n][i];++j){}need(j<m.count,"initial UID mapping");expected[j]=info.cup;}}
    while(base.completed!=0x7FFFFu){progress=0;
        for(n=0;n<19;++n){if(base.completed&(1u<<n))continue;
            count=fm08_uefa_qualifying_field(&base,n,field,128);if(count==-2)continue;
            need(count>=0&&fm08_uefa_qualifying_node_info(&base,n,&info)&&count==info.teams,"resolved round field");
            if(!count){need(fm08_uefa_qualifying_draw(&base,n,field,0,NULL,0),"empty round draw");}
            else {for(i=0;i<16;++i)extra[i]=i;
                need(fm08_uefa_qualifying_draw(&base,n,field,count,n==0?extra:NULL,n==0?44-base.shape[0]:0),"owned deterministic round draw");}
            for(i=0;i<count;++i){for(j=0;j<m.count&&m.clubs[j].uid!=field[i];++j){}need(j<m.count,"resolved participant mapping");if(info.cup>expected[j])expected[j]=info.cup;}
            for(i=0;i<m.count;++i){need(fm08_uefa_club_info_project(&base,&m,m.clubs[i].uid,m.clubs[i].nation,&out)==1
                &&out==cups[expected[i]],"all current cups match completed route, including CL to lower cup");}
            for(i=0;i<count/2;++i)wins[i]=field[2*i+(n&1)];
            need(fm08_uefa_qualifying_complete(&base,base.season,info.cup,info.native_stage,wins,count/2),"owned result completion");
            ++played;progress=1;break;
        }
        need(progress,"graph advances");
    }
    need(played==19&&!memcmp(&s,&before,sizeof s)&&!memcmp(&m,&mbefore,sizeof m),"all route probes leave real capture unchanged");
    a.abi=1;a.context=&context_marker;a.mode=mode;a.team=team;a.prepare=prepare;a.check=check;a.competition=competition;a.original=original;
    need(fm08_uefa_club_info_configure(&a)==1,"owned transport configure");need(!fm08_uefa_club_info_configure(&a),"no reconfigure");
    need(fm08_uefa_club_info_current(&context_marker,NULL)==&stock_marker&&original_calls==1,"classic exact stock");
    mode_value=1;prepared.team=1;prepared.nation=765;prepared.season=2007;prepared.cup_uid=cups[2];prepared.epoch=2;prepared.events=8;prepared.token=4;
    need(fm08_uefa_club_info_current(&context_marker,NULL)==&cup_marker&&lookup_calls==1&&original_calls==1,"modern actual Conference ignores stale stock");
    prepared.cup_uid=0;need(!fm08_uefa_club_info_current(&context_marker,NULL)&&original_calls==1,"modern no participation never leaks old stock");
    prepared.cup_uid=cups[0];check_value=0;need(!fm08_uefa_club_info_current(&context_marker,NULL)&&lookup_calls==1,"stale world/season rejected before lookup");check_value=1;
    prepare_result=0;need(fm08_uefa_club_info_current(&context_marker,NULL)==&stock_marker,"other context delegates");prepare_result=-1;
    need(!fm08_uefa_club_info_current(&context_marker,NULL),"invalid modern publication no stock substitute");prepare_result=1;
    mode_value=-1;need(!fm08_uefa_club_info_current(&context_marker,NULL),"load/transition refuses UI query");
    mode_value=1;team_null=1;need(fm08_uefa_club_info_current(&context_marker,NULL)==&stock_marker,"national or reserve context unchanged");
    printf("PASS %d checks; actual cohort%d,19 owned qualifying rounds; projection/transport only, no FM writes\n",checks,m.count);return 0;
}
