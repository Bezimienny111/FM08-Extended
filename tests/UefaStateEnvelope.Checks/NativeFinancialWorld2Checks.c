#define main native_credit_fixture_main
#include "NativeFinance2NativeChecks.c"
#undef main
#include "Fm08UefaFinancialWorld2.h"

static fm08_uefa_runtime_full_snapshot *raw_state;
static int retained,fresh_state,load_state,finish_fail,prepared,finished;
static fm08_uefa_financial_world2 *world_owner;
static unsigned char owner_policy[32],fact_hash[32];
static int __cdecl owner_raw(void *ctx,fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{if(ctx!=&epoch||bytes!=sizeof *out)return 0;memcpy(out,raw_state,sizeof *out);return 1;}
static int __cdecl owner_prepare(void *ctx,const fm08_uefa_runtime_full_snapshot *in,unsigned int bytes,unsigned int e)
{if(ctx!=&epoch||bytes!=sizeof *in||e!=epoch||in->phase.status.world_epoch!=e)return 0;memcpy(raw_state,in,sizeof *in);++prepared;return 1;}
static int __cdecl owner_finish(void *ctx,unsigned int e,unsigned int watermark)
{++finished;return ctx==&epoch&&e==epoch&&watermark==raw_state->event_sequence&&!finish_fail;}
static int __cdecl owner_fresh(void *ctx,unsigned int e){return ctx==&epoch&&fresh_state&&e==epoch;}
static int __cdecl owner_load(void *ctx,unsigned int e){return ctx==&epoch&&load_state&&e==epoch;}
static int __cdecl owner_retained(void *ctx,unsigned int e,int year,int kind,int cup,
    const unsigned char policy[32],const unsigned char facts[32],const fm08_uefa_award2 *quotes,int count)
{return ctx==&epoch&&e==epoch&&year==season&&kind>=1&&kind<=4&&cup>=-1&&cup<3&&quotes&&count>0
    &&!memcmp(policy,owner_policy,32)&&!memcmp(facts,fact_hash,32)&&retained;}
static void ops_setup(fm08_uefa_financial_world2_ops *ops)
{
    memset(ops,0,sizeof *ops);ops->runtime.abi=1;ops->runtime.context=&epoch;ops->runtime.export_raw=owner_raw;
    ops->runtime.prepare_restore_initial=owner_prepare;ops->runtime.prepare_restore_raw=owner_prepare;ops->runtime.finish_load=owner_finish;
    ops->runtime.resolve_comp=resolve_comp;ops->runtime.fresh=owner_fresh;ops->runtime.load_ready=owner_load;ops->facts_retained=owner_retained;
}
static fm08_uefa_runtime_full_snapshot *legacy_raw(const char *path)
{
    FILE *file=fopen(path,"rb");fm08_uefa_world_snapshot *old=malloc(sizeof *old);fm08_uefa_runtime_full_snapshot *raw=malloc(sizeof *raw);
    NEED(file&&old&&raw);NEED(fread(old,1,sizeof *old,file)==sizeof *old&&fgetc(file)==EOF&&!fclose(file));
    NEED(fm08_uefa_world_validate(old,old->epoch));memcpy(raw,&old->full,sizeof *raw);
    raw->retired_events-=old->finance_event_count;raw->event_sequence-=old->finance_event_count;free(old);return raw;
}
static void initial_ids(const fm08_uefa_runtime_full_snapshot *raw)
{
    fm08_uefa_qualifying_node node;int a,b,i;n=0;
    for(a=0;a<22;++a){NEED(fm08_uefa_qualifying_node_info(&raw->annual,a,&node));
        for(b=0;b<node.direct;++b){NEED(n<512);initial[n++]=raw->annual.direct[a][b];}}
    for(a=1;a<n;++a){i=initial[a];b=a;while(b&&initial[b-1]>i){initial[b]=initial[b-1];--b;}initial[b]=i;}
    memcpy(phase,&raw->phase.slot_uids[0][0],sizeof phase);season=raw->phase_season;epoch=raw->phase.status.world_epoch;
}
static void pending_from(const fm08_uefa_runtime_full_snapshot *active)
{
    memcpy(raw_state,active,sizeof *raw_state);raw_state->retired_events=raw_state->event_sequence=0;raw_state->annual_flags=4;
    memset(&raw_state->annual,0,sizeof raw_state->annual);memset(&raw_state->proposal,0,sizeof raw_state->proposal);memset(raw_state->plans,0,sizeof raw_state->plans);
    memset(&raw_state->phase.status,0,sizeof raw_state->phase.status);raw_state->phase.status.configured=1;raw_state->phase.status.setup_status=1;
    raw_state->phase.status.world_mode=2;raw_state->phase.status.world_epoch=epoch;
    memset(raw_state->phase.knockout,0,sizeof raw_state->phase.knockout);memset(raw_state->phase.cards,0,sizeof raw_state->phase.cards);
    memset(raw_state->phase.bracket_decisions,0,sizeof raw_state->phase.bracket_decisions);
    NEED(fm08_uefa_full_envelope_validate(raw_state,epoch));
}
static void rows_for(int g,fm08_uefa_award2 *rows,int *count)
{
    int i,kind=g?1+(g-1)/3:4,cup=g?(g-1)%3:-1;*count=g?36:n;memset(rows,0,(size_t)*count*sizeof *rows);
    for(i=0;i<*count;++i){rows[i].team_uid=g?phase[cup*36+i]:initial[i];rows[i].competition_uid=g?comp_uids[cup]:comp_uids[0];
        rows[i].kind=kind;rows[i].reason=g?1:2;rows[i].amount_eur=g?1000+g:0;}
}
static void emit_world(const char *folder,const char *name,const fm08_uefa_world4_snapshot *w)
{
    char path[2048];FILE *file;NEED(sprintf_s(path,sizeof path,"%s/%s",folder,name)>0);
    file=fopen(path,"rb");if(file){fclose(file);NEED(0);}file=fopen(path,"wb");NEED(file!=0);
    NEED(fwrite(w,1,sizeof *w,file)==sizeof *w&&!fclose(file));
}
#ifndef FM08_OWNER_CHECK_MAIN
#define FM08_OWNER_CHECK_MAIN main
#endif
int FM08_OWNER_CHECK_MAIN(int argc,char **argv)
{
    fm08_uefa_runtime_full_snapshot *active,*final;
    fm08_uefa_world4_snapshot *out,*saved;fm08_uefa_finance_api api;fm08_uefa_financial_world2_ops ops;
    fm08_uefa_financial_world *classic;fm08_uefa_financial_delta d;fm08_uefa_award2 *eur,*converted,*copy;
    unsigned int base_events;int count,g,e,before,total_frozen;
    NEED(argc==4);active=legacy_raw(argv[1]);final=legacy_raw(argv[2]);raw_state=malloc(sizeof *raw_state);
    out=malloc(sizeof *out);saved=malloc(sizeof *saved);eur=malloc(512*sizeof *eur);converted=malloc(512*sizeof *converted);copy=malloc(512*sizeof *copy);
    NEED(raw_state&&out&&saved&&eur&&converted&&copy);initial_ids(active);setup(&api);ops_setup(&ops);memset(owner_policy,0x7a,32);memset(fact_hash,0x31,32);
    // The retained C32 frames are sporting fixtures. All amounts/fact receipts
    // below are EXPLICIT lifecycle mocks, not the approved production quotes.
    pending_from(active);fresh_state=1;world_owner=fm08_uefa_financial_world2_create(&ops,&api,owner_policy);NEED(world_owner!=0);
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==-1);
    NEED(!fm08_uefa_financial_world2_export(world_owner,epoch,out,sizeof *out));
    NEED(fm08_uefa_financial_world2_enable(world_owner,epoch));NEED(fm08_uefa_financial_world2_export(world_owner,epoch,out,sizeof *out)&&!out->finance.year_count);
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==1);
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch+1)==-1);
    classic=fm08_uefa_financial_world_create(&ops.runtime,&api);NEED(classic!=0);
    NEED(!fm08_uefa_financial_world_enable(classic,epoch));NEED(fm08_uefa_financial_world_destroy(classic));
    NEED(!fm08_uefa_finance_owner_claim(&api)); // shared mode lease
    memcpy(raw_state,active,sizeof *raw_state);fresh_state=0;base_events=raw_state->event_sequence;
    NEED(fm08_uefa_financial_world2_begin(world_owner,epoch,&d)&&d.events==1&&!d.credits);
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==1);
    NEED(fm08_uefa_financial_world2_begin(world_owner,epoch,&d)&&!d.events);rows_for(1,eur,&count);before=conversions;
    NEED(fm08_uefa_financial_world2_propose(world_owner,epoch,1,0,fact_hash,eur,count,converted,512)&&conversions==before+36);
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==-1);
    memcpy(copy,converted,(size_t)count*sizeof *copy);
    NEED(fm08_uefa_financial_world2_propose(world_owner,epoch,1,0,fact_hash,eur,count,converted,512)&&conversions==before+36&&!memcmp(copy,converted,(size_t)count*sizeof *copy));
    NEED(!fm08_uefa_financial_world2_export(world_owner,epoch,out,sizeof *out));
    retained=0;NEED(!fm08_uefa_financial_world2_commit(world_owner,epoch,1,0,fact_hash,converted,count,&d)&&!d.events&&!pays);
    fact_hash[0]++;NEED(!fm08_uefa_financial_world2_cancel(world_owner,epoch,fact_hash));fact_hash[0]--;
    NEED(fm08_uefa_financial_world2_cancel(world_owner,epoch,fact_hash));
    NEED(fm08_uefa_financial_world2_export(world_owner,epoch,out,sizeof *out)&&out->finance.event_count==1);
    NEED(fm08_uefa_financial_world2_propose(world_owner,epoch,1,0,fact_hash,eur,count,converted,512));
    raw_state->phase.status.result_calls++;
    NEED(!fm08_uefa_financial_world2_commit(world_owner,epoch,1,0,fact_hash,converted,count,&d));raw_state->phase.status.result_calls--;
    retained=1;NEED(fm08_uefa_financial_world2_commit(world_owner,epoch,1,0,fact_hash,converted,count,&d)&&d.events==1);
    NEED(!fm08_uefa_financial_world2_cancel(world_owner,epoch,fact_hash));
    NEED(fm08_uefa_financial_world2_commit(world_owner,epoch,1,0,fact_hash,converted,count,&d)&&!d.events);
    NEED(fm08_uefa_financial_world2_export(world_owner,epoch,out,sizeof *out));ledger=&out->finance;inside_paid=1;
    block_after=pays+2;target=phase[2];NEED(!fm08_uefa_financial_world2_pay(world_owner,epoch,1,0,&d)&&d.events==2&&d.credits==2);
    NEED(fm08_uefa_financial_world2_export(world_owner,epoch,saved,sizeof *saved)&&saved->finance.event_count==4
        &&saved->whole_event_sequence==base_events+4&&saved->full.retired_events==active->retired_events+4);
    emit_world(argv[3],"owner4-partial.bin",saved);block_after=0;teams[slot(target)][0x40]=0;
    NEED(!fm08_uefa_financial_world2_can_advance(world_owner,epoch));NEED(fm08_uefa_financial_world2_destroy(world_owner));
    world_owner=fm08_uefa_financial_world2_create(&ops,&api,owner_policy);NEED(world_owner!=0);
    NEED(!fm08_uefa_financial_world2_restore(world_owner,saved,sizeof *saved,epoch));
    load_state=1;finish_fail=1;NEED(!fm08_uefa_financial_world2_restore(world_owner,saved,sizeof *saved,epoch)&&prepared==1);
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==-1);
    NEED(raw_state->event_sequence==base_events&&raw_state->retired_events==active->retired_events);
    NEED(!fm08_uefa_financial_world2_export(world_owner,epoch,out,sizeof *out));finish_fail=0;
    NEED(fm08_uefa_financial_world2_retry_finish_load(world_owner,epoch));
    NEED(fm08_uefa_financial_world2_export(world_owner,epoch,out,sizeof *out)&&!memcmp(out,saved,sizeof *out));
    ledger=&out->finance;before=conversions;NEED(fm08_uefa_financial_world2_pay(world_owner,epoch,1,0,&d)&&d.credits==34&&d.events==34&&conversions==before&&pays==36);
    NEED(fm08_uefa_financial_world2_pay(world_owner,epoch,1,0,&d)&&!d.events&&pays==36);
    NEED(fm08_uefa_financial_world2_export(world_owner,epoch,out,sizeof *out)&&out->finance.event_count==38);
    emit_world(argv[3],"owner4-entry-resumed.bin",out);NEED(fm08_uefa_financial_world2_destroy(world_owner));

    // A second, already completed sporting fixture exercises full-year money
    // closure/retention gates. It is not a native next-season gameplay test.
    initial_ids(final);setup(&api);memcpy(raw_state,final,sizeof *raw_state);pays=tv=conversions=0;fresh_state=0;
    ledger=calloc(1,sizeof *ledger);NEED(ledger!=0);NEED(fm08_uefa_finance2_init(ledger,sizeof *ledger));
    NEED(fm08_uefa_finance2_begin(ledger,sizeof *ledger,season,owner_policy,initial,n,phase,&e));
    for(g=0;g<10;++g){int kind=g?1+(g-1)/3:4,cup=g?(g-1)%3:-1;rows_for(g,eur,&count);memset(fact_hash,g+1,32);
        NEED(fm08_uefa_awards2_quote_native(&api,resolve_comp,&epoch,season,kind,cup,eur,count,converted,512));
        NEED(fm08_uefa_finance2_freeze(ledger,sizeof *ledger,season,kind,cup,fact_hash,converted,count,&e));}
    total_frozen=conversions;raw_state->retired_events+=ledger->event_count;raw_state->event_sequence+=ledger->event_count;
    NEED(fm08_uefa_world4_wrap(raw_state,ledger,epoch,out,sizeof *out));
    raw_state->retired_events-=ledger->event_count;raw_state->event_sequence-=ledger->event_count;
    world_owner=fm08_uefa_financial_world2_create(&ops,&api,owner_policy);NEED(world_owner!=0);
    NEED(fm08_uefa_financial_world2_restore(world_owner,out,sizeof *out,epoch));
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==1);
    for(g=0;g<3;++g)stages[g][5][0x20]=1;
    for(g=0;g<10;++g){int kind=g?1+(g-1)/3:4,cup=g?(g-1)%3:-1;inside_paid=kind;
        NEED(fm08_uefa_financial_world2_pay(world_owner,epoch,kind,cup,&d));
        NEED(d.credits==(g?36:0)&&d.events==d.credits);}
    NEED(pays==324&&tv==108&&conversions==total_frozen);NEED(!fm08_uefa_financial_world2_can_advance(world_owner,epoch));
    NEED(fm08_uefa_financial_world2_export(world_owner,epoch,out,sizeof *out)&&out->finance.event_count==335);
    before=conversions;
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==0);
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==0&&conversions==before&&pays==324);
    NEED(fm08_uefa_financial_world2_export(world_owner,epoch,saved,sizeof *saved)&&!memcmp(out,saved,sizeof *out));
    NEED(!fm08_uefa_financial_world2_can_advance(world_owner,epoch)); // query is not a publication ACK
    NEED(fm08_uefa_financial_world2_acknowledge(world_owner,out,sizeof *out,epoch,out->whole_event_sequence));
    NEED(fm08_uefa_financial_world2_can_advance(world_owner,epoch));emit_world(argv[3],"owner4-complete.bin",out);
    NEED(fm08_uefa_financial_world2_destroy(world_owner));free(ledger);ledger=0;
    NEED(fm08_uefa_finance_owner_claim(&api)&&fm08_uefa_finance_owner_release(&api));
    printf("{\"Status\":\"PASS_OWNED_X86_WORLD4_LIFECYCLE_NOT_GAME_OR_NATIVE_TRANSPORT\",\"Checks\":%d,\"PartialBeforeLoad\":2,\"ResumeCredits\":34,\"FullYearCredits\":324,\"TV\":108,\"Events\":335,\"NoReprice\":true,\"BothModesExclusive\":true}\n",checks);
    free(copy);free(converted);free(eur);free(saved);free(out);free(raw_state);free(final);free(active);return 0;
}
