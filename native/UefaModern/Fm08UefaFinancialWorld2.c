#include "Fm08UefaFinancialWorld2.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <intrin.h>
#pragma intrinsic(_InterlockedCompareExchange)
#pragma intrinsic(_InterlockedExchange)

struct fm08_uefa_financial_world2 {
    fm08_uefa_financial_world2_ops ops;fm08_uefa_finance_api api;unsigned char policy[32];
    fm08_uefa_finance2_state *finance;fm08_uefa_world4_snapshot *ack;
    fm08_uefa_runtime_full_snapshot *draft_raw;
    fm08_uefa_award2 draft[512];unsigned char draft_facts[32];
    unsigned int epoch,pending_raw_watermark;int enabled,pending,next_season,draft_count,draft_kind,draft_cup;
};
static volatile long busy4;static fm08_uefa_financial_world2 *active4;
static int work_failure4;
int __cdecl fm08_uefa_financial_world2_work_failure(void){return work_failure4;}
static int enter4(void){return !_InterlockedCompareExchange(&busy4,1,0);}
static int leave4(int value){_InterlockedExchange(&busy4,0);return value;}
static int hash4(const unsigned char *p){int i;if(!p)return 0;for(i=0;i<32;++i)if(p[i])return 1;return 0;}
static int ready4(fm08_uefa_financial_world2 *w,unsigned int epoch)
{return w&&w==active4&&w->enabled&&!w->pending&&epoch&&w->epoch==epoch;}
static int raw4(fm08_uefa_financial_world2 *w,unsigned int epoch,fm08_uefa_runtime_full_snapshot *p)
{return w->ops.runtime.export_raw(w->ops.runtime.context,p,sizeof *p)&&fm08_uefa_full_envelope_validate(p,epoch);}
static int stable4(fm08_uefa_financial_world2 *w,unsigned int epoch,const fm08_uefa_runtime_full_snapshot *p)
{
    fm08_uefa_runtime_full_snapshot *again=malloc(sizeof *again);int ok=0;
    if(again){ok=raw4(w,epoch,again)&&!memcmp(p,again,sizeof *p);free(again);}return ok;
}
static int wrap4(const fm08_uefa_finance2_state *finance,const fm08_uefa_runtime_full_snapshot *raw,
    unsigned int epoch,fm08_uefa_world4_snapshot *out)
{
    fm08_uefa_runtime_full_snapshot *copy;unsigned int events=finance->event_count;int ok=0;
    if(raw->retired_events>UINT_MAX-events||raw->event_sequence>UINT_MAX-events)return 0;
    copy=malloc(sizeof *copy);if(!copy)return 0;memcpy(copy,raw,sizeof *copy);
    copy->retired_events+=events;copy->event_sequence+=events;
    ok=fm08_uefa_world4_wrap(copy,finance,epoch,out,sizeof *out);free(copy);return ok;
}
static int contents4(const fm08_uefa_finance2_state *finance,const fm08_uefa_runtime_full_snapshot *raw,unsigned int epoch)
{
    fm08_uefa_runtime_full_snapshot *copy;unsigned int events=finance->event_count;int ok;
    if(raw->retired_events>UINT_MAX-events||raw->event_sequence>UINT_MAX-events)return 0;
    copy=malloc(sizeof *copy);if(!copy)return 0;memcpy(copy,raw,sizeof *copy);
    copy->retired_events+=events;copy->event_sequence+=events;
    ok=fm08_uefa_world4_contents_validate(copy,finance,epoch);free(copy);return ok;
}
static void changed4(fm08_uefa_financial_world2 *w){memset(w->ack,0,32);w->next_season=0;}
static int export4(fm08_uefa_financial_world2 *w,unsigned int epoch,fm08_uefa_world4_snapshot *out)
{
    fm08_uefa_runtime_full_snapshot *raw;fm08_uefa_world4_snapshot *candidate;int ok=0;
    if(w->draft_count)return 0;raw=malloc(sizeof *raw);candidate=malloc(sizeof *candidate);
    if(raw&&candidate&&raw4(w,epoch,raw)&&wrap4(w->finance,raw,epoch,candidate)&&stable4(w,epoch,raw)){
        memcpy(out,candidate,sizeof *out);ok=1;
    }free(candidate);free(raw);return ok;
}
fm08_uefa_financial_world2 *__cdecl fm08_uefa_financial_world2_create(
    const fm08_uefa_financial_world2_ops *ops,const fm08_uefa_finance_api *api,const unsigned char policy[32])
{
    fm08_uefa_financial_world2 *w;const fm08_uefa_financial_world_ops *r;
    if(!ops||!hash4(policy)||!api||api->abi!=1||!ops->facts_retained)return 0;r=&ops->runtime;
    if(r->abi!=1||!r->export_raw||!r->prepare_restore_raw||!r->prepare_restore_initial||!r->finish_load
        ||!r->resolve_comp||!r->fresh||!r->load_ready||!enter4())return 0;
    w=calloc(1,sizeof *w);
    if(w){w->finance=calloc(1,sizeof *w->finance);w->ack=calloc(1,sizeof *w->ack);w->draft_raw=malloc(sizeof *w->draft_raw);
        if(!w->finance||!w->ack||!w->draft_raw||!fm08_uefa_finance2_init(w->finance,sizeof *w->finance)){
            free(w->draft_raw);free(w->ack);free(w->finance);free(w);w=0;
        }else{w->ops=*ops;w->api=*api;memcpy(w->policy,policy,32);}}
    leave4(0);return w;
}
int __cdecl fm08_uefa_financial_world2_destroy(fm08_uefa_financial_world2 *w)
{
    if(!w||!enter4())return 0;if(active4==w)active4=0;fm08_uefa_finance_owner_release(w);
    free(w->draft_raw);free(w->ack);free(w->finance);free(w);return leave4(1);
}
int __cdecl fm08_uefa_financial_world2_enable(fm08_uefa_financial_world2 *w,unsigned int epoch)
{
    fm08_uefa_runtime_full_snapshot *raw;fm08_uefa_world4_snapshot *world;int ok=0;
    if(!w||!epoch||!enter4())return 0;if(w->enabled)return leave4(ready4(w,epoch));
    if(active4||!w->ops.runtime.fresh(w->ops.runtime.context,epoch)||!fm08_uefa_finance_owner_claim(w))return leave4(0);
    raw=malloc(sizeof *raw);world=malloc(sizeof *world);
    if(raw&&world&&raw4(w,epoch,raw)&&raw->annual_flags==4&&!raw->retired_events&&!raw->phase.status.event_sequence
        &&(!raw->annual.abi||(!raw->annual.drawn&&!raw->annual.completed&&!fm08_uefa_qualifying_revision(&raw->annual)))
        &&wrap4(w->finance,raw,epoch,world)&&stable4(w,epoch,raw)&&w->ops.runtime.fresh(w->ops.runtime.context,epoch)){
        w->epoch=epoch;w->enabled=1;active4=w;ok=1;
    }if(!ok)fm08_uefa_finance_owner_release(w);free(world);free(raw);return leave4(ok);
}
static int initial4(const fm08_uefa_runtime_full_snapshot *p,int *ids)
{
    fm08_uefa_qualifying_node node;int n=0,a,b,k;
    if((p->annual_flags!=3&&p->annual_flags!=7)||p->annual.season!=p->phase_season||p->annual.completed!=0x7FFFFu)return 0;
    for(a=0;a<22;++a){if(!fm08_uefa_qualifying_node_info(&p->annual,a,&node))return 0;
        for(b=0;b<node.direct;++b){int uid=p->annual.direct[a][b];if(uid<=0||n==512)return 0;
            for(k=0;k<n;++k)if(ids[k]==uid)return 0;ids[n++]=uid;}}
    for(a=1;a<n;++a){int uid=ids[a];b=a;while(b&&ids[b-1]>uid){ids[b]=ids[b-1];--b;}ids[b]=uid;}
    return n;
}
int __cdecl fm08_uefa_financial_world2_begin(fm08_uefa_financial_world2 *w,unsigned int epoch,fm08_uefa_financial_delta *delta)
{
    fm08_uefa_runtime_full_snapshot *raw;fm08_uefa_finance2_state *candidate;fm08_uefa_world4_snapshot *test;
    unsigned int years;int n,e=0,ids[512],ok=0;
    if(delta)memset(delta,0,sizeof *delta);if(!delta||!enter4())return 0;
    if(!ready4(w,epoch)||w->draft_count)return leave4(0);
    candidate=NULL;test=NULL;raw=malloc(sizeof *raw);
    if(!raw||!raw4(w,epoch,raw)||(n=initial4(raw,ids))<108)goto done;
    years=w->finance->year_count;
    if(years){int last=w->finance->years[years-1].season;
        if(raw->phase_season==last){
            // Finance2.begin validates the unchanged cohort and returns BEFORE
            // any mutation for an existing year. Do not clone 16 MB to do so.
            ok=contents4(w->finance,raw,epoch)&&stable4(w,epoch,raw)
                &&fm08_uefa_finance2_begin(w->finance,sizeof *w->finance,raw->phase_season,w->policy,ids,n,
                    &raw->phase.slot_uids[0][0],&e)&&!e;
            goto done;
        }
        if(raw->phase_season!=last&&(raw->phase_season!=last+1||w->next_season!=raw->phase_season))goto done;
    }else if(raw->annual_flags!=7)goto done;
    candidate=malloc(sizeof *candidate);test=malloc(sizeof *test);if(!candidate||!test)goto done;
    memcpy(candidate,w->finance,sizeof *candidate);
    if(!fm08_uefa_finance2_begin(candidate,sizeof *candidate,raw->phase_season,w->policy,ids,n,
        &raw->phase.slot_uids[0][0],&e)||!wrap4(candidate,raw,epoch,test)||!stable4(w,epoch,raw))goto done;
    memcpy(w->finance,candidate,sizeof *candidate);delta->events=e;if(e)changed4(w);ok=1;
done:free(test);free(candidate);free(raw);return leave4(ok);
}
int __cdecl fm08_uefa_financial_world2_needs_settlement(fm08_uefa_financial_world2 *w,unsigned int epoch)
{
    fm08_uefa_runtime_full_snapshot *raw=NULL;
    const fm08_uefa_finance2_year *year;int result=-1,c,g,i,first,count,finals=1;
    if(!enter4()){work_failure4=-401;return -1;}
    work_failure4=-402;if(!ready4(w,epoch)||w->draft_count)goto done;
    work_failure4=-403;if(!fm08_uefa_finance2_valid(w->finance,sizeof *w->finance))goto done;
    raw=malloc(sizeof *raw);
    work_failure4=-404;if(!raw)goto done;
    work_failure4=-405;if(!raw4(w,epoch,raw))goto done;
    // Bootstrap and yearly begin still use their complete original protocol.
    // Never turn a missing/new financial year into a no-work conclusion.
    if(!w->finance->year_count){result=1;goto done;}
    year=&w->finance->years[w->finance->year_count-1];
    if(year->season!=raw->phase_season){result=1;goto done;}
    // This query needs no transport copy: retain every World4 content and
    // exact stable-source guard without three transient 8 MB allocations.
    work_failure4=-406;if(!contents4(w->finance,raw,epoch))goto done;
    work_failure4=-407;if(!stable4(w,epoch,raw))goto done;
    work_failure4=-408;if(memcmp(year->policy_sha256,w->policy,32))goto done;
    if((year->frozen_groups&127u)!=127u){result=1;goto done;}
    for(c=0;c<3;++c){
        if((raw->phase.status.completed_stages[c]&1u)&&!(year->frozen_groups&(1u<<(7+c)))){
            result=1;goto done;
        }
        if(raw->phase.status.completed_stages[c]!=63u||raw->phase.knockout[c].completed!=23)finals=0;
    }
    for(g=0;g<10;++g)if(year->frozen_groups&(1u<<g)){
        // Match the managed policy: TV only after all three finals; rank cash
        // only for a completed league phase. Frozen partial payments resume.
        if(g>=4&&g<=6&&!finals)continue;
        if(g>=7&&!(raw->phase.status.completed_stages[g-7]&1u))continue;
        first=g?512+(g-1)*36:0;count=g?36:(int)year->initial_count;
        for(i=0;i<count;++i)if(year->awards[first+i].reason==1&&!year->awards[first+i].paid){result=1;goto done;}
    }
    // Export checked a stable full sporting/financial image. No receipt,
    // event, retained-source acknowledgement or conversion has been changed.
    result=0;
done:if(result>=0)work_failure4=0;free(raw);return leave4(result);
}
static int group4(fm08_uefa_financial_world2 *w,const fm08_uefa_runtime_full_snapshot *raw,int kind,int cup,
    int *first,int *count)
{
    fm08_uefa_finance2_year *year;int group;
    if(!w->finance->year_count)return -1;year=&w->finance->years[w->finance->year_count-1];
    if(year->season!=raw->phase_season||(raw->annual_flags&5u)==4u)return -1;
    if(kind==4&&cup==-1){
        if(raw->annual.season!=raw->phase_season||raw->annual.completed!=0x7FFFFu)return -1;
        *first=0;*count=(int)year->initial_count;return 0;
    }
    if(kind<1||kind>3||cup<0||cup>2)return -1;
    if(kind==3&&!(raw->phase.status.completed_stages[cup]&1u))return -1;
    group=1+(kind-1)*3+cup;*first=512+(group-1)*36;*count=36;return group;
}
static int match_eur4(const fm08_uefa_award2 *a,const fm08_uefa_award2 *b)
{return a->team_uid==b->team_uid&&a->competition_uid==b->competition_uid&&a->stage_index==b->stage_index
    &&a->kind==b->kind&&a->reason==b->reason&&a->amount_eur==b->amount_eur&&!b->amount_base&&!b->paid;}
int __cdecl fm08_uefa_financial_world2_propose(fm08_uefa_financial_world2 *w,unsigned int epoch,int kind,int cup,
    const unsigned char facts[32],const fm08_uefa_award2 *eur,int count,fm08_uefa_award2 *output,int capacity)
{
    fm08_uefa_runtime_full_snapshot *raw;fm08_uefa_award2 *quotes;fm08_uefa_finance2_year *year;
    int group,first,n,i,ok=0,created=0;
    if(!hash4(facts)||!eur||!output||count<1||count>512||capacity<count||!enter4())return 0;
    if(!ready4(w,epoch))return leave4(0);raw=malloc(sizeof *raw);quotes=malloc(512*sizeof *quotes);
    if(!raw||!quotes||!raw4(w,epoch,raw)||(group=group4(w,raw,kind,cup,&first,&n))<0||count!=n)goto done;
    year=&w->finance->years[w->finance->year_count-1];
    for(i=0;i<n;++i)if(year->awards[first+i].team_uid!=eur[i].team_uid
        ||eur[i].kind!=kind||eur[i].amount_base||eur[i].paid)goto done;
    if(year->frozen_groups&(1u<<group)){
        if(w->draft_count||memcmp(year->facts_sha256[group],facts,32))goto done;
        for(i=0;i<n;++i){if(!match_eur4(&year->awards[first+i],&eur[i]))goto done;
            quotes[i]=year->awards[first+i];quotes[i].paid=0;}
    }else if(w->draft_count){
        if(w->draft_kind!=kind||w->draft_cup!=cup||w->draft_count!=count||memcmp(w->draft_facts,facts,32)
            ||memcmp(w->draft_raw,raw,sizeof *raw))goto done;
        for(i=0;i<n;++i)if(!match_eur4(&w->draft[i],&eur[i]))goto done;
        memcpy(quotes,w->draft,(size_t)n*sizeof *quotes);
    }else{
        if(!fm08_uefa_awards2_quote_native(&w->api,w->ops.runtime.resolve_comp,w->ops.runtime.context,
            raw->phase_season,kind,cup,eur,count,quotes,512)||!stable4(w,epoch,raw))goto done;
        memcpy(w->draft,quotes,(size_t)n*sizeof *quotes);memcpy(w->draft_facts,facts,32);memcpy(w->draft_raw,raw,sizeof *raw);
        w->draft_kind=kind;w->draft_cup=cup;w->draft_count=count;created=1;
    }
    if(!stable4(w,epoch,raw)){if(created)w->draft_count=0;goto done;}memcpy(output,quotes,(size_t)n*sizeof *quotes);ok=1;
done:free(quotes);free(raw);return leave4(ok);
}
int __cdecl fm08_uefa_financial_world2_commit(fm08_uefa_financial_world2 *w,unsigned int epoch,int kind,int cup,
    const unsigned char facts[32],const fm08_uefa_award2 *quotes,int count,fm08_uefa_financial_delta *delta)
{
    fm08_uefa_finance2_state *candidate;fm08_uefa_world4_snapshot *test;int e=0,ok=0;
    if(delta)memset(delta,0,sizeof *delta);
    if(!delta||!hash4(facts)||!quotes||count<1||count>512||!enter4())return 0;
    if(!ready4(w,epoch))return leave4(0);
    if(!w->draft_count){
        fm08_uefa_runtime_full_snapshot *raw=malloc(sizeof *raw);int first,n,g,i;
        if(raw&&raw4(w,epoch,raw)&&(g=group4(w,raw,kind,cup,&first,&n))>=0&&n==count){
            fm08_uefa_finance2_year *year=&w->finance->years[w->finance->year_count-1];
            if((year->frozen_groups&(1u<<g))&&!memcmp(year->facts_sha256[g],facts,32)){
                for(i=0;i<n;++i){fm08_uefa_award2 row=year->awards[first+i];row.paid=0;
                    if(memcmp(&row,&quotes[i],sizeof row))break;}
                if(i==n&&w->ops.facts_retained(w->ops.runtime.context,epoch,raw->phase_season,kind,cup,w->policy,facts,quotes,count)
                    &&stable4(w,epoch,raw))ok=1;
            }
        }free(raw);return leave4(ok);
    }
    if(w->draft_count!=count||w->draft_kind!=kind||w->draft_cup!=cup
        ||memcmp(w->draft_facts,facts,32)||memcmp(w->draft,quotes,(size_t)count*sizeof *quotes)
        ||!stable4(w,epoch,w->draft_raw))return leave4(0);
    candidate=malloc(sizeof *candidate);test=malloc(sizeof *test);if(!candidate||!test)goto done;
    memcpy(candidate,w->finance,sizeof *candidate);
    if(!fm08_uefa_finance2_freeze(candidate,sizeof *candidate,w->draft_raw->phase_season,kind,cup,facts,quotes,count,&e)
        ||!wrap4(candidate,w->draft_raw,epoch,test)
        ||!w->ops.facts_retained(w->ops.runtime.context,epoch,w->draft_raw->phase_season,kind,cup,w->policy,facts,quotes,count)
        ||!stable4(w,epoch,w->draft_raw))goto done;
    memcpy(w->finance,candidate,sizeof *candidate);w->draft_count=0;delta->events=e;if(e)changed4(w);ok=1;
done:free(test);free(candidate);return leave4(ok);
}
int __cdecl fm08_uefa_financial_world2_cancel(fm08_uefa_financial_world2 *w,unsigned int epoch,const unsigned char facts[32])
{
    int ok=0;if(!hash4(facts)||!enter4())return 0;
    if(ready4(w,epoch)&&w->draft_count&&!memcmp(w->draft_facts,facts,32)){w->draft_count=0;ok=1;}
    return leave4(ok);
}
int __cdecl fm08_uefa_financial_world2_pay(fm08_uefa_financial_world2 *w,unsigned int epoch,int kind,int cup,fm08_uefa_financial_delta *delta)
{
    fm08_uefa_runtime_full_snapshot *raw;fm08_uefa_awards2_native_batch *batch=0;fm08_uefa_award2 *quotes;
    fm08_uefa_finance2_year *year;int group,first,n,e=0,ok=0;
    if(delta)memset(delta,0,sizeof *delta);if(!delta||!enter4())return 0;
    if(!ready4(w,epoch)||w->draft_count)return leave4(0);raw=malloc(sizeof *raw);quotes=malloc(512*sizeof *quotes);
    if(!raw||!quotes||!raw4(w,epoch,raw)||(group=group4(w,raw,kind,cup,&first,&n))<0)goto done;
    year=&w->finance->years[w->finance->year_count-1];if(!(year->frozen_groups&(1u<<group)))goto done;
    if(kind==2&&(raw->phase.status.completed_stages[cup]!=63u||raw->phase.knockout[cup].completed!=23))goto done;
    memcpy(quotes,&year->awards[first],(size_t)n*sizeof *quotes);
    if(!fm08_uefa_awards2_prepare_native(&w->api,w->ops.runtime.resolve_comp,w->ops.runtime.context,raw->phase_season,
        kind,cup,quotes,n,&batch)||!stable4(w,epoch,raw))goto done;
    ok=fm08_uefa_finance2_apply(w->finance,sizeof *w->finance,raw->phase_season,kind,cup,fm08_uefa_awards2_credit_native,batch,&e);
    delta->events=delta->credits=e;if(e)changed4(w);
done:if(batch)fm08_uefa_awards2_release_native(batch);free(quotes);free(raw);return leave4(ok);
}
int __cdecl fm08_uefa_financial_world2_export(fm08_uefa_financial_world2 *w,unsigned int epoch,fm08_uefa_world4_snapshot *out,unsigned int bytes)
{int ok;if(!out||bytes!=sizeof *out||!enter4())return 0;ok=ready4(w,epoch)&&export4(w,epoch,out);return leave4(ok);}
int __cdecl fm08_uefa_financial_world2_restore(fm08_uefa_financial_world2 *w,const fm08_uefa_world4_snapshot *frame,unsigned int bytes,unsigned int epoch)
{
    fm08_uefa_world4_snapshot *copy;fm08_uefa_runtime_full_snapshot *sport;int ok=0,claimed=0,initial;unsigned int y;
    if(!w||!frame||bytes!=sizeof *frame||!epoch||!enter4())return 0;
    if((active4&&active4!=w)||w->pending||!w->ops.runtime.load_ready(w->ops.runtime.context,epoch))return leave4(0);
    copy=malloc(sizeof *copy);sport=malloc(sizeof *sport);if(!copy||!sport)goto done;memcpy(copy,frame,sizeof *copy);
    if(!fm08_uefa_world4_validate(copy,epoch))goto done;
    for(y=0;y<copy->finance.year_count;++y)if(memcmp(copy->finance.years[y].policy_sha256,w->policy,32))goto done;
    if(!fm08_uefa_finance_owner_claim(w))goto done;claimed=!w->enabled;
    memcpy(sport,&copy->full,sizeof *sport);sport->retired_events-=copy->finance_event_count;sport->event_sequence-=copy->finance_event_count;
    initial=(sport->annual_flags&4u)!=0;
    if(!(initial?w->ops.runtime.prepare_restore_initial(w->ops.runtime.context,sport,sizeof *sport,epoch):
        w->ops.runtime.prepare_restore_raw(w->ops.runtime.context,sport,sizeof *sport,epoch)))goto done;
    memcpy(w->finance,&copy->finance,sizeof *w->finance);changed4(w);w->draft_count=0;
    w->enabled=1;w->epoch=epoch;w->pending=1;w->pending_raw_watermark=sport->event_sequence;active4=w;
    if(w->ops.runtime.finish_load(w->ops.runtime.context,epoch,w->pending_raw_watermark)){w->pending=0;ok=1;}
done:if(claimed&&!w->enabled)fm08_uefa_finance_owner_release(w);free(sport);free(copy);return leave4(ok);
}
int __cdecl fm08_uefa_financial_world2_retry_finish_load(fm08_uefa_financial_world2 *w,unsigned int epoch)
{
    int ok=0;if(!w||!enter4())return 0;
    if(w==active4&&w->enabled&&w->pending&&w->epoch==epoch&&w->ops.runtime.load_ready(w->ops.runtime.context,epoch)
        &&w->ops.runtime.finish_load(w->ops.runtime.context,epoch,w->pending_raw_watermark)){w->pending=0;ok=1;}
    return leave4(ok);
}
int __cdecl fm08_uefa_financial_world2_acknowledge(fm08_uefa_financial_world2 *w,const fm08_uefa_world4_snapshot *frame,
    unsigned int bytes,unsigned int epoch,unsigned int whole)
{
    fm08_uefa_world4_snapshot *now;int ok=0;if(!frame||bytes!=sizeof *frame||!enter4())return 0;
    now=malloc(sizeof *now);
    if(now&&ready4(w,epoch)&&export4(w,epoch,now)&&now->whole_event_sequence==whole&&!memcmp(now,frame,sizeof *now)){
        memcpy(w->ack,now,sizeof *now);ok=1;}
    free(now);return leave4(ok);
}
int __cdecl fm08_uefa_financial_world2_can_advance(fm08_uefa_financial_world2 *w,unsigned int epoch)
{
    fm08_uefa_world4_snapshot *now;fm08_uefa_finance2_year *year;int i,ok=0;
    if(!enter4())return 0;if(!ready4(w,epoch)||w->draft_count||!w->finance->year_count||!w->ack->abi)return leave4(0);
    year=&w->finance->years[w->finance->year_count-1];if(year->season==2200||year->frozen_groups!=1023)return leave4(0);
    for(i=0;i<836;++i)if(year->awards[i].reason==1&&!year->awards[i].paid)return leave4(0);
    now=malloc(sizeof *now);
    if(now&&export4(w,epoch,now)&&now->epoch==w->ack->epoch&&now->phase_season==w->ack->phase_season
        &&now->whole_event_sequence>=w->ack->whole_event_sequence&&!memcmp(&now->finance,&w->ack->finance,sizeof now->finance)){
        for(i=0;i<3;++i)if(now->full.phase.status.completed_stages[i]!=63u||now->full.phase.knockout[i].completed!=23)break;
        if(i==3){w->next_season=year->season+1;ok=1;}
    }free(now);return leave4(ok);
}
