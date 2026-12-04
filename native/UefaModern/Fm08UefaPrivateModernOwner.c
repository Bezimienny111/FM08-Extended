#include "Fm08UefaPrivateModernOwner.h"
#include <windows.h>
#include <stdlib.h>
#include <string.h>

typedef char modern_policy48[sizeof(fm08_uefa_private_modern_policy_state)==48?1:-1];
fm08_uefa_private_modern_policy_state fm08_uefa_private_modern_policy={1,48,0,0,{0}};
static fm08_uefa_financial_world2 *owner;
static unsigned char sealed_policy[32];
static int policy_sealed,initial_armed;
static unsigned int money_thread;
static int policy_valid(void)
{
    const fm08_uefa_private_modern_policy_state *p=&fm08_uefa_private_modern_policy;int i,nonzero=0;
    if(p->abi!=1||p->bytes!=48||p->configured!=1||p->reserved)return 0;
    for(i=0;i<32;i++)if(p->policy[i])nonzero=1;
    return nonzero&&(!policy_sealed||!memcmp(p->policy,sealed_policy,32));
}
int __cdecl fm08_uefa_private_modern_policy_ready(void){return policy_valid();}
static int selected(void)
{return fm08_uefa_private_world_mode()==2&&fm08_uefa_private_world_options.sealed==1&&policy_valid();}
static int __cdecl raw_export(void *ctx,fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{(void)ctx;return fm08_uefa_runtime_export_full(out,bytes);}
static int __cdecl raw_prepare(void *ctx,const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch)
{(void)ctx;return fm08_uefa_private_modern_prepare_raw(p,bytes,epoch,0);}
static int __cdecl raw_initial(void *ctx,const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch)
{(void)ctx;return fm08_uefa_private_modern_prepare_raw(p,bytes,epoch,1);}
static int __cdecl raw_finish(void *ctx,unsigned int epoch,unsigned int events)
{(void)ctx;return fm08_uefa_private_modern_finish_raw(epoch,events);}
static void *__cdecl competition(void *ctx,int uid)
{(void)ctx;return ((uefa_finance_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,uid);}
static int __cdecl fresh(void *ctx,unsigned int epoch)
{
    fm08_uefa_runtime_status s;(void)ctx;fm08_uefa_runtime_read_status(&s);
    return selected()&&initial_armed&&fm08_uefa_private_world_options.flags==7
        &&!fm08_uefa_private_modern_load_control.active&&s.world_epoch==epoch;
}
static int __cdecl load_ready(void *ctx,unsigned int epoch)
{(void)ctx;return selected()&&fm08_uefa_private_modern_load_ready(epoch);}
static int create_owner(void)
{
    fm08_uefa_finance_api api;fm08_uefa_financial_world2_ops ops;
    if(!selected())return 0;if(owner)return 1;
    if(!fm08_uefa_private_finance_bind(&api))return 0;
    memset(&ops,0,sizeof ops);ops.runtime.abi=1;ops.runtime.export_raw=raw_export;
    ops.runtime.prepare_restore_raw=raw_prepare;ops.runtime.prepare_restore_initial=raw_initial;
    ops.runtime.finish_load=raw_finish;ops.runtime.resolve_comp=competition;
    ops.runtime.fresh=fresh;ops.runtime.load_ready=load_ready;
    ops.facts_retained=fm08_uefa_private_money_facts_retained;
    owner=fm08_uefa_financial_world2_create(&ops,&api,sealed_policy);return owner!=NULL;
}
int __cdecl fm08_uefa_private_modern_before_setup(void)
{
    if(!selected())return -1;
    if(!policy_sealed){memcpy(sealed_policy,fm08_uefa_private_modern_policy.policy,32);policy_sealed=1;}
    if(!create_owner())return -1;
    if(!fm08_uefa_private_modern_load_control.active&&!initial_armed){
        if(fm08_uefa_private_world_options.flags!=7||!fm08_uefa_runtime_enable_initial_qualifying())return -1;
        initial_armed=1;
    }return 1;
}
int __cdecl fm08_uefa_private_modern_after_setup(void)
{
    fm08_uefa_runtime_status s;fm08_uefa_runtime_full_snapshot *raw;int result;
    if(!selected()||!owner)return -1;if(fm08_uefa_private_modern_load_control.active)return 1;
    raw=malloc(sizeof *raw);if(!raw)return -1;
    fm08_uefa_runtime_read_status(&s);result=fm08_uefa_runtime_export_full(raw,sizeof *raw);
    if(!result||raw->phase_season<1900){free(raw);return 1;}
    free(raw);return fm08_uefa_financial_world2_enable(owner,s.world_epoch)?1:-1;
}
int __cdecl fm08_uefa_private_modern_begin_load(unsigned int epoch)
{
    if(!epoch||!selected())return 0;
    if(!policy_sealed){memcpy(sealed_policy,fm08_uefa_private_modern_policy.policy,32);policy_sealed=1;}
    if(owner&&!fm08_uefa_financial_world2_destroy(owner))return 0;
    owner=NULL;initial_armed=0;return create_owner();
}
static int __cdecl export_world(fm08_uefa_world4_snapshot *out,unsigned int bytes)
{
    fm08_uefa_runtime_status s;if(!selected()||!owner)return 0;fm08_uefa_runtime_read_status(&s);
    return fm08_uefa_financial_world2_export(owner,s.world_epoch,out,bytes);
}
static const fm08_uefa_private_modern_capture_api capture_api={fm08_uefa_runtime_ready,
    fm08_uefa_runtime_read_status,export_world,fm08_uefa_private_native_calendar};
int __cdecl fm08_uefa_private_modern_capture_now(void *gate)
{return selected()?fm08_uefa_private_modern_capture_with_api(gate,&capture_api):0;}
int __cdecl fm08_uefa_private_modern_export_full(fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{
    fm08_uefa_world4_snapshot *world;int ok=0;if(!out||bytes!=sizeof *out||!selected())return 0;
    world=malloc(sizeof *world);if(!world)return 0;
    if(export_world(world,sizeof *world)){memcpy(out,&world->full,sizeof *out);ok=1;}free(world);return ok;
}
int __cdecl fm08_uefa_private_modern_capture_full(fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{
    unsigned int gate[16]={1,1};const fm08_uefa_private_modern_transport_state *t=&fm08_uefa_private_modern_capture;long serial;
    if(!out||bytes!=sizeof *out||fm08_uefa_private_modern_capture_now(gate)!=1)return 0;
    serial=t->serial;if(t->writing||serial<=0)return 0;memcpy(out,&t->snapshot.full,sizeof *out);
    return !t->writing&&serial==t->serial&&out->phase.status.world_epoch==t->epoch&&out->event_sequence==t->watermark;
}
int __cdecl fm08_uefa_private_modern_retain_full(const fm08_uefa_runtime_full_snapshot *retained,
    unsigned int bytes,unsigned int epoch,unsigned int aggregate)
{
    fm08_uefa_world4_snapshot *world;int ok=0;
    if(!retained||bytes!=sizeof *retained||!selected()||!owner)return 0;
    world=malloc(sizeof *world);if(!world)return 0;
    if(fm08_uefa_financial_world2_export(owner,epoch,world,sizeof *world)
        &&world->whole_event_sequence==aggregate&&fm08_uefa_loaded_state_equal(retained,&world->full))
        ok=fm08_uefa_financial_world2_acknowledge(owner,world,sizeof *world,epoch,aggregate);
    free(world);return ok;
}
int __cdecl fm08_uefa_private_modern_ack_qualifying(const fm08_uefa_qualifying_state *history,
    unsigned int bytes,unsigned int epoch,unsigned int aggregate)
{
    fm08_uefa_world4_snapshot *world;int ok=0;
    if(!history||bytes!=sizeof *history||!selected()||!owner)return 0;
    world=malloc(sizeof *world);if(!world)return 0;
    if(fm08_uefa_financial_world2_export(owner,epoch,world,sizeof *world)&&world->whole_event_sequence==aggregate
        &&!memcmp(history,&world->full.annual,sizeof *history)
        &&fm08_uefa_financial_world2_acknowledge(owner,world,sizeof *world,epoch,aggregate))
        ok=fm08_uefa_runtime_acknowledge_qualifying(history,bytes,epoch,aggregate-world->finance_event_count);
    free(world);return ok;
}
int __cdecl fm08_uefa_private_modern_can_advance(unsigned int epoch)
{return selected()&&owner&&fm08_uefa_financial_world2_can_advance(owner,epoch);}
static int __cdecl begin_load(void *ctx,unsigned int epoch)
{(void)ctx;return fm08_uefa_private_world_begin_load(epoch);}
static int __cdecl restore(void *ctx,const fm08_uefa_world4_snapshot *world,unsigned int bytes,unsigned int epoch)
{(void)ctx;return selected()&&owner&&fm08_uefa_financial_world2_restore(owner,world,bytes,epoch);}
static int __cdecl retry_finish(void *ctx,unsigned int epoch)
{(void)ctx;return selected()&&owner&&fm08_uefa_financial_world2_retry_finish_load(owner,epoch);}
static int same_loaded_world(const fm08_uefa_world4_snapshot *current,const fm08_uefa_world4_snapshot *saved)
{
    // Native restore resets ONLY the existing44 observational status bytes.
    // Keep the entire World4 identity/header and Finance2 receipts EXACT.
    return current&&saved&&!memcmp(current,saved,offsetof(fm08_uefa_world4_snapshot,full))
        &&fm08_uefa_world4_validate(current,current->epoch)&&fm08_uefa_world4_validate(saved,saved->epoch)
        &&fm08_uefa_loaded_state_equal(&current->full,&saved->full)
        &&!memcmp(&current->finance,&saved->finance,sizeof current->finance);
}
static int __cdecl retain_world(void *ctx,const fm08_uefa_world4_snapshot *world,unsigned int bytes,unsigned int epoch,unsigned int aggregate)
{
    fm08_uefa_world4_snapshot *current;int ok=0;(void)ctx;
    if(!selected()||!owner||!world||bytes!=sizeof *world||world->epoch!=epoch||world->whole_event_sequence!=aggregate)return 0;
    current=malloc(sizeof *current);if(!current)return 0;
    if(fm08_uefa_financial_world2_export(owner,epoch,current,sizeof *current)&&same_loaded_world(current,world))
        ok=fm08_uefa_financial_world2_acknowledge(owner,current,sizeof *current,epoch,aggregate);
    free(current);return ok;
}
const fm08_uefa_private_modern_load_owner *__cdecl fm08_uefa_private_modern_load_bind(void)
{
    static const fm08_uefa_private_modern_load_owner ops={NULL,begin_load,restore,retry_finish,retain_world};return &ops;
}
static int __cdecl money_ready(void *ctx,unsigned int epoch,unsigned int token,unsigned int date)
{
    fm08_uefa_runtime_status s;(void)ctx;fm08_uefa_runtime_read_status(&s);
    return selected()&&owner&&money_thread==GetCurrentThreadId()&&!fm08_uefa_private_modern_load_control.active
        &&fm08_uefa_private_modern_load_control.phase>=0&&fm08_uefa_runtime_ready()
        &&s.configured&&s.world_mode==2&&s.world_epoch==epoch&&s.setup_status>=1&&!s.last_error
        &&*(const unsigned int *)0x01911160==token&&*(const unsigned int *)0x01B1EE14==date;
}
static int __cdecl money_begin(void *ctx,unsigned int epoch,fm08_uefa_financial_delta *delta)
{(void)ctx;return fm08_uefa_financial_world2_begin(owner,epoch,delta);}
static int __cdecl money_capture(void *ctx,unsigned int epoch,fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{(void)ctx;return fm08_uefa_private_modern_capture_full(out,bytes)&&out->phase.status.world_epoch==epoch;}
static int __cdecl money_propose(void *ctx,unsigned int epoch,int kind,int cup,const unsigned char facts[32],
    const fm08_uefa_award2 *eur,int count,fm08_uefa_award2 *quotes,int capacity)
{(void)ctx;return fm08_uefa_financial_world2_propose(owner,epoch,kind,cup,facts,eur,count,quotes,capacity);}
static int __cdecl money_commit(void *ctx,unsigned int epoch,int kind,int cup,const unsigned char facts[32],
    const fm08_uefa_award2 *quotes,int count,fm08_uefa_financial_delta *delta)
{(void)ctx;return fm08_uefa_financial_world2_commit(owner,epoch,kind,cup,facts,quotes,count,delta);}
static int __cdecl money_cancel(void *ctx,unsigned int epoch,const unsigned char facts[32])
{(void)ctx;return fm08_uefa_financial_world2_cancel(owner,epoch,facts);}
static int __cdecl money_pay(void *ctx,unsigned int epoch,int kind,int cup,fm08_uefa_financial_delta *delta)
{(void)ctx;return fm08_uefa_financial_world2_pay(owner,epoch,kind,cup,delta);}
static int __cdecl money_retain(void *ctx,unsigned int epoch)
{
    const fm08_uefa_private_modern_transport_state *t=&fm08_uefa_private_modern_capture;(void)ctx;
    return !t->writing&&t->serial>0&&t->epoch==epoch
        &&fm08_uefa_financial_world2_acknowledge(owner,&t->snapshot,sizeof t->snapshot,epoch,t->watermark);
}
static int __cdecl money_scores(void *ctx,const fm08_uefa_runtime_full_snapshot *source,int cup,
    fm08_uefa_score_archive *out,unsigned int bytes,fm08_uefa_score_archive_progress *progress)
{(void)ctx;return fm08_uefa_private_phase_scores(source,cup,out,bytes,progress);}
static void __cdecl money_yield(void *ctx){(void)ctx;Sleep(10);}
int __cdecl fm08_uefa_private_modern_money(unsigned int epoch,unsigned int token,unsigned int date)
{
    static const fm08_uefa_private_money_api api={NULL,money_ready,money_begin,money_capture,money_propose,
        money_commit,money_cancel,money_pay,money_retain,money_scores,money_yield};int result,needed;
    if(!selected()||!owner||money_thread){fm08_uefa_private_log("UEFA modern settle refused before work: selected%d owner%d busyThread%u\n",selected(),owner!=NULL,money_thread);return 0;}money_thread=GetCurrentThreadId();
    if(!money_ready(NULL,epoch,token,date)){fm08_uefa_private_log("UEFA modern settle readiness refused: epoch%u token%u date%u\n",epoch,token,date);money_thread=0;return 0;}
    needed=fm08_uefa_financial_world2_needs_settlement(owner,epoch);
    if(needed<=0){if(needed<0)fm08_uefa_private_log("UEFA modern work selector refused: detail%d epoch%u date%u\n",fm08_uefa_financial_world2_work_failure(),epoch,date);money_thread=0;return needed==0;}
    result=fm08_uefa_private_money_run_with_api(epoch,token,date,sealed_policy,&api);
    if(!result)fm08_uefa_private_log("UEFA modern money refused: phase%ld result%ld generation%u command%u kind%d cup%d credits%u events%u\n",
        fm08_uefa_private_money.phase,fm08_uefa_private_money.result,fm08_uefa_private_money.generation,
        fm08_uefa_private_money.command_serial,fm08_uefa_private_money.kind,fm08_uefa_private_money.cup,
        fm08_uefa_private_money.credits,fm08_uefa_private_money.financial_events);
    money_thread=0;return result;
}
