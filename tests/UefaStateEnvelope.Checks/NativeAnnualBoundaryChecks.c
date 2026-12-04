// Reuse the existing owned factory/load fixture, never install into FM.
#define main existing_host_checks_main
#include "NativeHostChecks.c"
#undef main
#include "Fm08UefaAnnualBoundary.h"
#include <stddef.h>

static fm08_uefa_runtime_full_snapshot boundary_source,boundary_next,boundary_live;
static fm08_uefa_qualifier_metadata boundary_metadata;
static unsigned int boundary_token=338370,boundary_date=0x07D800B4;
static int boundary_case,boundary_yields,boundary_ack_calls,boundary_prepare_calls,boundary_export_calls;
static phase_rng_state boundary_rng={847u,0};
static int boundary_wrong_bound;
static int boundary_initial,boundary_coefficient_calls,boundary_coefficient_mismatch;
static fm08_uefa_coefficient_receipt boundary_first_receipt;
static int boundary_score_calls,boundary_score_mismatch;
static fm08_uefa_score_archive boundary_first_scores;
static int __cdecl boundary_scores(const fm08_uefa_runtime_full_snapshot *score_source,fm08_uefa_score_archive *out,
    unsigned int bytes,fm08_uefa_score_archive_progress *progress)
{
    ++boundary_score_calls;memset(progress,0,sizeof *progress);
    if(boundary_case==63){progress->reason=UEFA_ARCHIVE_MISSING_YEAR;progress->missing_year=score_source->phase_season;return 0;}
    if(boundary_case==64)return -1;
    if(bytes!=sizeof *out||memcmp(score_source,&boundary_source,sizeof *score_source))return -1;
    memset(out,0,sizeof *out);out->abi=1;out->bytes=sizeof *out;out->season=score_source->phase_season;out->count=1;
    out->records[0].competition_uid=1301394;out->records[0].season=out->season;
    out->records[0].home_uid=1001;out->records[0].away_uid=1002;out->records[0].packed_goals=0x0102;
    out->records[0].native_date=boundary_date;
    if(boundary_case==65)++boundary_token;
    if(boundary_case==66)++out->season;
    return 1;
}
static int __cdecl boundary_random(void *context,int bound)
{
    if(bound!=31)++boundary_wrong_bound;
    if(boundary_case==33||boundary_case==34){++boundary_rng.calls;return boundary_case==33?-1:31;}
    return phase_random(context,bound);
}
static unsigned int __cdecl boundary_get_token(void){return boundary_token;}
static unsigned int __cdecl boundary_get_date(void){return boundary_date;}
static int __cdecl boundary_ready(void){return boundary_case!=40;}
static int __cdecl boundary_export(fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{
    ++boundary_export_calls;if(bytes!=sizeof *out||boundary_case==21)return 0;
    memcpy(out,&boundary_live,sizeof *out);return 1;
}
static int __cdecl boundary_ack(const fm08_uefa_qualifying_state *history,unsigned int bytes,unsigned int epoch,unsigned int events)
{
    ++boundary_ack_calls;
    if(bytes!=sizeof *history||memcmp(history,&boundary_source.annual,bytes)
        ||epoch!=boundary_source.phase.status.world_epoch||events!=boundary_source.event_sequence)return 0;
    return boundary_case!=22;
}
static int __cdecl boundary_prepare(const fm08_uefa_qualifying_state *plan,const fm08_uefa_qualifier_metadata *metadata,
    compdraw_rnd_t random,void *context,complg_log_t log)
{
    ++boundary_prepare_calls;
    if(memcmp(plan,&boundary_next.annual,sizeof *plan)||memcmp(metadata,&boundary_metadata,sizeof *metadata)
        ||random!=boundary_random||context!=&boundary_rng||log!=phase_log)return 0;
    if(boundary_case==23)return 0;
    if(boundary_live.annual.abi)boundary_live.retired_events+=1u+fm08_uefa_qualifying_revision(&boundary_live.annual)
        +((boundary_live.annual_flags&2u)?1u:0u)+((boundary_live.annual_flags&1u)?1u:0u);
    memcpy(&boundary_live.annual,plan,sizeof *plan);boundary_live.annual_flags=0;
    ++boundary_live.event_sequence;
    return 1;
}
static int __cdecl boundary_prepare_initial(const fm08_uefa_qualifying_state *plan,const fm08_uefa_qualifier_metadata *metadata,
    int holder,compdraw_rnd_t random,void *context,complg_log_t log)
{
    ++boundary_prepare_calls;
    if(boundary_case==23||memcmp(plan,&boundary_next.annual,sizeof *plan)||memcmp(metadata,&boundary_metadata,sizeof *metadata)
        ||holder!=boundary_next.proposal.teams[0][0].uid||random!=boundary_random||context!=&boundary_rng||log!=phase_log)return 0;
    memcpy(&boundary_live.annual,plan,sizeof *plan);memcpy(&boundary_live.proposal,&boundary_next.proposal,sizeof boundary_live.proposal);
    boundary_live.annual_flags=4;boundary_live.event_sequence=1;return 1;
}
static int __cdecl boundary_coefficient_init(const fm08_uefa_coefficient_request *rows,int count,int year,
    fm08_uefa_coefficient_receipt *out,unsigned int bytes)
{
    int i,j;++boundary_coefficient_calls;
    if(boundary_case==54)return 0;
    if(boundary_case==55)return -1;
    if(bytes!=sizeof *out)return 0;
    memset(out,0,sizeof *out);out->abi=1;out->bytes=sizeof *out;out->season=year;out->count=count;
    for(i=0;i<count;++i){out->rows[i].uid=rows[i].uid;out->rows[i].nation=out->rows[i].constructor_nation=rows[i].nation;
        out->rows[i].native_float_bits=0x3F800000;out->rows[i].coefficient_milli=1000;out->rows[i].history_count=5;out->rows[i].flags=7;
        for(j=0;j<5;++j)out->rows[i].recent_milli[j]=1000;}
    if(boundary_case==56)++boundary_token;
    if(boundary_case==57)++out->season;
    if(boundary_case==58)++out->rows[0].uid;
    return 1;
}
static void __cdecl boundary_yield(void)
{
    fm08_uefa_annual_boundary_state *s=&fm08_uefa_annual_boundary_control;
    ++boundary_yields;
    if(boundary_case==1)return; // timeout: never implicitly authorize
    if(boundary_case>=62&&boundary_case<=69&&boundary_yields<=2){
        if(boundary_yields==2){memcpy(&boundary_first_scores,&s->history,sizeof boundary_first_scores);
            if(boundary_first_scores.abi!=1||boundary_first_scores.count!=1
                ||boundary_first_scores.records[0].packed_goals!=0x0102)++boundary_score_mismatch;}
        InterlockedExchange(&s->decision,5);return;
    }
    if(boundary_case==62&&boundary_yields==3&&memcmp(&boundary_first_scores,&s->history,sizeof boundary_first_scores))++boundary_score_mismatch;
    if(boundary_case>=51&&boundary_case<=61&&boundary_yields<=2){
        fm08_uefa_boundary_coefficient_request request;int i;
        if(boundary_yields>1){
            const fm08_uefa_coefficient_receipt *response=(const fm08_uefa_coefficient_receipt *)&s->history;
            if(response->abi!=1||response->bytes!=sizeof *response||response->count!=3||response->rows[0].flags!=7)++boundary_coefficient_mismatch;
            if(boundary_yields==2)memcpy(&boundary_first_receipt,response,sizeof *response);
        }
        memset(&request,0,sizeof request);request.abi=1;request.count=3;request.season=s->target_year;request.bytes=16+3*12;
        for(i=0;i<3;++i){request.rows[i].uid=boundary_metadata.clubs[i].uid;request.rows[i].nation=boundary_metadata.clubs[i].nation;
            request.rows[i].missing_at_allocation=1;}
        if(boundary_case==52&&boundary_yields==2)request.rows[0].missing_at_allocation=0;
        if(boundary_case==53)request.rows[1].uid=request.rows[0].uid;
        if(boundary_case==59)request.bytes++;
        memcpy(&s->history,&request,request.bytes);InterlockedExchange(&s->decision,4);return;
    }
    if(boundary_case>=51&&boundary_case<=61&&boundary_yields==3){
        if(memcmp(&boundary_first_receipt,&s->history,sizeof boundary_first_receipt))++boundary_coefficient_mismatch;
    }
    if(boundary_case>=28&&boundary_case<=39){
        if(boundary_yields<=2&&boundary_case!=38){
            s->sample_count=boundary_case==39?8192:7;
            if(boundary_case==29&&boundary_yields==2)++s->sample_count;
            if(boundary_case==30)s->sample_count=8193;
            if(boundary_case==31)s->sample_count=0;
            if(boundary_case==32)s->sample_count=-1;
            if(boundary_case==35&&boundary_yields==2)++s->samples[0];
            if(boundary_case==36&&boundary_yields==2)++s->sample_serial;
            if(boundary_case==37)++boundary_token;
            InterlockedExchange(&s->decision,2);return;
        }
        if(boundary_case==38)s->sample_count=7;
    }
    memcpy(&s->plan,&boundary_next.annual,sizeof s->plan);
    memcpy(&s->metadata,&boundary_metadata,sizeof s->metadata);
    if(boundary_initial)s->initial_cl_holder_uid=boundary_next.proposal.teams[0][0].uid;
    memset(&s->history,0,sizeof s->history);
    if(boundary_source.annual.abi)memcpy(&s->history,&boundary_source.annual,sizeof s->history);
    switch(boundary_case){
        case 2:InterlockedExchange(&s->decision,-1);return;
        case 3:++s->generation;break;
        case 4:++s->epoch;break;
        case 5:++s->events;break;
        case 6:++s->world_token;break;
        case 7:++s->date;break;
        case 8:++s->source_year;break;
        case 9:++s->target_year;break;
        case 10:++s->receiver_uid;break;
        case 11:++s->captured.event_sequence;break;
        case 12:++boundary_token;break;
        case 13:++boundary_date;break;
        case 14:++boundary_live.event_sequence;break;
        case 15:++s->plan.season;break;
        case 16:++s->plan.direct[0][0];break;
        case 17:++s->metadata.clubs[s->metadata.count].uid;break;
        case 18:++s->history.winners[0][0];break;
        case 19:s->plan.revision=1;break;
        case 20:s->initial_cl_holder_uid=1;break;
        case 24:s->enabled=0;break;
        case 25:s->active=0;break;
        case 26:s->phase=2;break;
        case 27:s->result=1;break;
        case 41:s->abi=s->abi==1?2u:1u;break;
        case 42:s->initial_cl_holder_uid=0;break;
        case 43:s->initial_cl_holder_uid=-1;break;
    }
    InterlockedExchange(&s->decision,1);
}
static fm08_uefa_annual_boundary_api boundary_api={boundary_get_token,boundary_get_date,boundary_yield,
    boundary_export,boundary_ack,boundary_prepare,boundary_random,&boundary_rng,phase_log,boundary_ready,
    boundary_prepare_initial,boundary_coefficient_init,boundary_scores};
static int boundary_read(const char *path,void *output,unsigned int bytes)
{
    FILE *file=fopen(path,"rb");
    return file&&fread(output,bytes,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0;
}
static void boundary_reset(int which)
{
    fm08_uefa_annual_boundary_state *s=&fm08_uefa_annual_boundary_control;
    memset(s,0,sizeof *s);s->abi=1;s->bytes=sizeof *s;s->enabled=1;
    boundary_case=which;boundary_yields=boundary_ack_calls=boundary_prepare_calls=boundary_export_calls=0;
    boundary_token=338370;boundary_date=0x07D800B4;
    boundary_rng.calls=0;boundary_rng.value=847u;boundary_wrong_bound=0;
    boundary_coefficient_calls=boundary_coefficient_mismatch=0;
    boundary_score_calls=boundary_score_mismatch=0;
    memcpy(&boundary_live,&boundary_source,sizeof boundary_live);
}
static int boundary_mock_checks(void)
{
    int c,result;
    volatile unsigned int transport_bytes=sizeof(fm08_uefa_annual_boundary_state);
    CHECK(transport_bytes==140964&&offsetof(fm08_uefa_annual_boundary_state,captured)==64
        &&offsetof(fm08_uefa_annual_boundary_state,history)==64436
        &&offsetof(fm08_uefa_annual_boundary_state,plan)==90400
        &&offsetof(fm08_uefa_annual_boundary_state,metadata)==116364
        &&offsetof(fm08_uefa_annual_boundary_state,sample_count)==132764
        &&offsetof(fm08_uefa_annual_boundary_state,sample_serial)==132768
        &&offsetof(fm08_uefa_annual_boundary_state,samples)==132772,"annual command ABI is separate fixed140964 with64-byte header and dedicated factor batch");
    for(c=1;c<=27;++c){
        boundary_reset(c);result=fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api);
        CHECK(result<0&&fm08_uefa_annual_boundary_control.phase==result
            &&fm08_uefa_annual_boundary_control.result==result,"invalid/stale/denied command refuses reset with readable failure");
        if(c==22)CHECK(boundary_ack_calls==1&&!boundary_prepare_calls,"rejected history receipt stops before prepare");
        else if(c==23)CHECK(boundary_ack_calls==1&&boundary_prepare_calls==1,"prepare refusal preserves old annual after accepted lifecycle-local receipt");
        else CHECK(!boundary_ack_calls&&!boundary_prepare_calls,"all detached validation and denied/pending/stale guards run before ACK or prepare");
        if(c==1)CHECK(boundary_yields==3000&&result==FM08_UEFA_ANNUAL_TIMEOUT,"bounded mock yield times out without native Sleep or consent");
        if(c!=14)CHECK(!memcmp(&boundary_live,&boundary_source,sizeof boundary_live),"failure cannot partially overwrite the old native frame");
        if(c!=25)CHECK(fm08_uefa_annual_boundary_begin_with_api(1301396,&boundary_source,&boundary_api)<0,
            "failed boundary remains closed to a second cup reset");
    }
    boundary_reset(0);
    CHECK(fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api)==1
        &&boundary_ack_calls==1&&boundary_prepare_calls==1&&boundary_yields==1,"exact detached next annual commits only after owner decision and retained history ACK");
    CHECK(!memcmp(&fm08_uefa_annual_boundary_control.captured,&boundary_source,sizeof boundary_source)
        &&!boundary_rng.calls,"captured completed frame remains immutable and handshake consumes no RNG");
    CHECK(fm08_uefa_annual_boundary_begin_with_api(1301396,&boundary_live,&boundary_api)==2
        &&fm08_uefa_annual_boundary_begin_with_api(99000001,&boundary_live,&boundary_api)==2
        &&boundary_yields==1&&boundary_ack_calls==1&&boundary_prepare_calls==1,"other two cups reuse prepared annual without a new owner request or RNG");
    boundary_reset(0);boundary_live.phase.status.completed_stages[2]=31;
    CHECK(fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_live,&boundary_api)==FM08_UEFA_ANNUAL_BAD_SOURCE
        &&!boundary_yields&&!boundary_ack_calls&&!boundary_prepare_calls,"missing third final stops before owner request");
    boundary_reset(0);boundary_live.phase.knockout[2].completed=22;
    CHECK(fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_live,&boundary_api)==FM08_UEFA_ANNUAL_BAD_SOURCE,
        "all23 native knockout winners are required for every cup");
    boundary_reset(0);boundary_live.phase.status.world_mode=1;
    CHECK(fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_live,&boundary_api)==FM08_UEFA_ANNUAL_BAD_SOURCE,"helper requires caller-filtered ready modern world");
    boundary_reset(40);
    CHECK(fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api)==FM08_UEFA_ANNUAL_BAD_SOURCE
        &&!boundary_yields&&!boundary_rng.calls,"paused archive world cannot request owner work or fallback RNG");
    boundary_reset(0);
    CHECK(fm08_uefa_annual_boundary_begin_with_api(1301395,&boundary_source,&boundary_api)==FM08_UEFA_ANNUAL_BAD_ARGUMENT
        &&!boundary_export_calls,"foreign competition cannot create an annual request");
    for(c=28;c<=39;++c){
        boundary_reset(c);result=fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api);
        CHECK(!boundary_wrong_bound,"dedicated fallback samples use only trusted native RNG bound31");
        if(c==28||c==39){
            int wanted=c==39?8192:7,i;
            CHECK(result==1&&boundary_rng.calls==wanted&&boundary_yields==3
                &&fm08_uefa_annual_boundary_control.sample_count==wanted
                &&fm08_uefa_annual_boundary_control.sample_serial==(long)fm08_uefa_annual_boundary_control.generation,
                "identical repeated factor request reuses one complete cached batch before plan commit");
            for(i=0;i<wanted;++i)CHECK(fm08_uefa_annual_boundary_control.samples[i]<=30,"cached native factor is within0..30");
        }else {
            CHECK(result<0&&!boundary_ack_calls&&!boundary_prepare_calls
                &&!memcmp(&boundary_live,&boundary_source,sizeof boundary_live),"invalid factor request cannot acknowledge or overwrite annual book");
            if(c==29||c==35||c==36)CHECK(boundary_rng.calls==7,"changed count/sample/serial after first batch cannot consume RNG again");
            else if(c==33||c==34)CHECK(boundary_rng.calls==1&&!fm08_uefa_annual_boundary_control.sample_serial,"invalid native RNG refuses immediately without publishing a completed batch");
            else CHECK(!boundary_rng.calls,"bad bound count or stale world refuses before RNG");
        }
    }
    boundary_source.annual_flags=7;boundary_reset(0);
    CHECK(fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api)==FM08_UEFA_ANNUAL_BAD_SOURCE,
        "ABI1 annual command cannot silently accept active provenance7");
    boundary_reset(0);fm08_uefa_annual_boundary_control.abi=2;
    CHECK(fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api)==1&&boundary_ack_calls==1,
        "explicit ABI2 annual command retains completed provenance7 before next-year preparation");
    boundary_reset(0);fm08_uefa_annual_boundary_control.abi=2;fm08_uefa_annual_boundary_control.phase=2;
    fm08_uefa_annual_boundary_control.result=1;fm08_uefa_annual_boundary_control.decision=3;
    fm08_uefa_annual_boundary_control.initial_cl_holder_uid=1234;
    CHECK(fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api)==1
        &&!fm08_uefa_annual_boundary_control.initial_cl_holder_uid,"known retained initial command holder clears before publishing new ordinary annual generation");
    boundary_source.annual_flags=3;
    boundary_source.retired_events+=237;boundary_source.event_sequence+=237;
    boundary_reset(0);fm08_uefa_annual_boundary_control.abi=2;
    CHECK(fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api)==1
        &&fm08_uefa_annual_boundary_control.events==boundary_source.event_sequence
        &&boundary_live.event_sequence==boundary_source.event_sequence+1,
        "aggregate financial source watermark passes through control once; preparing annual adds only one sporting event");
    boundary_source.retired_events-=237;boundary_source.event_sequence-=237;
    for(c=62;c<=68;++c){
        boundary_reset(c);fm08_uefa_annual_boundary_control.abi=c==68?1:2;
        if(c==67)boundary_api.collect_scores=NULL;
        result=fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api);
        boundary_api.collect_scores=boundary_scores;
        if(c==62)CHECK(result==1&&boundary_score_calls==1&&!boundary_score_mismatch&&boundary_yields==3
            &&!boundary_rng.calls&&boundary_ack_calls==1&&boundary_prepare_calls==1,
            "closed archive command5 repeats exact cached50416 bytes without new reads/RNG before real plan rewrite/commit");
        else CHECK(result<0&&!boundary_ack_calls&&!boundary_prepare_calls&&!boundary_rng.calls
            &&boundary_score_calls<=(c==67||c==68?0:1),
            "missing year/invalid archive/stale source/bad response/missing API/legacy ABI refuses before reset or RNG");
    }
    return 0;
}
static int boundary_initial_mock_checks(void)
{
    int c,result;
    CHECK(boundary_source.annual_flags==4&&!boundary_source.annual.abi&&!boundary_source.event_sequence
        &&boundary_next.annual.season==boundary_source.phase_season,"initial fixtures are actual C32 pending/prepared same-year frames");
    boundary_reset(0);
    CHECK(fm08_uefa_annual_boundary_begin_initial_with_api(1301394,&boundary_source,&boundary_api)==FM08_UEFA_ANNUAL_BAD_ARGUMENT,
        "default ABI1 rejects initial command before native export or RNG");
    boundary_reset(69);fm08_uefa_annual_boundary_control.abi=2;
    CHECK(fm08_uefa_annual_boundary_begin_initial_with_api(1301394,&boundary_source,&boundary_api)==FM08_UEFA_ANNUAL_BAD_SCORE_REQUEST
        &&!boundary_score_calls&&!boundary_prepare_calls&&!boundary_rng.calls,
        "initial mode cannot request a fictional prior score archive");
    for(c=1;c<=27;++c){
        if(c==22)continue; // initial has no previous annual ACK to refuse
        boundary_reset(c);fm08_uefa_annual_boundary_control.abi=2;
        result=fm08_uefa_annual_boundary_begin_initial_with_api(1301394,&boundary_source,&boundary_api);
        CHECK(result<0&&fm08_uefa_annual_boundary_control.phase==result&&!boundary_ack_calls,
            "initial stale/denied/timeout/bad detached fields fail closed without old-finals ACK");
        CHECK(boundary_prepare_calls==(c==23?1:0),"initial detached checks precede prepare callback");
    }
    for(c=40;c<=43;++c){
        boundary_reset(c);fm08_uefa_annual_boundary_control.abi=2;
        CHECK(fm08_uefa_annual_boundary_begin_initial_with_api(1301394,&boundary_source,&boundary_api)<0
            &&!boundary_ack_calls&&!boundary_prepare_calls&&!boundary_rng.calls,
            "loaded/notready attestation, changedABI or missing/negative explicit initial holder refuses before work");
    }
    boundary_reset(0);fm08_uefa_annual_boundary_control.abi=2;boundary_live.phase.status.completed_stages[2]=63;
    CHECK(fm08_uefa_annual_boundary_begin_initial_with_api(1301394,&boundary_live,&boundary_api)==FM08_UEFA_ANNUAL_BAD_SOURCE
        &&!boundary_yields,"initial source cannot fabricate a previous completed phase");
    boundary_reset(0);fm08_uefa_annual_boundary_control.abi=2;
    CHECK(fm08_uefa_annual_boundary_begin_initial_with_api(1301394,&boundary_source,&boundary_api)==1
        &&!boundary_ack_calls&&boundary_prepare_calls==1&&!boundary_rng.calls
        &&fm08_uefa_annual_boundary_control.source_year==fm08_uefa_annual_boundary_control.target_year,
        "initial held owner commits same-year plan/explicit titleholder with zero fake old finals/RNG");
    CHECK(fm08_uefa_annual_boundary_begin_initial_with_api(1301396,&boundary_live,&boundary_api)==2
        &&fm08_uefa_annual_boundary_begin_initial_with_api(99000001,&boundary_live,&boundary_api)==2
        &&boundary_prepare_calls==1&&boundary_yields==1,"other initial cup selectors reuse same-year prepared plan without request");
    boundary_reset(28);fm08_uefa_annual_boundary_control.abi=2;
    CHECK(fm08_uefa_annual_boundary_begin_initial_with_api(1301394,&boundary_source,&boundary_api)==1
        &&boundary_rng.calls==7&&boundary_yields==3&&!boundary_ack_calls,"initial domestic fallback uses one cached native bound31 batch");
    for(c=51;c<=60;++c){
        boundary_reset(c);fm08_uefa_annual_boundary_control.abi=2;
        if(c==60)boundary_api.initialize_selected=NULL;
        result=fm08_uefa_annual_boundary_begin_initial_with_api(1301394,&boundary_source,&boundary_api);
        boundary_api.initialize_selected=boundary_coefficient_init;
        if(c==51)CHECK(result==1&&boundary_coefficient_calls==1&&!boundary_coefficient_mismatch&&boundary_yields==3
            &&!boundary_rng.calls&&!boundary_ack_calls,"identical coefficient request returns frozen byte-exact receipt including CreatedThisAttempt without rerunning native getter");
        else CHECK(result<0&&!boundary_ack_calls&&!boundary_prepare_calls
            &&boundary_coefficient_calls<=1,"coefficient changed cohort/bad header/refusal/negative native result/stale source fails closed before initial plan");
    }
    return 0;
}
static int boundary_initial_runtime_checks(const char *output)
{
    static const int uids[4]={1301394,1301396,1301398,99000001},expected_kinds[4]={21,22,4,22};
    fm08_uefa_runtime_config input;group g;int i,result;
    byte initial_before[sizeof canonical_objects],initial_expected[sizeof canonical_objects];
    reset(&g,0);allow_annual_teams=1;
    for(i=0;i<512;++i)*(int *)(team_objects[i]+0x14)=1001+i;
    memset(&input,0,sizeof input);input.abi=4;input.factory.abi=1;
    input.factory.allocate=fake_alloc;input.factory.release_unconstructed=fake_release;input.factory.construct=fake_ctor;
    input.factory.base_vtable=object_vt;input.database=(void *)0x123400;input.team_lookup=fake_lookup;
    input.competition_lookup=fake_comp_lookup;marker_vt[4]=(void *)fake_marker_uid;
    input.stage_index=fake_stage;input.original_collector=fake_original;input.original_completion=fake_completed;
    input.league_vtable=live_league_vt;input.cup_vtable=live_cup_vt;input.discipline=fake_discipline;input.original_result=fake_result;
    memcpy(input.slot_uids,boundary_source.phase.slot_uids,sizeof input.slot_uids);
    memcpy(input.phase_seed,boundary_source.phase.phase_seed,sizeof input.phase_seed);
    memcpy(input.bracket_decisions,boundary_source.phase.bracket_decisions,sizeof input.bracket_decisions);
    CHECK(fm08_uefa_runtime_configure(&input)&&fm08_uefa_runtime_enable_initial_qualifying(),"fresh private runtime selects initial mode before setup");
    fm08_uefa_runtime_setup(&g);
    for(i=0;i<4;++i){
        *(unsigned short *)(objects[i]+0xD8)=0;
        memset(canonical_objects[i],0,sizeof canonical_objects[i]);*(void ***)canonical_objects[i]=object_vt;
        *(int *)(canonical_objects[i]+0x14)=uids[i];canonical_objects[i][0xE9]=(byte)expected_kinds[i];
        *(unsigned short *)(canonical_objects[i]+0xD8)=(unsigned short)(i==3?0:2007);
    }
    canonical_enabled=1;
    CHECK(!fm08_uefa_runtime_export_full(&boundary_live,sizeof boundary_live)
        &&fm08_uefa_runtime_stage_ready(canonical_objects[0],0)==0,
        "initial preallocation gate blocks phase0 while factorytemplate years remain zero");
    CHECK(fm08_uefa_runtime_bind_initial_cups()==0&&!fm08_uefa_runtime_export_full(&boundary_live,sizeof boundary_live),
        "first two ready canonical years cannot partially adopt missing third cup");
    *(void ***)canonical_objects[3]=marker_vt;
    CHECK(fm08_uefa_runtime_bind_initial_cups()==0&&!fm08_uefa_runtime_export_full(&boundary_live,sizeof boundary_live),
        "third plain DB marker honestly defers until ACTUAL_COMP registration instead of holding first cup");
    *(void ***)canonical_objects[3]=object_vt;
    *(unsigned short *)(canonical_objects[3]+0xD8)=2008;
    CHECK(fm08_uefa_runtime_bind_initial_cups()==-1&&!fm08_uefa_runtime_export_full(&boundary_live,sizeof boundary_live),
        "mismatched third native year refuses without replacing template bindings");
    *(unsigned short *)(canonical_objects[3]+0xD8)=2007;
    CHECK(fm08_uefa_runtime_bind_initial_cups()==1&&fm08_uefa_runtime_export_full(&boundary_source,sizeof boundary_source)
        &&boundary_source.phase_season==2007&&boundary_source.annual_flags==4&&!boundary_source.event_sequence,
        "all canonical identities and common actual year bind atomically before initial owner source export");
    for(i=0;i<4;++i){
        static const byte window[4]={6,0,5,1};
        memcpy(canonical_objects[i]+0xC8,window,4);canonical_objects[i][0xE5]=1;
        *(unsigned short *)(canonical_objects[i]+0xE6)=2000;
    }
    memcpy(initial_before,canonical_objects,sizeof initial_before);
    CHECK(fm08_uefa_runtime_select_initial_season(0x07D70000u,0x07D700C1u)==1
        &&!memcmp(initial_before,canonical_objects,sizeof initial_before),
        "January simulation clock with chosen July13 entry preserves all original2007 cup bytes");
    CHECK(fm08_uefa_runtime_select_initial_season(0x07D600D4u,0x07D700C1u)==1
        &&!memcmp(initial_before,canonical_objects,sizeof initial_before),
        "observed August1 2006 construction clock with chosen July2007 entry retains2007 without history rotation");
    CHECK(fm08_uefa_runtime_select_initial_season(0x07D70000u,0x07D700B5u)==1
        &&!memcmp(initial_before,canonical_objects,sizeof initial_before),
        "chosen July1 boundary remains2007 even while clock is January");
    CHECK(fm08_uefa_runtime_select_initial_season(0x07D600D4u,0x07D7009Du)==1
        &&!memcmp(initial_before,canonical_objects,sizeof initial_before),
        "native EUR update day157 June7 starts reviewed2007 cohort without replaying previous year");
    CHECK(fm08_uefa_runtime_select_initial_season(0x07D600D4u,0x07D700AEu)==1
        &&fm08_uefa_runtime_select_initial_season(0x07D600D4u,0x07D700B4u)==1
        &&!memcmp(initial_before,canonical_objects,sizeof initial_before),
        "June24 and observed June30 summer entries retain2007 and cannot spend a pre-career annual fallback");
    CHECK(fm08_uefa_runtime_select_initial_season(0x07D70020u,0x07D7001Fu)==-1
        &&fm08_uefa_runtime_select_initial_season(0x07D70000u,0x07D7016Du)==-1
        &&fm08_uefa_runtime_select_initial_season(0x07D70000u,0x07D80000u)==-1
        &&fm08_uefa_runtime_select_initial_season(0x07D50000u,0x07D70000u)==-1
        &&fm08_uefa_runtime_select_initial_season(0x07D6016Du,0x07D70000u)==-1
        &&!memcmp(initial_before,canonical_objects,sizeof initial_before),
        "time after entry, invalid day and unsupported initial bundle year refuse without mutation");
    canonical_objects[3][0xD4]=1;memcpy(initial_expected,canonical_objects,sizeof initial_expected);
    CHECK(fm08_uefa_runtime_select_initial_season(0x07D70000u,0x07D7001Fu)==-1
        &&!memcmp(initial_expected,canonical_objects,sizeof initial_expected),
        "third cup with existing stages refuses before changing either first cup");
    canonical_objects[3][0xD4]=0;canonical_objects[3][0xC8]=5;
    memcpy(initial_expected,canonical_objects,sizeof initial_expected);
    CHECK(fm08_uefa_runtime_select_initial_season(0x07D70000u,0x07D7001Fu)==-1
        &&!memcmp(initial_expected,canonical_objects,sizeof initial_expected),
        "unexpected native season window refuses atomically");
    canonical_objects[3][0xC8]=6;
    memcpy(initial_expected,canonical_objects,sizeof initial_expected);
    for(i=0;i<4;++i)if(i!=2)*(unsigned short *)(initial_expected+i*sizeof canonical_objects[0]+0xD8)=2006;
    CHECK(fm08_uefa_runtime_select_initial_season(0x07D600D4u,0x07D70000u)==2
        &&!memcmp(initial_expected,canonical_objects,sizeof initial_expected)
        &&fm08_uefa_runtime_export_full(&boundary_live,sizeof boundary_live)&&boundary_live.phase_season==2006,
        "actual FM August1 2006 clock and January1 2007 entry change only three D8 words, retaining inert Intertoto, fixture epoch and native objects");
    CHECK(fm08_uefa_runtime_select_initial_season(0x07D70000u,0x07D7001Fu)==1
        &&!memcmp(initial_expected,canonical_objects,sizeof initial_expected),
        "February entry uses same2006 season and repeated initial preflight is idempotent");
    for(i=0;i<4;++i)*(unsigned short *)(canonical_objects[i]+0xD8)=2007;
    CHECK(fm08_uefa_runtime_select_initial_season(0x07D70000u,0x07D7009Cu)==2,
        "June6 before native EUR day157 remains previous2006/07");
    for(i=0;i<4;++i)*(unsigned short *)(canonical_objects[i]+0xD8)=2007;
    CHECK(fm08_uefa_runtime_export_full(&boundary_source,sizeof boundary_source)&&boundary_source.phase_season==2007,
        "owned fixture reset restores July baseline without consuming an initial owner or RNG");
    boundary_reset(28);fm08_uefa_annual_boundary_control.abi=2;
    boundary_api.export_full=fm08_uefa_runtime_export_full;boundary_api.ready=fm08_uefa_runtime_ready;
    boundary_api.prepare_initial=fm08_uefa_runtime_prepare_initial_qualifying;boundary_api.acknowledge=NULL;boundary_api.prepare=NULL;
    result=fm08_uefa_annual_boundary_begin_initial_with_api(1301394,&boundary_source,&boundary_api);
    CHECK(result==1&&boundary_rng.calls==7&&!boundary_ack_calls
        &&fm08_uefa_runtime_export_full(&boundary_live,sizeof boundary_live)&&boundary_live.annual_flags==4
        &&boundary_live.event_sequence==1&&boundary_live.proposal.teams[0][0].uid==boundary_next.proposal.teams[0][0].uid,
        "actual Runtime initial prepare callback consumes only cached factors, stores explicit holder and no fake old finals");
    CHECK(fm08_uefa_annual_boundary_begin_initial_with_api(1301396,&boundary_live,&boundary_api)==2
        &&boundary_rng.calls==7&&boundary_yields==3,"actual second cup reuses initial prepared book without RNG or new request");
    CHECK(write_full_image(output,"boundary-initial-prepared.bin",&boundary_live),"retain actual x86 initial boundary output");
    memcpy(initial_before,canonical_objects,sizeof initial_before);
    CHECK(!fm08_uefa_runtime_select_initial_season(0x07D70000u,0x07D70000u)
        &&!memcmp(initial_before,canonical_objects,sizeof initial_before),
        "prepared qualifying world cannot be reclassified as an early fresh career");
    return 0;
}
int main(int argc,char **argv)
{
    int result,fallback;fm08_uefa_runtime_full_snapshot actual;char path[2048];
    if(argc!=7){puts("usage: checks mock|runtime first-or-closed.bin next-prepared.bin metadata.bin output-folder first|next");return 2;}
    CHECK(boundary_read(argv[2],&boundary_source,sizeof boundary_source)
        &&boundary_read(argv[3],&boundary_next,sizeof boundary_next)
        &&boundary_read(argv[4],&boundary_metadata,sizeof boundary_metadata),"read exact retained native full frames and frozen metadata");
    CHECK(fm08_uefa_qualifier_metadata_valid(&boundary_next.annual,&boundary_metadata),"retained metadata authenticates the next annual allocation");
    boundary_initial=!strncmp(argv[1],"initial-",8);
    if(!strcmp(argv[1],"initial-mock")){if(boundary_initial_mock_checks())return 1;}
    else if(!strcmp(argv[1],"initial-runtime")){if(boundary_initial_runtime_checks(argv[5]))return 1;}
    else if(!strcmp(argv[1],"mock")){if(boundary_mock_checks())return 1;}
    else {
        CHECK(!runtime_checks("restore-full",argv[2],argv[5],NULL,NULL,NULL,NULL),"reuse native owned factory and full load lifecycle for the completed source world");
        // The restored fixture database initially contains only the old image's
        // clubs. Add the NEW confirmed cohort to this owned database, as a real
        // next-year database lookup must resolve them before prepare can commit.
        {int node,t,k,empty,uid;
            for(node=0;node<22;++node)for(t=0;t<128;++t){
                uid=boundary_next.annual.direct[node][t];if(!uid)continue;empty=-1;
                for(k=0;k<512;++k){int present=*(int *)(team_objects[k]+0x14);
                    if(present==uid)break;if(!present&&empty<0)empty=k;}
                if(k==512){CHECK(empty>=0,"new owned cohort fits the existing bounded TEAM database");*(int *)(team_objects[empty]+0x14)=uid;}
            }
        }
        CHECK(fm08_uefa_runtime_export_full(&boundary_source,sizeof boundary_source),"capture actual current reconstructed source epoch");
        boundary_reset(0);boundary_api.export_full=fm08_uefa_runtime_export_full;
        boundary_api.acknowledge=fm08_uefa_runtime_acknowledge_qualifying;
        boundary_api.prepare=fm08_uefa_runtime_prepare_seeded_qualifying;
        boundary_api.ready=fm08_uefa_runtime_ready;
        // Native prepare itself still owns TEAM pointer validation; refusal
        // after a valid retained receipt must preserve the complete old book.
        missing_uid=boundary_next.annual.direct[0][0];
        CHECK(fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api)==FM08_UEFA_ANNUAL_PREPARE_REFUSED
            &&fm08_uefa_runtime_export_full(&actual,sizeof actual)&&!memcmp(&actual,&boundary_source,sizeof actual)
            &&fm08_uefa_annual_boundary_control.active==1,"actual missing TEAM refuses before replacing annual and preserves exact completed old frame");
        missing_uid=0;boundary_reset(0);
        fallback=!strcmp(argv[1],"runtime-fallback");if(fallback)boundary_case=28;
        result=fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api);
        if(result!=1)printf("BOUNDARY_RESULT=%d phase=%ld yields=%d source_year=%d annual=%u/%d setup=%d epoch=%u events=%u\n",
            result,fm08_uefa_annual_boundary_control.phase,boundary_yields,boundary_source.phase_season,
            boundary_source.annual.abi,boundary_source.annual.season,boundary_source.phase.status.setup_status,
            boundary_source.phase.status.world_epoch,boundary_source.event_sequence);
        CHECK(result==1&&boundary_yields==(fallback?3:1)&&boundary_rng.calls==(fallback?7:0),"actual seeded runtime accepts boundary after immutable capture, optional cached native factors and detached owner response");
        CHECK(fm08_uefa_runtime_export_full(&actual,sizeof actual)&&actual.annual.season==boundary_source.phase_season+1
            &&!actual.annual_flags&&!memcmp(&actual.annual,&boundary_next.annual,sizeof actual.annual)
            &&!memcmp(&actual.phase,&boundary_source.phase,sizeof actual.phase),"actual prepared export preserves all completed old phase data and installs exact new annual");
        CHECK(actual.event_sequence==boundary_source.event_sequence+1,"annual handoff advances continuous whole-world watermark once");
        CHECK(fm08_uefa_annual_boundary_begin_with_api(1301396,&actual,&boundary_api)==2
            &&fm08_uefa_annual_boundary_begin_with_api(99000001,&actual,&boundary_api)==2
            &&boundary_yields==(fallback?3:1)&&boundary_rng.calls==(fallback?7:0),"remaining actual cup resets reuse the prepared state without request or draw");
        snprintf(path,sizeof path,"%s/boundary-prepared.bin",argv[5]);
        {FILE *file=fopen(path,"wb");CHECK(file&&fwrite(&actual,sizeof actual,1,file)==1&&fclose(file)==0,"retain actual x86 prepared full frame");}
        CHECK((!strcmp(argv[6],"first")&&!boundary_source.annual.abi)||(!strcmp(argv[6],"next")&&boundary_source.annual.abi),"first-year zero history and subsequent exact retained history are separate exercised paths");
    }
    printf("PASS %d annual boundary assertions SOURCE/OWNED x86, not FM runtime\n",checks);return 0;
}
