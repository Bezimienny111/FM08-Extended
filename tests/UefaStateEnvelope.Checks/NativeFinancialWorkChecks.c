#define FM08_OWNER_CHECK_MAIN unused_owner_lifecycle_cases
#include "NativeFinancialWorld2Checks.c"

// Actual authenticated pointer-free Q/R state, owned mock lifecycle only.
// Never attaches to FM, changes a fixture file, converts FX or credits a club.
static void read_exact(const char *folder,const char *name,void *buffer,size_t bytes)
{
    char path[2048];FILE *file;
    NEED(sprintf_s(path,sizeof path,"%s/%s",folder,name)>0);
    file=fopen(path,"rb");NEED(file!=NULL);
    NEED(fread(buffer,1,bytes,file)==bytes&&fgetc(file)==EOF&&!fclose(file));
}
int main(int argc,char **argv)
{
    fm08_uefa_runtime_full_snapshot *full;
    fm08_uefa_world4_snapshot *frame,*before,*after;
    fm08_uefa_finance2_state *financial;
    fm08_uefa_financial_world2_ops ops;fm08_uefa_finance_api api;
    fm08_uefa_finance2_year *year;int original_pays,original_fx;
    NEED(argc==2);
    full=malloc(sizeof *full);financial=malloc(sizeof *financial);
    frame=malloc(sizeof *frame);before=malloc(sizeof *before);after=malloc(sizeof *after);
    raw_state=malloc(sizeof *raw_state);NEED(full&&financial&&frame&&before&&after&&raw_state);
    read_exact(argv[1],"full.bin",full,sizeof *full);read_exact(argv[1],"finance.bin",financial,sizeof *financial);
    initial_ids(full);setup(&api);ops_setup(&ops);load_state=1;finish_fail=0;fresh_state=0;
    NEED(financial->year_count>0&&financial->year_count<=301);
    memcpy(owner_policy,financial->years[financial->year_count-1].policy_sha256,32);
    NEED(fm08_uefa_world4_wrap(full,financial,epoch,frame,sizeof *frame));
    world_owner=fm08_uefa_financial_world2_create(&ops,&api,owner_policy);NEED(world_owner!=NULL);
    NEED(fm08_uefa_financial_world2_restore(world_owner,frame,sizeof *frame,epoch));
    NEED(fm08_uefa_financial_world2_export(world_owner,epoch,before,sizeof *before));
    original_pays=pays;original_fx=conversions;
#ifdef FM08_TEST_SMALL_ALLOCATIONS
    // The real selector must work when a fragmented 32-bit process can no
    // longer supply a large contiguous block. All source/owner setup is done.
    test_small_allocations=1;test_large_requests=0;
#endif
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==0);
#ifdef FM08_TEST_SMALL_ALLOCATIONS
    {
        fm08_uefa_financial_delta delta;
        NEED(fm08_uefa_financial_world2_begin(world_owner,epoch,&delta)&&!delta.events&&!delta.credits);
        // The standalone wrapper has exactly the same checks/output contract.
        NEED(fm08_uefa_world4_wrap(full,financial,epoch,after,sizeof *after)&&!memcmp(frame,after,sizeof *after));
        full->phase.status.world_epoch++;
        NEED(!fm08_uefa_world4_wrap(full,financial,epoch,after,sizeof *after)&&!memcmp(frame,after,sizeof *after));
        full->phase.status.world_epoch--;
    }
    NEED(test_large_requests==0);test_small_allocations=0;
#endif
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==0);
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch+1)==-1);
    raw_state->phase.status.world_epoch++;
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==-1);
    raw_state->phase.status.world_epoch--;
    NEED(fm08_uefa_financial_world2_export(world_owner,epoch,after,sizeof *after)&&!memcmp(before,after,sizeof *before));
    NEED(pays==original_pays&&conversions==original_fx);
    NEED(!fm08_uefa_financial_world2_can_advance(world_owner,epoch));
    NEED(fm08_uefa_financial_world2_destroy(world_owner));
    // Explicit negative owned variant: one already frozen entry price has
    // not yet been paid. Correct its matching event counters; never skip it.
    year=&frame->finance.years[frame->finance.year_count-1];
    NEED(year->awards[512].reason==1&&year->awards[512].paid==1);
    year->awards[512].paid=0;--year->event_count;--frame->finance.event_count;
    --frame->finance_event_count;--frame->whole_event_sequence;
    --frame->full.retired_events;--frame->full.event_sequence;
    NEED(fm08_uefa_world4_validate(frame,epoch));
    world_owner=fm08_uefa_financial_world2_create(&ops,&api,owner_policy);NEED(world_owner!=NULL);
    NEED(fm08_uefa_financial_world2_restore(world_owner,frame,sizeof *frame,epoch));
    NEED(fm08_uefa_financial_world2_needs_settlement(world_owner,epoch)==1);
    NEED(pays==original_pays&&conversions==original_fx);
    NEED(fm08_uefa_financial_world2_destroy(world_owner));
    printf("{\"Status\":\"PASS_ACTUAL_CAPTURE_NOOP_AND_UNPAID_RESUME_SELECTOR_NOT_FM\",\"Checks\":%d,\"NoNativeProcess\":true,\"NoFxOrPayments\":true}\n",checks);
    free(raw_state);free(after);free(before);free(frame);free(financial);free(full);return 0;
}
