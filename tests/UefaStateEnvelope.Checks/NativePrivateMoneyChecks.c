#define FM08_OWNER_CHECK_MAIN owned_lifecycle_fixture_main
#include "NativeFinancialWorld2Checks.c"
#include "Fm08UefaPrivateMoney.h"

static fm08_uefa_world4_snapshot *transport_frame;
static int scenario,host_commits,host_publications,score_requests,retention_receipts;
static const char *money_evidence_folder;
static void dump_held_control(void)
{
    char path[2048];FILE *file;fm08_uefa_private_money_control *s=&fm08_uefa_private_money;
    NEED(sprintf_s(path,sizeof path,"%s/phase%d-command%u.bin",money_evidence_folder,s->phase,s->command_serial)>0);
    file=fopen(path,"rb");if(file){fclose(file);return;}file=fopen(path,"wb");NEED(file!=NULL);
    NEED(fwrite(s,1,sizeof *s,file)==sizeof *s&&!fclose(file));
}
static int __cdecl money_ready(void *ctx,unsigned int e,unsigned int token,unsigned int date)
{return ctx==&epoch&&e==epoch&&token==338370&&date==0x07D800FA&&raw_state->phase.status.world_epoch==e;}
static int __cdecl money_begin(void *ctx,unsigned int e,fm08_uefa_financial_delta *d)
{return ctx==&epoch&&fm08_uefa_financial_world2_begin(world_owner,e,d);}
static int __cdecl money_capture(void *ctx,unsigned int e,fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{
    if(ctx!=&epoch||bytes!=sizeof *out||!fm08_uefa_financial_world2_export(world_owner,e,transport_frame,sizeof *transport_frame))return 0;
    memcpy(out,&transport_frame->full,sizeof *out);ledger=&transport_frame->finance;return 1;
}
static int __cdecl money_propose(void *ctx,unsigned int e,int kind,int cup,const unsigned char *facts,
    const fm08_uefa_award2 *rows,int count,fm08_uefa_award2 *out,int capacity)
{return ctx==&epoch&&fm08_uefa_financial_world2_propose(world_owner,e,kind,cup,facts,rows,count,out,capacity);}
static int __cdecl money_commit(void *ctx,unsigned int e,int kind,int cup,const unsigned char *facts,
    const fm08_uefa_award2 *rows,int count,fm08_uefa_financial_delta *d)
{return ctx==&epoch&&fm08_uefa_financial_world2_commit(world_owner,e,kind,cup,facts,rows,count,d);}
static int __cdecl money_cancel(void *ctx,unsigned int e,const unsigned char *facts)
{return ctx==&epoch&&fm08_uefa_financial_world2_cancel(world_owner,e,facts);}
static int __cdecl money_pay(void *ctx,unsigned int e,int kind,int cup,fm08_uefa_financial_delta *d)
{inside_paid=kind;return ctx==&epoch&&fm08_uefa_financial_world2_pay(world_owner,e,kind,cup,d);}
static int __cdecl money_retain(void *ctx,unsigned int e)
{
    if(ctx!=&epoch||!fm08_uefa_financial_world2_acknowledge(world_owner,transport_frame,sizeof *transport_frame,e,transport_frame->whole_event_sequence))return 0;
    retention_receipts++;return 1;
}
static int __cdecl money_scores(void *ctx,const fm08_uefa_runtime_full_snapshot *p,int cup,
    fm08_uefa_score_archive *out,unsigned int bytes,fm08_uefa_score_archive_progress *progress)
{
    (void)progress;if(ctx!=&epoch||bytes!=sizeof *out||cup!=0)return 0;
    memset(out,0,sizeof *out);out->abi=1;out->bytes=sizeof *out;out->season=p->phase_season;out->count=1;
    out->records[0].competition_uid=1301394;out->records[0].season=p->phase_season;out->records[0].home_uid=phase[0];
    out->records[0].away_uid=phase[1];out->records[0].native_date=((unsigned int)p->phase_season<<16)|243u;score_requests++;return 1;
}
static void __cdecl host_tick(void *ctx)
{
    fm08_uefa_private_money_control *s=&fm08_uefa_private_money;int count,i;
    NEED(ctx==&epoch&&s->active==1&&s->epoch==epoch);
    dump_held_control();
    if(s->phase==1){
        if(s->command_serial==1){
            rows_for(1,s->rows,&count);s->kind=1;s->cup=0;s->count=count;memcpy(s->facts,fact_hash,32);s->decision=2;
        }else if(s->command_serial==2){
            s->kind=1;s->cup=0;s->count=0;
            if(scenario==2){block_after=2;target=phase[2];}
            s->decision=5;
        }else if(s->command_serial==3){s->kind=3;s->cup=0;s->count=0;s->decision=6;}
        else s->decision=1;
    }else if(s->phase==2){
        for(i=0;i<s->count;++i)NEED(s->rows[i].amount_base==s->rows[i].amount_eur*2&&s->rows[i].paid==0);
        // Host approval is an EXPLICIT test stub, not approved UEFA pricing.
        memset(s->retention_ack,0x41,32);host_commits++;
        if(scenario==1)s->rows[0].amount_base++;s->decision=3;
    }else if(s->phase==3){
        NEED(s->source.event_sequence==transport_frame->whole_event_sequence);
        if(s->result==0)NEED(scenario==2&&s->credits==2&&s->financial_events==2&&pays==2);
        host_publications++;s->decision=4;
    }else if(s->phase==4){NEED(s->scores.count==1&&s->scores.season==season);s->decision=7;}
}
int main(int argc,char **argv)
{
    fm08_uefa_runtime_full_snapshot *active;fm08_uefa_finance_api native;fm08_uefa_financial_world2_ops ops;
    fm08_uefa_private_money_api api;int result;
    NEED(argc==5);money_evidence_folder=argv[3];scenario=!strcmp(argv[4],"tampered")?1:!strcmp(argv[4],"partial")?2:0;
    active=legacy_raw(argv[1]);raw_state=malloc(sizeof *raw_state);transport_frame=malloc(sizeof *transport_frame);NEED(raw_state&&transport_frame);
    initial_ids(active);setup(&native);ops_setup(&ops);ops.facts_retained=fm08_uefa_private_money_facts_retained;
    memset(owner_policy,0x7a,32);memset(fact_hash,0x31,32);pending_from(active);fresh_state=1;
    world_owner=fm08_uefa_financial_world2_create(&ops,&native,owner_policy);NEED(world_owner!=NULL);
    NEED(fm08_uefa_financial_world2_enable(world_owner,epoch));memcpy(raw_state,active,sizeof *raw_state);fresh_state=0;
    memset(&api,0,sizeof api);api.context=&epoch;api.ready=money_ready;api.begin=money_begin;api.capture=money_capture;
    api.propose=money_propose;api.commit=money_commit;api.cancel=money_cancel;api.pay=money_pay;api.retain=money_retain;api.scores=money_scores;api.yield=host_tick;
    fm08_uefa_private_money.enabled=1;result=fm08_uefa_private_money_run_with_api(epoch,338370,0x07D800FA,owner_policy,&api);
    NEED(fm08_uefa_financial_world2_export(world_owner,epoch,transport_frame,sizeof *transport_frame));
    NEED(conversions==36&&host_commits==1);
    if(scenario==0){
        NEED(result==1&&!fm08_uefa_private_money.active&&fm08_uefa_private_money.phase==5);
        NEED(pays==36&&host_publications==2&&retention_receipts==3&&score_requests==1);
        NEED(transport_frame->finance.event_count==38&&transport_frame->finance.years[0].awards[512].paid==1);
    }else if(scenario==1){
        NEED(!result&&fm08_uefa_private_money.phase==-311&&fm08_uefa_private_money.active==1);
        NEED(!pays&&!host_publications&&!transport_frame->finance.years[0].frozen_groups&&transport_frame->finance.event_count==1);
    }else{
        NEED(!result&&fm08_uefa_private_money.phase==-315&&fm08_uefa_private_money.active==1);
        NEED(pays==2&&host_publications==2&&retention_receipts==2&&transport_frame->finance.event_count==4);
        NEED(transport_frame->finance.years[0].awards[512].paid==1&&transport_frame->finance.years[0].awards[513].paid==1
            &&transport_frame->finance.years[0].awards[514].paid==0);
    }
    emit_world(argv[3],"money-control-world4.bin",transport_frame);
    NEED(fm08_uefa_financial_world2_destroy(world_owner));free(transport_frame);free(raw_state);free(active);
    printf("{\"Status\":\"PASS_REAL_NATIVE_FINANCIAL_OWNER_AND_MONEY_PROTOCOL_MOCK_HOST_FX_PAY_NOT_FM\",\"Case\":\"%s\",\"Checks\":%d,\"ReturnedCredits\":%d,\"FXCalls\":%d}\n",argv[4],checks,pays,conversions);return 0;
}
