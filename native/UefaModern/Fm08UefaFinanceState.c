#include "Fm08UefaFinanceState.h"
#include <string.h>
#include <intrin.h>
#pragma intrinsic(_InterlockedCompareExchange)
#pragma intrinsic(_InterlockedExchange)

static volatile long state_busy;
static int zero(const void *p,size_t n){const unsigned char *b=(const unsigned char *)p;size_t i;for(i=0;i<n;i++)if(b[i])return 0;return 1;}
static int money(int n){return n>0&&n<=1000000000;}
static int pop4(unsigned int n){int r=0;while(n){r+=(int)(n&1);n>>=1;}return r;}
static int lock_state(int *events){if(events)*events=0;return events&&!_InterlockedCompareExchange(&state_busy,1,0);}
static int finish(int result){_InterlockedExchange(&state_busy,0);return result;}
static void ids_of(const fm08_uefa_finance_year *y,int *ids){int i;for(i=0;i<108;i++)ids[i]=y->book.teams[i].team_uid;}
static int member(const int *ids,int n,int uid){int i;for(i=0;i<n;i++)if(ids[i]==uid)return 1;return 0;}
static int field_valid(const fm08_uefa_finance_el_field *f,const int *ids)
{
    int i,j;
    if(!f)return 0;
    for(i=0;i<8;i++){if(!member(ids+36,36,f->quarter[i]))return 0;for(j=0;j<i;j++)if(f->quarter[i]==f->quarter[j])return 0;}
    for(i=0;i<4;i++){if(!member(f->quarter,8,f->semi[i]))return 0;for(j=0;j<i;j++)if(f->semi[i]==f->semi[j])return 0;}
    return f->final[0]!=f->final[1]&&member(f->semi,4,f->final[0])&&member(f->semi,4,f->final[1]);
}
static int plan_valid(const fm08_uefa_finance_quote *q,int n,const int *field)
{int i;for(i=0;i<n;i++)if(q[i].team_uid!=field[i]||!money(q[i].amount_base))return 0;return 1;}
static int paid_match(const fm08_uefa_finance_year *y,int cup,int kind,const fm08_uefa_finance_quote *q,int n)
{
    int i,j;
    for(i=cup*36;i<cup*36+36;i++){
        const fm08_uefa_finance_receipt *r=&y->book.teams[i];
        if(!(r->paid&(unsigned int)kind))continue;
        for(j=0;j<n&&q[j].team_uid!=r->team_uid;j++){}
        if(j==n||q[j].amount_base!=(kind==UEFA_FINANCE_ENTRY?r->entry_base:r->tv_base))return 0;
    }
    return 1;
}
static int year_valid(const fm08_uefa_finance_year *y)
{
    int ids[108],i;
    ids_of(y,ids);
    // Initial-only policy16 is reserved, NOT approved/active in this version.
    if(y->season<1900||y->season>2200||y->flags>15
        ||!fm08_uefa_finance_native_book_valid(&y->book,ids,108))return 0;
    if(y->flags&UEFA_FINANCE_FREEZE_CL_ENTRY){if(!plan_valid(y->cl_entry,36,ids)||!paid_match(y,0,UEFA_FINANCE_ENTRY,y->cl_entry,36))return 0;}
    else if(!zero(y->cl_entry,sizeof y->cl_entry))return 0;
    if(y->flags&UEFA_FINANCE_FREEZE_EL_ENTRY){if(!plan_valid(y->el_entry,36,ids+36)||!paid_match(y,1,UEFA_FINANCE_ENTRY,y->el_entry,36))return 0;}
    else if(!zero(y->el_entry,sizeof y->el_entry))return 0;
    if(y->flags&UEFA_FINANCE_FREEZE_CL_TV){
        if(!fm08_uefa_finance_modern_cl_valid(&y->modern_cl,ids,108,y->season)
            ||!plan_valid(y->cl_tv,36,ids)||!paid_match(y,0,UEFA_FINANCE_TV,y->cl_tv,36))return 0;
    }else if(!zero(&y->modern_cl,sizeof y->modern_cl)||!zero(y->cl_tv,sizeof y->cl_tv))return 0;
    if(y->flags&UEFA_FINANCE_FREEZE_EL_TV){
        if(!field_valid(&y->el_field,ids)||!plan_valid(y->el_tv,8,y->el_field.quarter)
            ||!paid_match(y,1,UEFA_FINANCE_TV,y->el_tv,8))return 0;
    }else if(!zero(&y->el_field,sizeof y->el_field)||!zero(y->el_tv,sizeof y->el_tv))return 0;
    for(i=0;i<72;i++){
        unsigned int flags=i<36?UEFA_FINANCE_FREEZE_CL_ENTRY:UEFA_FINANCE_FREEZE_EL_ENTRY;
        if((y->book.teams[i].paid&UEFA_FINANCE_ENTRY)&&!(y->flags&flags))return 0;
        flags=i<36?UEFA_FINANCE_FREEZE_CL_TV:UEFA_FINANCE_FREEZE_EL_TV;
        if((y->book.teams[i].paid&UEFA_FINANCE_TV)&&!(y->flags&flags))return 0;
    }
    return 1;
}
int __cdecl fm08_uefa_finance_state_valid(const fm08_uefa_finance_state *s)
{
    unsigned int i,events=0;
    if(!s||s->abi!=UEFA_FINANCE_STATE_ABI||s->bytes!=sizeof *s||s->year_count>UEFA_FINANCE_STATE_YEARS)return 0;
    for(i=0;i<s->year_count;i++){
        int ids[108],credits;
        const fm08_uefa_finance_year *y=&s->years[i];
        if(!year_valid(y)||(i&&y->season!=s->years[i-1].season+1))return 0;
        ids_of(y,ids);credits=fm08_uefa_finance_events(&y->book,ids,108);
        if(credits<0||credits>116||(i+1<s->year_count&&credits!=116))return 0;
        events+=1u+(unsigned int)pop4(y->flags)+(unsigned int)credits;
    }
    return events==s->event_count&&events<=UEFA_FINANCE_STATE_YEARS*121u
        &&zero(&s->years[s->year_count],(UEFA_FINANCE_STATE_YEARS-s->year_count)*sizeof s->years[0]);
}
int __cdecl fm08_uefa_finance_state_init(fm08_uefa_finance_state *s)
{
    int ignored;
    if(!s||!lock_state(&ignored))return 0;
    if(fm08_uefa_finance_state_valid(s))return finish(s->year_count==0);
    if(!zero(s,sizeof *s))return finish(0);
    s->abi=UEFA_FINANCE_STATE_ABI;s->bytes=sizeof *s;return finish(1);
}
static fm08_uefa_finance_year *current(fm08_uefa_finance_state *s,const int *ids,int n,int season)
{
    fm08_uefa_finance_year *y;int i;
    if(!ids||n!=108||!fm08_uefa_finance_state_valid(s)||!s->year_count)return 0;
    y=&s->years[s->year_count-1];if(y->season!=season)return 0;
    for(i=0;i<108;i++)if(ids[i]!=y->book.teams[i].team_uid)return 0;
    return y;
}
int __cdecl fm08_uefa_finance_state_begin_year(fm08_uefa_finance_state *s,
    const int *ids,int n,int season,unsigned int initial_flag,int *events)
{
    fm08_uefa_finance_year candidate;
    if(!lock_state(events))return 0;
    if(!s||initial_flag||season<1900||season>2200||!fm08_uefa_finance_state_valid(s))return finish(0);
    if(s->year_count&&season==s->years[s->year_count-1].season)return finish(current(s,ids,n,season)!=0);
    if(s->year_count>=UEFA_FINANCE_STATE_YEARS)return finish(0);
    if(s->year_count){
        int old_ids[108];const fm08_uefa_finance_year *old=&s->years[s->year_count-1];ids_of(old,old_ids);
        if(season!=old->season+1||fm08_uefa_finance_events(&old->book,old_ids,108)!=116)return finish(0);
    }
    memset(&candidate,0,sizeof candidate);candidate.season=season;
    if(!fm08_uefa_finance_init(&candidate.book,ids,n))return finish(0);
    s->years[s->year_count++]=candidate;s->event_count++;*events=1;return finish(1);
}
int __cdecl fm08_uefa_finance_state_freeze_entry(fm08_uefa_finance_state *s,
    const int *ids,int n,int season,int cup,const fm08_uefa_finance_quote *q,int qn,int *events)
{
    fm08_uefa_finance_year *y;fm08_uefa_finance_quote *out;unsigned int flag;
    if(!lock_state(events))return 0;
    y=current(s,ids,n,season);
    if(!y||!q||qn!=36||cup<0||cup>1||!plan_valid(q,36,ids+cup*36))return finish(0);
    flag=cup?UEFA_FINANCE_FREEZE_EL_ENTRY:UEFA_FINANCE_FREEZE_CL_ENTRY;out=cup?y->el_entry:y->cl_entry;
    if(y->flags&flag)return finish(!memcmp(out,q,sizeof y->cl_entry));
    memcpy(out,q,sizeof y->cl_entry);y->flags|=flag;s->event_count++;*events=1;return finish(1);
}
int __cdecl fm08_uefa_finance_state_freeze_modern_cl_tv(fm08_uefa_finance_state *s,
    const int *ids,int n,int season,const fm08_uefa_finance_modern_cl_inputs *f,
    const fm08_uefa_finance_quote *q,int qn,int *events)
{
    fm08_uefa_finance_year *y;
    if(!lock_state(events))return 0;y=current(s,ids,n,season);
    if(!y||!q||qn!=36||!plan_valid(q,36,ids)||!fm08_uefa_finance_modern_cl_valid(f,ids,n,season))return finish(0);
    if(y->flags&UEFA_FINANCE_FREEZE_CL_TV)return finish(!memcmp(&y->modern_cl,f,sizeof *f)&&!memcmp(y->cl_tv,q,sizeof y->cl_tv));
    memcpy(&y->modern_cl,f,sizeof *f);memcpy(y->cl_tv,q,sizeof y->cl_tv);
    y->flags|=UEFA_FINANCE_FREEZE_CL_TV;s->event_count++;*events=1;return finish(1);
}
int __cdecl fm08_uefa_finance_state_freeze_el_tv(fm08_uefa_finance_state *s,
    const int *ids,int n,int season,const fm08_uefa_finance_el_field *f,
    const fm08_uefa_finance_quote *q,int qn,int *events)
{
    fm08_uefa_finance_year *y;
    if(!lock_state(events))return 0;y=current(s,ids,n,season);
    if(!y||!q||qn!=8||!field_valid(f,ids)||!plan_valid(q,8,f->quarter))return finish(0);
    if(y->flags&UEFA_FINANCE_FREEZE_EL_TV)return finish(!memcmp(&y->el_field,f,sizeof *f)&&!memcmp(y->el_tv,q,sizeof y->el_tv));
    memcpy(&y->el_field,f,sizeof *f);memcpy(y->el_tv,q,sizeof y->el_tv);
    y->flags|=UEFA_FINANCE_FREEZE_EL_TV;s->event_count++;*events=1;return finish(1);
}
static const fm08_uefa_finance_quote *batch(fm08_uefa_finance_year *y,int cup,int kind,int *n)
{
    unsigned int flag;
    if(cup<0||cup>1||(kind!=UEFA_FINANCE_ENTRY&&kind!=UEFA_FINANCE_TV))return 0;
    flag=kind==UEFA_FINANCE_ENTRY?(cup?UEFA_FINANCE_FREEZE_EL_ENTRY:UEFA_FINANCE_FREEZE_CL_ENTRY):
        (cup?UEFA_FINANCE_FREEZE_EL_TV:UEFA_FINANCE_FREEZE_CL_TV);
    if(!(y->flags&flag))return 0;
    *n=(cup&&kind==UEFA_FINANCE_TV)?8:36;
    return kind==UEFA_FINANCE_ENTRY?(cup?y->el_entry:y->cl_entry):(cup?y->el_tv:y->cl_tv);
}
int __cdecl fm08_uefa_finance_state_apply(fm08_uefa_finance_state *s,
    const int *ids,int n,int season,int cup,int kind,uefa_finance_credit credit,void *ctx,int *events)
{
    fm08_uefa_finance_year *y;const fm08_uefa_finance_quote *q;int qn=0,credits=0,result;
    if(!lock_state(events))return 0;y=current(s,ids,n,season);
    if(!y||!credit||!(q=batch(y,cup,kind,&qn)))return finish(0);
    result=fm08_uefa_finance_apply_field(&y->book,ids,n,cup,kind,q,qn,credit,ctx,&credits);
    s->event_count+=(unsigned int)credits;*events=credits;return finish(result);
}
int __cdecl fm08_uefa_finance_state_apply_native(fm08_uefa_finance_state *s,
    const int *ids,int n,int season,int cup,int kind,const fm08_uefa_finance_api *api,
    void *comp,void *stage,void *final_stage,int *events)
{
    fm08_uefa_finance_year *y;const fm08_uefa_finance_quote *q;int qn=0,credits=0,result;
    if(!lock_state(events))return 0;y=current(s,ids,n,season);
    if(!y||!(q=batch(y,cup,kind,&qn)))return finish(0);
    result=fm08_uefa_finance_apply_frozen_native(&y->book,api,comp,stage,final_stage,season,ids,n,cup,kind,
        cup&&kind==UEFA_FINANCE_TV?&y->el_field:0,q,qn,&credits);
    s->event_count+=(unsigned int)credits;*events=credits;return finish(result);
}
