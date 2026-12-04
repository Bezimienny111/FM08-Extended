#include "Fm08UefaFinance2.h"
#include <string.h>
#include <limits.h>
#include <intrin.h>
#pragma intrinsic(_InterlockedCompareExchange)
#pragma intrinsic(_InterlockedExchange)

typedef char award2_size[(sizeof(fm08_uefa_award2)==32)?1:-1];
typedef char year2_size[(sizeof(fm08_uefa_finance2_year)==UEFA_FINANCE2_YEAR_BYTES)?1:-1];
typedef char state2_size[(sizeof(fm08_uefa_finance2_state)==UEFA_FINANCE2_BYTES)?1:-1];
static volatile long busy2;
static int enter2(void){return !_InterlockedCompareExchange(&busy2,1,0);}
static int leave2(int result){_InterlockedExchange(&busy2,0);return result;}
static int zero2(const void *p,unsigned int n)
{const unsigned char *b=p;unsigned int i;for(i=0;i<n;++i)if(b[i])return 0;return 1;}
static int cup_uid2(int cup)
{return cup==0?1301394:cup==1?1301396:cup==2?99000001:0;}
static int cup_index2(int uid)
{return uid==1301394?0:uid==1301396?1:uid==99000001?2:-1;}
static int group2(int kind,int cup,int initial_count,int *first,int *count)
{
    if(kind==UEFA_AWARD_QUALIFICATION&&cup==-1){*first=0;*count=initial_count;return 0;}
    if(kind<1||kind>3||cup<0||cup>2)return -1;
    *first=512+(kind-1)*108+cup*36;*count=36;return 1+(kind-1)*3+cup;
}
static int row_ready2(const fm08_uefa_award2 *r)
{
    int cup=cup_index2(r->competition_uid);
    if(cup<0||r->paid<0||r->paid>1)return 0;
    if(r->kind==UEFA_AWARD_QUALIFICATION){
        int max=cup==1?10:12;
        if(r->stage_index!=0&&(r->stage_index<6||r->stage_index>max))return 0;
        if(r->reason==UEFA_AWARD_KNOWN_NOT_DUE)
            return !r->amount_eur&&!r->amount_base&&!r->paid;
    }else if(r->stage_index)return 0;
    return r->reason==UEFA_AWARD_DUE&&r->amount_eur>0&&r->amount_eur<=1000000000
        &&r->amount_base>0&&r->amount_base<=1000000000;
}
static int year_valid2(const fm08_uefa_finance2_year *y,int *complete)
{
    unsigned int events=1;int i,j,g,first,count;
    if(y->season<1900||y->season>2200||y->initial_count<108||y->initial_count>512||y->frozen_groups>1023
        ||zero2(y->policy_sha256,32))return 0;
    *complete=y->frozen_groups==1023;
    for(i=0;i<(int)y->initial_count;++i){const fm08_uefa_award2 *r=&y->awards[i];
        if(r->team_uid<=0||r->kind!=UEFA_AWARD_QUALIFICATION
            ||(i&&r->team_uid<=y->awards[i-1].team_uid))return 0;
    }
    if(!zero2(&y->awards[y->initial_count],(512-y->initial_count)*(unsigned int)sizeof y->awards[0]))return 0;
    for(i=0;i<108;++i){int found=0,uid=y->awards[512+i].team_uid;
        for(j=0;j<(int)y->initial_count;++j)if(y->awards[j].team_uid==uid)++found;
        if(found!=1)return 0;
        for(j=0;j<i;++j)if(y->awards[512+j].team_uid==uid)return 0;
        for(j=0;j<3;++j){const fm08_uefa_award2 *r=&y->awards[512+j*108+i];
            if(r->team_uid!=uid||r->kind!=j+1||r->competition_uid!=cup_uid2(i/36)||r->stage_index)return 0;
        }
    }
    for(g=0;g<10;++g){int kind=g?1+(g-1)/3:4,cup=g?(g-1)%3:-1;
        if(group2(kind,cup,(int)y->initial_count,&first,&count)!=g)return 0;
        if(y->frozen_groups&(1u<<g)){
            if(zero2(y->facts_sha256[g],32))return 0;++events;
            for(i=first;i<first+count;++i){const fm08_uefa_award2 *r=&y->awards[i];
                if(!row_ready2(r))return 0;
                events+=(unsigned int)r->paid;
                if(r->reason==UEFA_AWARD_DUE&&!r->paid)*complete=0;
            }
        }else {
            if(!zero2(y->facts_sha256[g],32))return 0;
            for(i=first;i<first+count;++i){const fm08_uefa_award2 *r=&y->awards[i];
                if(r->reason||r->amount_eur||r->amount_base||r->paid
                    ||(!g&&(r->competition_uid||r->stage_index)))return 0;
            }
        }
    }
    return events==y->event_count;
}
int __cdecl fm08_uefa_finance2_valid(const fm08_uefa_finance2_state *s,unsigned int bytes)
{
    unsigned int i,events=0;int complete;
    if(!s||bytes!=sizeof *s||s->abi!=2||s->bytes!=sizeof *s||s->year_count>301)return 0;
    for(i=0;i<s->year_count;++i){const fm08_uefa_finance2_year *y=&s->years[i];
        if(!year_valid2(y,&complete)||(i&&y->season!=s->years[i-1].season+1)
            ||(i+1<s->year_count&&!complete))return 0;
        events+=y->event_count;
    }
    return events==s->event_count&&zero2(&s->years[s->year_count],
        (301-s->year_count)*(unsigned int)sizeof s->years[0]);
}
int __cdecl fm08_uefa_finance2_init(fm08_uefa_finance2_state *s,unsigned int bytes)
{
    int ok=0;if(!s||bytes!=sizeof *s||!enter2())return 0;
    if(zero2(s,sizeof *s)){s->abi=2;s->bytes=sizeof *s;ok=1;}
    else if(fm08_uefa_finance2_valid(s,bytes)&&!s->year_count)ok=1;
    return leave2(ok);
}
int __cdecl fm08_uefa_finance2_begin(fm08_uefa_finance2_state *s,unsigned int bytes,
    int season,const unsigned char hash[32],const int *initial,int initial_count,const int *phase,int *new_events)
{
    fm08_uefa_finance2_year *y;int i,j,complete,found;
    if(new_events)*new_events=0;
    if(!new_events||!hash||zero2(hash,32)||!initial||initial_count<108||initial_count>512||!phase||!enter2())return 0;
    if(!fm08_uefa_finance2_valid(s,bytes)||season<1900||season>2200)goto fail;
    if(s->year_count){
        y=&s->years[s->year_count-1];
        if(season==y->season){
            if(memcmp(y->policy_sha256,hash,32)||y->initial_count!=(unsigned int)initial_count)goto fail;
            for(i=0;i<initial_count;++i)if(y->awards[i].team_uid!=initial[i])goto fail;
            for(i=0;i<108;++i)if(y->awards[512+i].team_uid!=phase[i])goto fail;
            return leave2(1);
        }
        if(season!=y->season+1||!year_valid2(y,&complete)||!complete)goto fail;
    }
    if(s->year_count>=301)goto fail;
    for(i=0;i<initial_count;++i)if(initial[i]<=0||(i&&initial[i]<=initial[i-1]))goto fail;
    for(i=0;i<108;++i){found=0;
        for(j=0;j<initial_count;++j)if(initial[j]==phase[i])++found;
        if(found!=1)goto fail;
        for(j=0;j<i;++j)if(phase[j]==phase[i])goto fail;
    }
    y=&s->years[s->year_count];y->season=season;y->event_count=1;y->initial_count=(unsigned int)initial_count;memcpy(y->policy_sha256,hash,32);
    for(i=0;i<initial_count;++i){y->awards[i].team_uid=initial[i];y->awards[i].kind=4;}
    for(i=0;i<324;++i){fm08_uefa_award2 *r=&y->awards[512+i];
        r->team_uid=phase[i%108];r->competition_uid=cup_uid2((i%108)/36);r->kind=1+i/108;
    }
    ++s->year_count;++s->event_count;*new_events=1;return leave2(1);
fail:return leave2(0);
}
static fm08_uefa_finance2_year *current2(fm08_uefa_finance2_state *s,unsigned int bytes,int season)
{
    if(!fm08_uefa_finance2_valid(s,bytes)||!s->year_count)return 0;
    return s->years[s->year_count-1].season==season?&s->years[s->year_count-1]:0;
}
int __cdecl fm08_uefa_finance2_freeze(fm08_uefa_finance2_state *s,unsigned int bytes,
    int season,int kind,int cup,const unsigned char hash[32],const fm08_uefa_award2 *quotes,int count,int *new_events)
{
    fm08_uefa_finance2_year *y;int g,first,n,i;
    if(new_events)*new_events=0;
    if(!new_events||!hash||zero2(hash,32)||!quotes||!enter2())return 0;
    y=current2(s,bytes,season);g=group2(kind,cup,y?(int)y->initial_count:0,&first,&n);
    if(!y||g<0||count!=n)goto fail;
    for(i=0;i<n;++i){const fm08_uefa_award2 *r=&quotes[i];
        if(r->team_uid!=y->awards[first+i].team_uid||r->kind!=kind||r->paid||!row_ready2(r)
            ||(g&&(r->competition_uid!=cup_uid2(cup)||r->stage_index)))goto fail;
    }
    if(y->frozen_groups&(1u<<g)){
        if(memcmp(y->facts_sha256[g],hash,32))goto fail;
        for(i=0;i<n;++i){fm08_uefa_award2 r=y->awards[first+i];r.paid=0;
            if(memcmp(&r,&quotes[i],sizeof r))goto fail;
        }return leave2(1);
    }
    memcpy(&y->awards[first],quotes,(unsigned int)n*sizeof quotes[0]);
    memcpy(y->facts_sha256[g],hash,32);y->frozen_groups|=1u<<g;
    ++y->event_count;++s->event_count;*new_events=1;return leave2(1);
fail:return leave2(0);
}
int __cdecl fm08_uefa_finance2_apply(fm08_uefa_finance2_state *s,unsigned int bytes,
    int season,int kind,int cup,uefa_finance2_credit credit,void *context,int *new_events)
{
    fm08_uefa_finance2_year *y;int g,first,n,i;
    if(new_events)*new_events=0;
    if(!new_events||!credit||!enter2())return 0;
    y=current2(s,bytes,season);g=group2(kind,cup,y?(int)y->initial_count:0,&first,&n);
    if(!y||g<0||!(y->frozen_groups&(1u<<g)))return leave2(0);
    for(i=first;i<first+n;++i){fm08_uefa_award2 *r=&y->awards[i],copy;
        if(r->reason==UEFA_AWARD_KNOWN_NOT_DUE||r->paid)continue;
        copy=*r;
        if(!credit(context,&copy,kind==UEFA_AWARD_TV?8:3))return leave2(0);
        r->paid=1;++y->event_count;++s->event_count;++*new_events;
    }return leave2(1);
}
int __cdecl fm08_uefa_finance2_transition(const fm08_uefa_finance2_state *previous,
    const fm08_uefa_finance2_state *next,unsigned int bytes,unsigned int *new_events)
{
    unsigned int year;int g,first,count,i;
    if(new_events)*new_events=0;
    if(!new_events||!fm08_uefa_finance2_valid(previous,bytes)||!fm08_uefa_finance2_valid(next,bytes)
        ||next->year_count<previous->year_count||next->event_count<previous->event_count)return 0;
    for(year=0;year<previous->year_count;++year){
        const fm08_uefa_finance2_year *a=&previous->years[year],*b=&next->years[year];
        if(year+1<previous->year_count){if(memcmp(a,b,sizeof *a))return 0;continue;}
        if(a->season!=b->season||a->initial_count!=b->initial_count||memcmp(a->policy_sha256,b->policy_sha256,32)
            ||(a->frozen_groups&b->frozen_groups)!=a->frozen_groups)return 0;
        for(i=0;i<836;++i)if(a->awards[i].team_uid!=b->awards[i].team_uid||a->awards[i].kind!=b->awards[i].kind)return 0;
        for(g=0;g<10;++g)if(a->frozen_groups&(1u<<g)){
            if(memcmp(a->facts_sha256[g],b->facts_sha256[g],32))return 0;
            if(group2(g?1+(g-1)/3:4,g?(g-1)%3:-1,(int)a->initial_count,&first,&count)!=g)return 0;
            for(i=first;i<first+count;++i){fm08_uefa_award2 old=a->awards[i],now=b->awards[i];
                if(old.paid&&!now.paid)return 0;old.paid=now.paid=0;
                if(memcmp(&old,&now,sizeof old))return 0;
            }
        }
    }
    *new_events=next->event_count-previous->event_count;return 1;
}
