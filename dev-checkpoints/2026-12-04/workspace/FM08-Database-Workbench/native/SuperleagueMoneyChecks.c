#include "SuperleagueMoneyNative.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char byte;
static byte comp[256],stage[96],teams[20][80],clubs[20][300],finances[20][8];
static void *stages[1];static unsigned int epoch=4,world=5;static int checks,credits,fx,bad_fx,mutate,partial;
static sg_money_batch *active;
#define NEED(c) do {if(!(c)){fprintf(stderr,"Failure line %d\n",__LINE__);exit(1);}++checks;}while(0)
static void ptr(void *p,int at,const void *v){*(const void **)((byte *)p+at)=v;}
static void integer(void *p,int at,int v){*(int *)((byte *)p+at)=v;}
static void *__fastcall team_lookup(void *db,void *unused,int uid)
{(void)unused;return db==(void *)1&&uid>=1&&uid<=20?teams[uid-1]:0;}
static void *__fastcall club_lookup(void *team,void *unused)
{int i;(void)unused;for(i=0;i<20;++i)if(team==teams[i])return clubs[i];return 0;}
static void *__cdecl comp_lookup(void *ctx,int uid){return ctx==&world&&uid==1900000001?comp:0;}
static int __cdecl is_current(void *ctx,unsigned int ep,unsigned int wo,int season,int uid)
{return ctx==&world&&ep==epoch&&wo==world&&season==2007&&uid==1900000001;}
static __int64 __cdecl convert(int low,int high,int from,int to)
{NEED(low>0&&high==0&&from==0&&to==0);++fx;if(mutate&&fx==1)teams[19][0x40]=1;return bad_fx?1000000001LL:(__int64)low;}
static void __fastcall credit(void *c,void *unused,void *t,int amount,int income,void *s)
{
    int index=*(int *)((byte *)t+0x14)-1,returned=-1;(void)unused;
    NEED(c==comp&&s==stage&&income==8&&amount>0&&index>=0&&index<20);
    NEED(!active->rows[index].paid);NEED(!sg_money_apply(active,&returned)&&returned==0);
    integer(finances[index],4,*(int *)(finances[index]+4)+amount);++credits;
    if(partial&&credits==2)teams[2][0x40]=1;
}
static void setup(sg_money_api *api,sg_money_row rows[20])
{
    int i;memset(api,0,sizeof *api);memset(comp,0,sizeof comp);memset(stage,0,sizeof stage);
    memset(teams,0,sizeof teams);memset(clubs,0,sizeof clubs);memset(finances,0,sizeof finances);
    epoch=4;world=5;credits=fx=bad_fx=mutate=partial=0;
    api->database=(void *)1;api->context=&world;api->team=team_lookup;api->club=club_lookup;
    api->comp=comp_lookup;api->current=is_current;api->convert=convert;api->credit=credit;
    api->comp_vtable=(void *)2;api->league_vtable=(void *)3;api->full_finance_vtable=(void *)4;api->base_finance_vtable=(void *)5;
    ptr(comp,0,api->comp_vtable);integer(comp,0x14,1900000001);ptr(comp,0xD0,stages);
    comp[0xD4]=1;*(unsigned short *)(comp+0xD8)=2007;stages[0]=stage;
    ptr(stage,0,api->league_vtable);ptr(stage,0x30,comp);stage[0x38]=20;
    for(i=0;i<20;++i){integer(teams[i],0x14,i+1);ptr(clubs[i],0x11C,finances[i]);
        ptr(finances[i],0,i?api->full_finance_vtable:api->base_finance_vtable);integer(finances[i],4,1000);
        rows[i].team_uid=i+1;rows[i].gbp=8867084;rows[i].native_base=rows[i].paid=0;}
}
int main(void)
{
    sg_money_api api;sg_money_row rows[20];sg_money_batch b,guard;int returned,i,old_fx;
    setup(&api,rows);memset(&b,0x55,sizeof b);guard=b;teams[19][0x40]=1;
    NEED(!sg_money_quote(&api,epoch,world,2007,1900000001,rows,&b)&&fx==0&&credits==0&&!memcmp(&b,&guard,sizeof b));
    setup(&api,rows);rows[19].team_uid=1;NEED(!sg_money_quote(&api,epoch,world,2007,1900000001,rows,&b)&&!fx);
    setup(&api,rows);ptr(clubs[19],0x11C,finances[0]);NEED(!sg_money_quote(&api,epoch,world,2007,1900000001,rows,&b)&&!fx);
    setup(&api,rows);stage[0x38]=36;NEED(!sg_money_quote(&api,epoch,world,2007,1900000001,rows,&b)&&!fx);
    setup(&api,rows);ptr(stage,0x30,teams[0]);NEED(!sg_money_quote(&api,epoch,world,2007,1900000001,rows,&b)&&!fx);
    setup(&api,rows);bad_fx=1;NEED(!sg_money_quote(&api,epoch,world,2007,1900000001,rows,&b)&&!credits&&!memcmp(&b,&guard,sizeof b));
    setup(&api,rows);mutate=1;NEED(!sg_money_quote(&api,epoch,world,2007,1900000001,rows,&b)&&!credits&&!memcmp(&b,&guard,sizeof b));
    setup(&api,rows);integer(finances[19],4,INT_MAX-100);NEED(!sg_money_quote(&api,epoch,world,2007,1900000001,rows,&b)&&!credits);
    setup(&api,rows);integer(finances[0],4,-1);NEED(!sg_money_quote(&api,epoch,world,2007,1900000001,rows,&b));
    setup(&api,rows);NEED(sg_money_quote(&api,epoch,world,2007,1900000001,rows,&b)&&fx==20&&!credits);active=&b;old_fx=fx;
    ++world;NEED(!sg_money_apply(&b,&returned)&&!returned&&!credits);--world;
    integer(finances[19],4,INT_MAX-100);NEED(!sg_money_apply(&b,&returned)&&!returned&&!credits);integer(finances[19],4,1000);
    partial=1;NEED(!sg_money_apply(&b,&returned)&&returned==2&&credits==2);
    NEED(b.rows[0].paid==1&&b.rows[1].paid==1&&!b.rows[2].paid);
    teams[2][0x40]=0;partial=0;NEED(sg_money_apply(&b,&returned)&&returned==18&&credits==20&&fx==old_fx);
    NEED(sg_money_apply(&b,&returned)&&returned==0&&credits==20&&fx==old_fx);
    for(i=0;i<20;++i)NEED(b.rows[i].paid&&*(int *)(finances[i]+4)==8868084);
    printf("{\"status\":\"PASS_X86_NATIVE_ABI_MOCK_ONLY_NOT_FM_OR_PERSISTENCE\",\"checks\":%d,\"mock_credits\":%d,\"native_game_credits\":0,\"fx_on_retry\":0}\n",checks,credits);
    return 0;
}
