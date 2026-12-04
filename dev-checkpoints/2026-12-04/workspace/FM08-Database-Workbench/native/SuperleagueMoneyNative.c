#include "SuperleagueMoneyNative.h"
#include <intrin.h>
#include <limits.h>
#include <string.h>

typedef unsigned char byte;
typedef char require_x86[sizeof(void *)==4?1:-1];
static volatile long busy;
#define SG_MAGIC 0x53474D31u

static int current(const sg_money_batch *b)
{ return b->api.current(b->api.context,b->epoch,b->world,b->season,b->competition_uid); }

static int identity(sg_money_batch *b,int index,int first,int room)
{
    const byte *comp,*stage,*team,*club,*finance;
    const void *const *stages;
    int balance;
    if(!current(b))return 0;
    comp=b->api.comp(b->api.context,b->competition_uid);
    if(!comp||*(const void *const *)comp!=b->api.comp_vtable||*(const int *)(comp+0x14)!=b->competition_uid
        ||*(const unsigned short *)(comp+0xD8)!=b->season||comp[0xD4]!=1)return 0;
    stages=*(const void *const *const *)(comp+0xD0);
    if(!stages||!(stage=stages[0])||*(const void *const *)stage!=b->api.league_vtable
        ||stage[0x18]!=0||stage[0x38]!=20||*(const void *const *)(stage+0x30)!=comp)return 0;
    team=b->api.team(b->api.database,0,b->rows[index].team_uid);
    if(!team||*(const int *)(team+0x14)!=b->rows[index].team_uid||team[0x40]!=0)return 0;
    club=b->api.club((void *)team,0);if(!club)return 0;
    finance=*(const byte *const *)(club+0x11C);
    if(!finance||(*(const void *const *)finance!=b->api.full_finance_vtable
        &&*(const void *const *)finance!=b->api.base_finance_vtable))return 0;
    balance=*(const int *)(finance+4);
    /* Legacy base -1 snapshot is not established spendable cash; fail until native owner proves it. */
    if(room&&(balance==-1||(balance>0&&b->rows[index].native_base>INT_MAX-balance)))return 0;
    if(first){
        if(index&&(b->comp!=comp||b->stage!=stage))return 0;
        b->comp=(void *)comp;b->stage=(void *)stage;b->teams[index]=(void *)team;b->finances[index]=(void *)finance;
    }else if(b->comp!=comp||b->stage!=stage||b->teams[index]!=team||b->finances[index]!=finance)return 0;
    return current(b);
}

static int prepare(const sg_money_api *api,unsigned int epoch,unsigned int world,int season,int competition,
    const sg_money_row rows[20],sg_money_batch *output,int rebind)
{
    sg_money_batch b;int i,j,ok=0;
    if(!api||!rows||!output||!epoch||!world||season<1900||season>2200||competition<=0
        ||!api->database||!api->team||!api->club||!api->comp||!api->convert||!api->credit||!api->current
        ||!api->comp_vtable||!api->league_vtable||!api->full_finance_vtable||!api->base_finance_vtable
        ||_InterlockedCompareExchange(&busy,1,0))return 0;
    memset(&b,0,sizeof b);b.api=*api;b.epoch=epoch;b.world=world;b.season=season;b.competition_uid=competition;
    for(i=0;i<20;++i){
        if(rows[i].team_uid<=0||rows[i].gbp<=0||rows[i].gbp>1000000000)goto done;
        if(rebind?(rows[i].native_base<=0||rows[i].native_base>1000000000||rows[i].paid<0||rows[i].paid>1)
                 :(rows[i].native_base||rows[i].paid))goto done;
        for(j=0;j<i;++j)if(rows[i].team_uid==rows[j].team_uid)goto done;
        b.rows[i]=rows[i];
        if(!identity(&b,i,1,0))goto done;
        for(j=0;j<i;++j)if(b.finances[i]==b.finances[j]||b.teams[i]==b.teams[j])goto done;
    }
    if(!rebind)for(i=0;i<20;++i){
        __int64 cash=api->convert(rows[i].gbp,0,0,0);
        if(cash<=0||cash>1000000000)goto done;
        b.rows[i].native_base=(int)cash;
    }
    for(i=0;i<20;++i)if(!identity(&b,i,0,!b.rows[i].paid))goto done;
    b.magic=SG_MAGIC;*output=b;ok=1;
done:_InterlockedExchange(&busy,0);return ok;
}

int sg_money_quote(const sg_money_api *api,unsigned int epoch,unsigned int world,int season,int competition,
    const sg_money_row rows[20],sg_money_batch *output)
{return prepare(api,epoch,world,season,competition,rows,output,0);}

int sg_money_rebind(const sg_money_api *api,unsigned int epoch,unsigned int world,int season,int competition,
    const sg_money_row rows[20],sg_money_batch *output)
{return prepare(api,epoch,world,season,competition,rows,output,1);}

int sg_money_apply(sg_money_batch *b,int *returned)
{
    int i,ok=0;
    if(returned)*returned=0;
    if(!b||!returned||b->magic!=SG_MAGIC||_InterlockedCompareExchange(&busy,1,0))return 0;
    for(i=0;i<20;++i)if((b->rows[i].paid!=0&&b->rows[i].paid!=1)||b->rows[i].native_base<=0
        ||b->rows[i].native_base>1000000000||!identity(b,i,0,!b->rows[i].paid))goto done;
    for(i=0;i<20;++i)if(!b->rows[i].paid){
        if(!identity(b,i,0,1))goto done;
        b->api.credit(b->comp,0,b->teams[i],b->rows[i].native_base,8,b->stage);
        b->rows[i].paid=1;++*returned; /* Only AFTER trusted native payment returned. */
    }
    ok=1;
done:_InterlockedExchange(&busy,0);return ok;
}
