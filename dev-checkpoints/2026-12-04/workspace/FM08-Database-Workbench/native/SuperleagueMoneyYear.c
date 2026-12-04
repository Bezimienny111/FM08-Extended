#include "SuperleagueMoneyYear.h"
#include <intrin.h>
#include <string.h>
#define SG_YEAR_MAGIC 0x53475931u
typedef char year_size[sizeof(sg_money_year)==4832?1:-1];
static volatile long year_busy;
static int nonzero(const unsigned char *p,int n){int i;for(i=0;i<n;++i)if(p[i])return 1;return 0;}
static unsigned int monthly(int season,int g)
{return (unsigned int)((season+(g>=6))*10000+((6+g)%12+1)*100+1);}
static int valid_day(unsigned int d)
{
    int y=(int)(d/10000),m=(d/100%100),day=(int)(d%100);
    int days[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(y<1900||y>2201||m<1||m>12||day<1)return 0;
    if(y%4==0&&(y%100!=0||y%400==0))days[1]=29;
    return day<=days[m-1];
}
static int group_valid(const sg_money_year *y,int g)
{
    int i,j,paid=0;unsigned int ranks=0;
    if(!(y->frozen&(1u<<g))){
        return !y->due_day[g]&&!nonzero(y->facts[g],32)&&!nonzero((const unsigned char *)y->rows[g],sizeof y->rows[g])?0:-1;
    }
    if(!nonzero(y->facts[g],32)||!valid_day(y->due_day[g]))return -1;
    if(g<12){if(y->due_day[g]!=monthly(y->season,g))return -1;}
    else if(y->due_day[g]<(unsigned int)(y->season*10000+701)||y->due_day[g]>(unsigned int)((y->season+1)*10000+630))return -1;
    for(i=0;i<20;++i){const sg_money_row *r=&y->rows[g][i];
        if(r->team_uid!=y->team_uids[i]||r->native_base<=0||r->native_base>1000000000||r->paid<0||r->paid>1)return -1;
        if(g<12){if(r->gbp!=(g<4?8867084:8867083))return -1;}
        else{
            if(r->gbp<=0||r->gbp%3760000)return -1;
            j=r->gbp/3760000;if(j<1||j>20||(ranks&(1u<<j)))return -1;ranks|=1u<<j;
        }
        paid+=r->paid;
    }
    return paid;
}
int sg_year_valid(const sg_money_year *y)
{
    int i,n,paid=0;
    if(!y||y->magic!=SG_YEAR_MAGIC||y->abi!=1||y->byte_size!=sizeof *y||y->season<1900||y->season>2200
        ||y->competition_uid<=0||(y->frozen&~8191u)||!nonzero(y->world_key,32)||!nonzero(y->policy,32)||!nonzero(y->schedule,32))return 0;
    for(i=0;i<20;++i)if(y->team_uids[i]<=0||(i&&y->team_uids[i]<=y->team_uids[i-1]))return 0;
    for(i=0;i<13;++i){n=group_valid(y,i);if(n<0)return 0;paid+=n;}
    return y->returned_credits==(unsigned int)paid;
}
int sg_year_init(sg_money_year *out,int season,int comp,const int teams[20],const unsigned char world[32],const unsigned char policy[32],const unsigned char schedule[32])
{
    sg_money_year y;
    if(!out||!teams||!world||!policy||!schedule)return 0;
    memset(&y,0,sizeof y);y.magic=SG_YEAR_MAGIC;y.abi=1;y.byte_size=sizeof y;y.season=season;y.competition_uid=comp;
    memcpy(y.team_uids,teams,sizeof y.team_uids);memcpy(y.world_key,world,32);memcpy(y.policy,policy,32);memcpy(y.schedule,schedule,32);
    if(!sg_year_valid(&y)||_InterlockedCompareExchange(&year_busy,1,0))return 0;
    *out=y;_InterlockedExchange(&year_busy,0);return 1;
}
int sg_year_freeze(sg_money_year *y,int g,unsigned int due,const unsigned char facts[32],const sg_money_row rows[20])
{
    sg_money_year candidate;int i,ok=0;
    if(!y||!facts||!rows||g<0||g>=13||_InterlockedCompareExchange(&year_busy,1,0))return 0;
    if(!sg_year_valid(y)||!nonzero(facts,32))goto done;
    for(i=0;i<20;++i)if(rows[i].paid)goto done;
    if(y->frozen&(1u<<g)){
        if(due!=y->due_day[g]||memcmp(facts,y->facts[g],32))goto done;
        for(i=0;i<20;++i)if(rows[i].team_uid!=y->rows[g][i].team_uid||rows[i].gbp!=y->rows[g][i].gbp||rows[i].native_base!=y->rows[g][i].native_base)goto done;
        ok=1;goto done;
    }
    candidate=*y;candidate.frozen|=1u<<g;candidate.due_day[g]=due;memcpy(candidate.facts[g],facts,32);memcpy(candidate.rows[g],rows,sizeof candidate.rows[g]);
    if(!sg_year_valid(&candidate))goto done;
    *y=candidate;ok=1;
done:_InterlockedExchange(&year_busy,0);return ok;
}
int sg_year_apply(sg_money_year *y,int g,unsigned int today,const sg_money_api *api,unsigned int epoch,unsigned int world,int *returned)
{
    sg_money_batch batch;int ok=0,n=0,i;
    if(returned)*returned=0;
    if(!y||!returned||g<0||g>=13||_InterlockedCompareExchange(&year_busy,1,0))return 0;
    if(!sg_year_valid(y)||!(y->frozen&(1u<<g))||!valid_day(today)||today<y->due_day[g]
        ||today>(unsigned int)((y->season+1)*10000+630))goto done;
    if(!sg_money_rebind(api,epoch,world,y->season,y->competition_uid,y->rows[g],&batch))goto done;
    if(g==12&&((const unsigned char *)batch.stage)[0x20]!=1)goto done;
    ok=sg_money_apply(&batch,&n);
    for(i=0;i<20;++i)y->rows[g][i].paid=batch.rows[i].paid;
    y->returned_credits+=(unsigned int)n;*returned=n;
    if(!sg_year_valid(y))ok=0;
done:_InterlockedExchange(&year_busy,0);return ok;
}
int sg_year_export(const sg_money_year *y,void *out,unsigned int bytes)
{
    int ok=0;
    if(!y||!out||bytes!=sizeof *y||_InterlockedCompareExchange(&year_busy,1,0))return 0;
    if(sg_year_valid(y)){memcpy(out,y,sizeof *y);ok=1;}
    _InterlockedExchange(&year_busy,0);return ok;
}
int sg_year_import(sg_money_year *out,const void *raw,unsigned int bytes,const unsigned char world[32],const unsigned char policy[32],const unsigned char schedule[32])
{
    sg_money_year y;int ok=0;
    if(!out||!raw||bytes!=sizeof y||!world||!policy||!schedule||_InterlockedCompareExchange(&year_busy,1,0))return 0;
    memcpy(&y,raw,sizeof y);
    if(sg_year_valid(&y)&&!memcmp(y.world_key,world,32)&&!memcmp(y.policy,policy,32)&&!memcmp(y.schedule,schedule,32)){*out=y;ok=1;}
    _InterlockedExchange(&year_busy,0);return ok;
}
