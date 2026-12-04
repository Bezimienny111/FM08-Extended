#include "Fm08UefaFinancialWorld.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <intrin.h>
#pragma intrinsic(_InterlockedCompareExchange)
#pragma intrinsic(_InterlockedExchange)
typedef unsigned char byte;
struct fm08_uefa_financial_world {
    fm08_uefa_financial_world_ops ops;fm08_uefa_finance_api api;
    fm08_uefa_finance_state *finance;fm08_uefa_world_snapshot *ack;
    unsigned int epoch,pending_raw_watermark;int enabled,pending,next_season;
};
static volatile long busy;
static fm08_uefa_financial_world *active;
static int enter(void){return !_InterlockedCompareExchange(&busy,1,0);}
static int leave(int r){_InterlockedExchange(&busy,0);return r;}
static int ready(fm08_uefa_financial_world *w,unsigned int epoch)
{return w&&w==active&&w->enabled&&!w->pending&&epoch&&w->epoch==epoch;}
static int raw(fm08_uefa_financial_world *w,unsigned int epoch,fm08_uefa_runtime_full_snapshot *p)
{return w->ops.export_raw(w->ops.context,p,sizeof *p)&&p->abi==2&&p->bytes==sizeof *p
    &&p->phase.abi==1&&p->phase.bytes==sizeof p->phase&&p->phase.status.configured==1
    &&p->phase.status.world_mode==2&&p->phase.status.setup_status>0&&p->phase.status.world_epoch==epoch
    &&p->phase_season>=1900&&p->phase_season<=2200;}
static int stable(fm08_uefa_financial_world *w,unsigned int epoch,const fm08_uefa_runtime_full_snapshot *p)
{
    fm08_uefa_runtime_full_snapshot *again=malloc(sizeof *again);int ok=0;
    if(again){ok=raw(w,epoch,again)&&!memcmp(again,p,sizeof *p);free(again);}return ok;
}
static int wrap(const fm08_uefa_finance_state *finance,const fm08_uefa_runtime_full_snapshot *p,
    unsigned int epoch,fm08_uefa_world_snapshot *out)
{
    fm08_uefa_runtime_full_snapshot *copy;unsigned int n=finance->event_count;int ok=0;
    if(p->retired_events>UINT_MAX-n||p->event_sequence>UINT_MAX-n)return 0;
    copy=malloc(sizeof *copy);if(!copy)return 0;memcpy(copy,p,sizeof *copy);
    copy->retired_events+=n;copy->event_sequence+=n;
    ok=fm08_uefa_world_wrap(copy,finance,epoch,0,out,sizeof *out);free(copy);return ok;
}
static int export_locked(fm08_uefa_financial_world *w,unsigned int epoch,fm08_uefa_world_snapshot *out)
{
    fm08_uefa_runtime_full_snapshot *p;fm08_uefa_world_snapshot *candidate;int ok=0;
    p=malloc(sizeof *p);candidate=malloc(sizeof *candidate);
    if(p&&candidate&&raw(w,epoch,p)&&wrap(w->finance,p,epoch,candidate)&&stable(w,epoch,p)){
        memcpy(out,candidate,sizeof *out);ok=1;
    }free(candidate);free(p);return ok;
}
fm08_uefa_financial_world *__cdecl fm08_uefa_financial_world_create(
    const fm08_uefa_financial_world_ops *ops,const fm08_uefa_finance_api *api)
{
    fm08_uefa_financial_world *w;
    if(!ops||ops->abi!=1||!ops->export_raw||!ops->prepare_restore_raw||!ops->prepare_restore_initial
        ||!ops->finish_load||!ops->resolve_comp||!ops->fresh||!ops->load_ready||!api||api->abi!=1||!enter())return 0;
    w=calloc(1,sizeof *w);
    if(w){w->finance=calloc(1,sizeof *w->finance);w->ack=malloc(sizeof *w->ack);
        if(!w->finance||!w->ack||!fm08_uefa_finance_state_init(w->finance)){
            free(w->finance);free(w->ack);free(w);w=0;
        }else {w->ops=*ops;w->api=*api;memset(w->ack,0,sizeof *w->ack);}}
    leave(0);return w;
}
int __cdecl fm08_uefa_financial_world_destroy(fm08_uefa_financial_world *w)
{
    if(!w||!enter())return 0;if(active==w)active=0;
    fm08_uefa_finance_owner_release(w);
    free(w->finance);free(w->ack);free(w);return leave(1);
}
int __cdecl fm08_uefa_financial_world_enable(fm08_uefa_financial_world *w,unsigned int epoch)
{
    fm08_uefa_runtime_full_snapshot *p;fm08_uefa_world_snapshot *test;int ok=0;
    if(!w||!epoch||!enter())return 0;
    if(w->enabled)return leave(ready(w,epoch));
    if(active||!w->ops.fresh(w->ops.context,epoch)||!fm08_uefa_finance_owner_claim(w))return leave(0);
    p=malloc(sizeof *p);test=malloc(sizeof *test);
    if(p&&test&&raw(w,epoch,p)&&p->annual_flags==4&&!p->retired_events&&!p->phase.status.event_sequence
        &&!p->phase.status.entries[0]&&!p->phase.status.entries[1]&&!p->phase.status.entries[2]
        &&!p->phase.status.result_calls
        &&(!p->annual.abi||(!p->annual.drawn&&!p->annual.completed&&!fm08_uefa_qualifying_revision(&p->annual)))
        &&wrap(w->finance,p,epoch,test)&&stable(w,epoch,p)&&w->ops.fresh(w->ops.context,epoch)){
        w->epoch=epoch;w->enabled=1;active=w;ok=1;
    }if(!ok)fm08_uefa_finance_owner_release(w);free(test);free(p);return leave(ok);
}
int __cdecl fm08_uefa_financial_world_export(fm08_uefa_financial_world *w,unsigned int epoch,
    fm08_uefa_world_snapshot *out,unsigned int bytes)
{
    int ok;if(!out||bytes!=sizeof *out||!enter())return 0;
    ok=ready(w,epoch)&&export_locked(w,epoch,out);return leave(ok);
}
static int identities(fm08_uefa_financial_world *w,const fm08_uefa_runtime_full_snapshot *p,
    void **comps,void **phases,void **finals,int tv)
{
    static const int uids[3]={1301394,1301396,99000001};int c;
    for(c=0;c<3;++c){const byte *comp=w->ops.resolve_comp(w->ops.context,uids[c]);const void *const *stages;
        if(!comp||*(const void *const *)comp!=w->api.comp_vtable||*(const int *)(comp+0x14)!=uids[c]
            ||comp[0xE9]!=(c?22:21)||*(const unsigned short *)(comp+0xD8)!=p->phase_season)return 0;
        stages=*(const void *const *const *)(comp+0xD0);
        if(!stages||!comp[0xD4]||!stages[0]||*(const void *const *)stages[0]!=w->api.league_vtable
            ||((const byte *)stages[0])[0x18]||((const byte *)stages[0])[0x38]!=36
            ||*(const void *const *)((const byte *)stages[0]+0x30)!=comp)return 0;
        comps[c]=(void *)comp;phases[c]=(void *)stages[0];finals[c]=0;
        if(tv){const byte *f;
            if(comp[0xD4]<6||!(f=stages[5])||*(const void *const *)f!=w->api.cup_vtable
                ||f[0x18]!=5||f[0x20]!=1||*(const void *const *)(f+0x30)!=comp
                ||p->phase.status.completed_stages[c]!=63u||p->phase.knockout[c].completed!=23)return 0;
            finals[c]=(void *)f;
        }
    }return 1;
}
static int ids_equal(const fm08_uefa_finance_year *y,const int *ids)
{int i;for(i=0;i<108;++i)if(y->book.teams[i].team_uid!=ids[i])return 0;return 1;}
static int begun(fm08_uefa_financial_world *w,const fm08_uefa_runtime_full_snapshot *p,
    fm08_uefa_finance_state *candidate)
{
    int e=0;unsigned int n=candidate->year_count;const int *ids=&p->phase.slot_uids[0][0];
    if((p->annual_flags&5u)==4u)return 0;
    if(n){const fm08_uefa_finance_year *last=&candidate->years[n-1];
        if(last->season==p->phase_season)return ids_equal(last,ids);
        if(p->phase_season!=last->season+1||w->next_season!=p->phase_season)return 0;
    }else if(p->annual_flags!=7)return 0; // never assume an ordinary progressed career had zero payouts
    return fm08_uefa_finance_state_begin_year(candidate,ids,108,p->phase_season,0,&e);
}
static int facts(const fm08_uefa_runtime_full_snapshot *p,fm08_uefa_finance_modern_cl_inputs *cl,
    fm08_uefa_finance_el_field *el)
{
    static const int nodes[8]={19,0,1,2,3,4,5,6},rounds[8]={0,1,2,3,4,2,3,4};
    int field[36],i,j,k,found;const int *ids=&p->phase.slot_uids[0][0];
    const fm08_uefa_runtime_knockout *ko=&p->phase.knockout[1];
    if((p->annual_flags!=3&&p->annual_flags!=7)||p->annual.season!=p->phase_season
        ||p->annual.completed!=0x7FFFFu||!fm08_uefa_qualifying_validate(&p->annual)
        ||fm08_uefa_qualifying_field(&p->annual,19,field,36)!=36)return 0;
    memset(cl,0,sizeof *cl);cl->magic=UEFA_FINANCE_MODERN_MAGIC;cl->abi=1;cl->byte_size=sizeof *cl;
    cl->policy=1;cl->season=p->phase_season;cl->team_count=36;
    for(i=0;i<36;++i){fm08_uefa_finance_modern_cl_fact *f=&cl->teams[i];int count=0;
        f->team_uid=ids[i];f->known=3;
        for(j=0;j<36&&field[j]!=ids[i];++j){}if(j==36)return 0;
        for(j=0;j<8;++j){fm08_uefa_qualifying_node info;
            if(!fm08_uefa_qualifying_node_info(&p->annual,nodes[j],&info))return 0;
            for(k=0;k<info.direct;++k)if(p->annual.direct[nodes[j]][k]==ids[i]){f->entry_round=rounds[j];++count;}
        }if(count!=1)return 0;
        found=0;for(j=0;j<36;++j)if(p->phase.knockout[0].bracket.ranked_uids[j]==ids[i]){f->final_league_position=j+1;++found;}
        if(found!=1)return 0;
    }
    if(!fm08_uefa_finance_modern_cl_valid(cl,ids,108,p->phase_season)
        ||!fm08_uefa_bracket_round(&ko->bracket,2,ko->winners,16,el->quarter,8)
        ||!fm08_uefa_bracket_round(&ko->bracket,3,ko->winners,20,el->semi,4)
        ||!fm08_uefa_bracket_round(&ko->bracket,4,ko->winners,22,el->final,2))return 0;
    return 1;
}
static int pay_locked(fm08_uefa_financial_world *w,unsigned int epoch,int tv,fm08_uefa_financial_delta *delta)
{
    fm08_uefa_runtime_full_snapshot *p;fm08_uefa_finance_state *candidate;fm08_uefa_world_snapshot *validation;
    fm08_uefa_finance_quote q[2][36];fm08_uefa_finance_modern_cl_inputs cl;
    fm08_uefa_finance_el_field el;fm08_uefa_finance_year *y;
    void *comps[3],*phases[3],*finals[3];int c,n,e,ok=0,kind=tv?UEFA_FINANCE_TV:UEFA_FINANCE_ENTRY;
    unsigned int before=w->finance->event_count;
    p=malloc(sizeof *p);candidate=malloc(sizeof *candidate);validation=malloc(sizeof *validation);
    if(!p||!candidate||!validation||!raw(w,epoch,p)||!identities(w,p,comps,phases,finals,tv))goto done;
    memcpy(candidate,w->finance,sizeof *candidate);
    if(!begun(w,p,candidate))goto done;y=&candidate->years[candidate->year_count-1];
    if(tv&&!facts(p,&cl,&el))goto done;
    if(tv&&((y->flags&4u)&&memcmp(&y->modern_cl,&cl,sizeof cl)))goto done;
    if(tv&&((y->flags&8u)&&memcmp(&y->el_field,&el,sizeof el)))goto done;
    for(c=0;c<2;++c){unsigned int flag=tv?(c?8u:4u):(c?2u:1u);int count=tv&&c?8:36;
        void *stage=tv&&c?finals[c]:phases[c];
        if(y->flags&flag)memcpy(q[c],tv?(c?y->el_tv:y->cl_tv):(c?y->el_entry:y->cl_entry),(size_t)count*sizeof q[c][0]);
        else if(tv&&!c){if(!fm08_uefa_finance_quote_modern_cl_tv(&w->api,comps[c],stage,finals[c],p->phase_season,
                &p->phase.slot_uids[0][0],108,&cl,q[c],36,&n)||n!=count)goto done;}
        else if(!fm08_uefa_finance_quote_native(&w->api,comps[c],stage,tv?finals[c]:0,p->phase_season,
            &p->phase.slot_uids[0][0],108,c,kind,tv?&el:0,q[c],36,&n)||n!=count)goto done;
        if(!fm08_uefa_finance_preflight_frozen_native(&w->api,comps[c],stage,tv?finals[c]:0,p->phase_season,
            &p->phase.slot_uids[0][0],108,c,kind,tv?&el:0,q[c],count))goto done;
    }
    if(!stable(w,epoch,p))goto done; // native lookup/converter mutation is caught before any archive/credit change
    for(c=0;c<2;++c){
        if(!tv){if(!fm08_uefa_finance_state_freeze_entry(candidate,&p->phase.slot_uids[0][0],108,p->phase_season,c,q[c],36,&e))goto done;}
        else if(!c){if(!fm08_uefa_finance_state_freeze_modern_cl_tv(candidate,&p->phase.slot_uids[0][0],108,p->phase_season,&cl,q[c],36,&e))goto done;}
        else if(!fm08_uefa_finance_state_freeze_el_tv(candidate,&p->phase.slot_uids[0][0],108,p->phase_season,&el,q[c],8,&e))goto done;
    }
    if(!wrap(candidate,p,epoch,validation))goto done; // required export envelope must be valid BEFORE any credit
    // The canonical complete plans are committed BEFORE the first credit. Busy
    // prevents snapshots during credit/receipt updates. Persistence caller owns
    // crash consistency with the matching native save; no file IO occurs here.
    memcpy(w->finance,candidate,sizeof *candidate);
    ok=1;
    for(c=0;c<2;++c){int credits=0;
        if(!fm08_uefa_finance_state_apply_native(w->finance,&p->phase.slot_uids[0][0],108,p->phase_season,c,kind,
            &w->api,comps[c],tv&&c?finals[c]:phases[c],tv?finals[c]:0,&credits)){delta->credits+=credits;ok=0;break;}
        delta->credits+=credits;
    }
    delta->events=(int)(w->finance->event_count-before);
    if(delta->events){memset(w->ack,0,32);w->next_season=0;}
 done:free(validation);free(candidate);free(p);return ok;
}
static int settle(fm08_uefa_financial_world *w,unsigned int epoch,int tv,fm08_uefa_financial_delta *delta)
{
    int ok;if(delta)memset(delta,0,sizeof *delta);if(!delta||!enter())return 0;
    ok=ready(w,epoch)&&pay_locked(w,epoch,tv,delta);return leave(ok);
}
int __cdecl fm08_uefa_financial_world_entry(fm08_uefa_financial_world *w,unsigned int epoch,fm08_uefa_financial_delta *d){return settle(w,epoch,0,d);}
int __cdecl fm08_uefa_financial_world_tv(fm08_uefa_financial_world *w,unsigned int epoch,fm08_uefa_financial_delta *d){return settle(w,epoch,1,d);}
int __cdecl fm08_uefa_financial_world_restore(fm08_uefa_financial_world *w,
    const fm08_uefa_world_snapshot *frame,unsigned int bytes,unsigned int epoch)
{
    fm08_uefa_world_snapshot *copy;fm08_uefa_runtime_full_snapshot *sport;int ok=0,initial,claimed=0,was_enabled;
    if(!w||!frame||bytes!=sizeof *frame||!epoch||!enter())return 0;
    if((active&&active!=w)||w->pending||!w->ops.load_ready(w->ops.context,epoch))return leave(0);
    copy=malloc(sizeof *copy);sport=malloc(sizeof *sport);
    if(!copy||!sport)goto done;memcpy(copy,frame,sizeof *copy);
    if(!fm08_uefa_world_validate(copy,epoch))goto done;
    was_enabled=w->enabled;if(!fm08_uefa_finance_owner_claim(w))goto done;claimed=!was_enabled;
    memcpy(sport,&copy->full,sizeof *sport);
    sport->retired_events-=copy->finance_event_count;sport->event_sequence-=copy->finance_event_count;
    initial=(sport->annual_flags&4u)!=0;
    if(!(initial?w->ops.prepare_restore_initial(w->ops.context,sport,sizeof *sport,epoch):
        w->ops.prepare_restore_raw(w->ops.context,sport,sizeof *sport,epoch)))goto done;
    memcpy(w->finance,&copy->finance,sizeof *w->finance);memset(w->ack,0,32);w->next_season=0;
    w->enabled=1;w->epoch=epoch;w->pending=1;w->pending_raw_watermark=sport->event_sequence;active=w;
    if(w->ops.finish_load(w->ops.context,epoch,w->pending_raw_watermark)){w->pending=0;ok=1;}
 done:if(claimed&&!w->enabled)fm08_uefa_finance_owner_release(w);free(sport);free(copy);return leave(ok);
}
int __cdecl fm08_uefa_financial_world_retry_finish_load(fm08_uefa_financial_world *w,unsigned int epoch)
{
    int ok=0;if(!w||!enter())return 0;
    if(w==active&&w->enabled&&w->pending&&w->epoch==epoch&&w->ops.load_ready(w->ops.context,epoch)
        &&w->ops.finish_load(w->ops.context,epoch,w->pending_raw_watermark)){w->pending=0;ok=1;}
    return leave(ok);
}
int __cdecl fm08_uefa_financial_world_acknowledge(fm08_uefa_financial_world *w,
    const fm08_uefa_world_snapshot *frame,unsigned int bytes,unsigned int epoch,unsigned int whole)
{
    fm08_uefa_world_snapshot *current;int ok=0;
    if(!frame||bytes!=sizeof *frame||!enter())return 0;
    current=malloc(sizeof *current);
    if(current&&ready(w,epoch)&&export_locked(w,epoch,current)&&current->whole_event_sequence==whole
        &&!memcmp(frame,current,sizeof *current)){memcpy(w->ack,current,sizeof *current);ok=1;}
    free(current);return leave(ok);
}
int __cdecl fm08_uefa_financial_world_can_advance(fm08_uefa_financial_world *w,unsigned int epoch)
{
    fm08_uefa_world_snapshot *current;fm08_uefa_finance_year *last;int ok=0,ids[108],i;
    if(!enter())return 0;if(!ready(w,epoch)||!w->finance->year_count||!w->ack->abi)return leave(0);
    current=malloc(sizeof *current);last=&w->finance->years[w->finance->year_count-1];
    for(i=0;i<108;++i)ids[i]=last->book.teams[i].team_uid;
    if(current&&last->flags==15u&&last->season<2200&&fm08_uefa_finance_events(&last->book,ids,108)==116
        &&export_locked(w,epoch,current)&&current->epoch==w->ack->epoch
        &&current->phase_season==w->ack->phase_season&&current->whole_event_sequence>=w->ack->whole_event_sequence
        &&!memcmp(&current->finance,&w->ack->finance,sizeof current->finance)){
        for(i=0;i<3;++i)if(current->full.phase.status.completed_stages[i]!=63u||current->full.phase.knockout[i].completed!=23)break;
        if(i==3){w->next_season=last->season+1;ok=1;}
    }free(current);return leave(ok);
}
