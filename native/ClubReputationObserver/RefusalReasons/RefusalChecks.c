#include "ReputationObserverReasons.c"
#define main retained_observer_checks_main
#include "../ReputationObserverChecks.c"
#undef main

int main(int argc,char **argv)
{
    fm08_rep_binding b;unsigned i,before;int result=retained_observer_checks_main(argc,argv);
    if(result)return result;
    before=checks;generation=7;load_phase=7;load_active=0;reset_team();
    b.observer=&state;b.packed_date=&date;b.generation=&generation;b.load_phase=&load_phase;b.load_active=&load_active;
    fm08_rep_initialize(&state,generation);fm08_rep_bind(&b,0);
    memset(frame,0,sizeof frame);frame[6]=(uint32_t)team;frame[9]=0xC5EA7B;frame[13]=0x868A81;
    *(uint32_t *)team=0;SetLastError(0x12345678);fm08_rep_observe(frame);
    CHECK(GetLastError()==0x12345678);CHECK(state.refused==1&&state.count==0);
    CHECK(fm08_reputation_refusals.count==1&&fm08_reputation_refusals.samples[0].reason==2);
    CHECK(fm08_reputation_refusals.samples[0].vtable==0&&fm08_reputation_refusals.samples[0].uid==1800400001u);
    reset_team();*(uint32_t *)(team+0x14)=0xFFFFFFFFu;fm08_rep_observe(frame);
    CHECK(fm08_reputation_refusals.samples[1].reason==3&&fm08_reputation_refusals.samples[1].uid==0xFFFFFFFFu);
    reset_team();generation=8;fm08_rep_observe(frame);generation=7;
    CHECK(fm08_reputation_refusals.samples[2].reason==1&&fm08_reputation_refusals.samples[2].generation==8);
    frame[6]=1;fm08_rep_observe(frame);
    CHECK(fm08_reputation_refusals.samples[3].reason==5&&fm08_reputation_refusals.samples[3].team==1);
    CHECK((fm08_reputation_refusals.samples[3].fields&6)==0);
    frame[6]=0;fm08_rep_observe(frame);
    CHECK(fm08_reputation_refusals.samples[4].reason==2&&fm08_reputation_refusals.samples[4].team==0);
    frame[6]=(uint32_t)team;
    /* Tests site4 classification only;not a forced concurrent date change. */
    fm08_reason_increment(&state.refused,frame,refusal_lines[3]);
    CHECK(fm08_reputation_refusals.samples[5].reason==4);
    CHECK(fm08_reputation_refusals.samples[5].stack_words==8&&fm08_reputation_refusals.samples[5].stack[4]==0x868A81);
    CHECK(fm08_reputation_refusals.count==state.refused&&state.lock==0);
    CHECK(fm08_reputation_refusals.reasons[0]==0&&fm08_reputation_refusals.reasons[1]==1&&fm08_reputation_refusals.reasons[2]==2);
    CHECK(fm08_reputation_refusals.reasons[3]==1&&fm08_reputation_refusals.reasons[4]==1&&fm08_reputation_refusals.reasons[5]==1);
    *(uint32_t *)(team+0x14)=0;
    for(i=0;i<FM08_REP_REFUSAL_CAPACITY+1;++i)fm08_rep_observe(frame);
    CHECK(fm08_reputation_refusals.count==135&&fm08_reputation_refusals.overwritten==7&&fm08_reputation_refusals.exhausted==0);
    CHECK(fm08_reputation_refusals.samples[0].sequence==129&&fm08_reputation_refusals.samples[6].sequence==135);
    CHECK(state.refused==135&&state.count==0&&fm08_reputation_refusals.reasons[0]==0);
    printf("{\"status\":\"PASS_OWNED_REFUSAL_REASON_EXTENSION_ORIGINAL_GUARDS_AND_ENTRY_RETAINED\",\"additional_checks\":%u,\"refusal_bytes\":%u,\"sample_bytes\":%u,\"reason_samples\":135}\n",
        checks-before,(unsigned)sizeof(fm08_reputation_refusals),(unsigned)sizeof(fm08_rep_refusal));return 0;
}
