#include "OwnedFinancialFixture.inc"
#include "Fm08UefaPrivateInstall.h"
#include "Fm08UefaPrivateLoad.h"
#include "Fm08UefaPrivateTransport.h"
// Unreached production-global diagnostics/load controls; payout owner is REAL.
fm08_uefa_private_load_state fm08_uefa_private_load_control={3,sizeof(fm08_uefa_private_load_state),0};
fm08_uefa_private_world_load_state fm08_uefa_private_world_load_control={4,sizeof(fm08_uefa_private_world_load_state),0};
fm08_uefa_private_modern_load_state fm08_uefa_private_modern_load_control={5,sizeof(fm08_uefa_private_modern_load_state),0};
// Picker native bindings are linked with the installer, but never invoked by
// this explicit-callback payment fixture. Keep their global owner mock local.
fm08_uefa_private_world_options_state fm08_uefa_private_world_options={1,32,0,0,{0}};
// Production-only callbacks are unreachable here: the actual wrapper receives
// its explicit owned callback table below. No production-global FM lookup.
int __cdecl fm08_uefa_private_modern_can_advance(unsigned int epoch){(void)epoch;return 0;}
int __cdecl fm08_uefa_private_modern_money(unsigned int epoch,unsigned int token,unsigned int date)
{(void)epoch;(void)token;(void)date;return 0;}
int __cdecl fm08_uefa_private_score_archive(const fm08_uefa_runtime_full_snapshot *source,fm08_uefa_score_archive *archive,
    unsigned int bytes,fm08_uefa_score_archive_progress *progress)
{(void)source;(void)archive;(void)bytes;(void)progress;return 0;}
void __cdecl fm08_uefa_private_log(const char *format,...){(void)format;}
#include <stdarg.h>
static fm08_uefa_private_stage_api callback_api;
static fm08_uefa_runtime_full_snapshot *activation_target;
static int complete_calls,selector_calls,selector_errors,activation_calls,activation_ok,holds,last_hold,captures;
static int selected_mode=1,archive_loading,game_thread_ok=1,nested_selector,nested_calls;
static int modern_calls,modern_ok=1,legacy_owner_calls;
static void __fastcall callback_complete(void *comp,void *unused,void *stage)
{(void)comp;(void)unused;(void)stage;complete_calls++;}
static void __cdecl callback_status(fm08_uefa_runtime_status *s){*s=context.sport->phase.status;}
static int __cdecl callback_raw(fm08_uefa_runtime_full_snapshot *p,unsigned int n){return export_raw(&context,p,n);}
static int __cdecl callback_ready(void){return 1;}
static int __cdecl callback_mode(void){return selected_mode;}
static int __cdecl callback_loading(void){return archive_loading;}
static int __cdecl callback_thread(void){return game_thread_ok;}
static void *__cdecl callback_comp(int uid){return resolve(&context,uid);}
static int __cdecl callback_stage_ready(const void *p,int index){return p&&index==0;}
static int __cdecl callback_activate(void)
{activation_calls++;if(!activation_ok)return 0;memcpy(context.sport,activation_target,sizeof *activation_target);return 1;}
static fm08_uefa_financial_world *__cdecl callback_owner(void){legacy_owner_calls++;return selected_mode==2?NULL:context.owner;}
static int __cdecl callback_capture(void)
{captures++;return selected_mode==2?1:fm08_uefa_financial_world_export(context.owner,context.sport->phase.status.world_epoch,context.scratch,sizeof *context.scratch);}
static int __cdecl callback_modern(unsigned int epoch){if(epoch!=context.sport->phase.status.world_epoch)return 0;modern_calls++;return modern_ok;}
static int __cdecl callback_modern_advance(unsigned int epoch){return epoch==context.sport->phase.status.world_epoch;}
static void __cdecl callback_log(const char *format,...){(void)format;}
static void __cdecl callback_hold(int reason,int uid,int year){(void)uid;(void)year;holds++;last_hold=reason;}
static void __fastcall callback_selector(void *comp,void *unused,unsigned int argument)
{
    int c;(void)unused;selector_calls++;
    for(c=0;c<3&&comp!=all_comps[c];c++){}
    if(c==3||argument||npaid){selector_errors++;return;}
    stage_lists[c][0]=all_phases[c];
    if(c==0&&nested_selector){nested_calls++;
        if(!fm08_uefa_private_stage_complete_with_api(comp,NULL,all_phases[c],&callback_api))selector_errors++;
        if(npaid)selector_errors++;
    }
}
static void callbacks(void)
{
    memset(&callback_api,0,sizeof callback_api);callback_api.abi=1;
    callback_api.complete=callback_complete;callback_api.status=callback_status;callback_api.export_raw=callback_raw;
    callback_api.ready=callback_ready;callback_api.mode=callback_mode;callback_api.loading=callback_loading;callback_api.on_game_thread=callback_thread;
    callback_api.competition=callback_comp;callback_api.stage_ready=callback_stage_ready;callback_api.activate=callback_activate;
    callback_api.selector=callback_selector;callback_api.owner=callback_owner;callback_api.capture_partial=callback_capture;
    callback_api.log=callback_log;callback_api.hold=callback_hold;callback_api.comp_vtable=&cvt;
    callback_api.league_vtable=&lvt;callback_api.cup_vtable=&kvt;
}
static int run_callback(void){return fm08_uefa_private_stage_complete_with_api(all_comps[2],NULL,all_finals[2],&callback_api);}
static void future_qualifiers(const fm08_uefa_runtime_full_snapshot *closed)
{
    int c;memcpy(context.sport,closed,sizeof *closed);context.sport->annual_flags=0;context.sport->annual.season++;
    memset(&context.sport->proposal,0,sizeof context.sport->proposal);memset(context.sport->plans,0,sizeof context.sport->plans);
    context.sport->retired_events+=41;context.sport->event_sequence=context.sport->retired_events
        +context.sport->phase.status.event_sequence+1+fm08_uefa_qualifying_revision(&context.sport->annual);
    for(c=0;c<3;c++){*(unsigned short *)((unsigned char *)all_comps[c]+0xD8)=(unsigned short)context.sport->annual.season;stage_lists[c][0]=NULL;}
}
static void restore_closed_objects(const fm08_uefa_runtime_full_snapshot *closed)
{int c;memcpy(context.sport,closed,sizeof *closed);for(c=0;c<3;c++){
    *(unsigned short *)((unsigned char *)all_comps[c]+0xD8)=(unsigned short)closed->phase_season;stage_lists[c][0]=all_phases[c];}}
static int fairplay_scope_checks(const fm08_uefa_runtime_full_snapshot *fixture)
{
    fm08_uefa_runtime_full_snapshot *p=malloc(sizeof *p),*before=malloc(sizeof *before);
    byte seed[0xA0],old_seed[0xA0];int old;
    CHECK(p&&before,"fairplay owned snapshots");memset(seed,0,sizeof seed);
    STORE_INT(seed,0,0x0160E5E4);memcpy(old_seed,seed,sizeof seed);memcpy(p,fixture,sizeof *p);
    p->phase.status.configured=1;p->phase.status.world_mode=2;p->phase.status.setup_status=1;
    memcpy(before,p,sizeof *p);
    CHECK(fm08_uefa_private_seed_fairplay_scope(seed,seed,p,2,0,1)==1,"modern annual ownership suppresses only old place paths");
    CHECK(!memcmp(seed,old_seed,sizeof seed)&&!memcmp(p,before,sizeof *p),"fairplay scope is read-only");
    CHECK(fm08_uefa_private_seed_fairplay_scope((void *)1,seed,NULL,2,0,1)==2,"foreign seed passes without dereference");
    CHECK(fm08_uefa_private_seed_fairplay_scope(seed,seed,NULL,1,0,1)==2,"classic owner retains stock fairplay");
    CHECK(fm08_uefa_private_seed_fairplay_scope(seed,seed,NULL,2,0,0)==2,"disabled annual owner retains stock fairplay");
    CHECK(fm08_uefa_private_seed_fairplay_scope(NULL,NULL,p,2,0,1)==2,"absent seed is not suppression authority");
    CHECK(fm08_uefa_private_seed_fairplay_scope(seed,seed,p,2,1,1)==-1,"loading selected owner refuses");
    CHECK(fm08_uefa_private_seed_fairplay_scope(seed,seed,p,2,0,2)==-1,"unknown owner flag refuses");
    CHECK(fm08_uefa_private_seed_fairplay_scope(seed,seed,NULL,2,0,1)==-1,"missing selected world refuses");
    old=p->phase.status.world_mode;p->phase.status.world_mode=1;
    CHECK(fm08_uefa_private_seed_fairplay_scope(seed,seed,p,2,0,1)==-1,"contradictory actual world refuses");p->phase.status.world_mode=old;
    old=p->annual.abi;p->annual.abi=0;
    CHECK(fm08_uefa_private_seed_fairplay_scope(seed,seed,p,2,0,1)==2,"frozen fixed-field prototype is not annual authority");p->annual.abi=old;
    old=p->annual.season;p->annual.season=p->phase_season+2;
    CHECK(fm08_uefa_private_seed_fairplay_scope(seed,seed,p,2,0,1)==-1,"unrelated annual season refuses");p->annual.season=old;
    old=p->annual.bytes;p->annual.bytes--;
    CHECK(fm08_uefa_private_seed_fairplay_scope(seed,seed,p,2,0,1)==-1,"bad annual transport refuses");p->annual.bytes=old;
    STORE_INT(seed,0,0);
    CHECK(fm08_uefa_private_seed_fairplay_scope(seed,seed,p,2,0,1)==-1,"selected wrong seed type refuses");
    STORE_INT(seed,0,0x0160E5E4);
    CHECK(!memcmp(seed,old_seed,sizeof seed)&&!memcmp(p,before,sizeof *p),"all scope probes preserve complete inputs");
    free(p);free(before);return 0;
}
static int retention_order,retention_calls,retention_errors,retention_observers,retention_strict;
static void __fastcall retention_original_owned(void *db,void *unused,void *folder,void *extension)
{
    if(db!=(void *)0x11110000u||unused||folder!=(void *)0x22220000u||extension!=(void *)0x33330000u
        ||GetLastError()!=123u||(retention_strict&&retention_order!=1))++retention_errors;
    ++retention_calls;++retention_order;SetLastError(456u);
}
static void __cdecl retention_observer_owned(const void *db,int after)
{
    if(db!=(const void *)0x11110000u||after<0||after>1||retention_order!=(after?2:0))++retention_errors;
    ++retention_observers;++retention_order;SetLastError(900u+(unsigned int)after);
}
static int retention_dispatch_checks(void)
{
    retention_order=retention_calls=retention_errors=retention_observers=0;retention_strict=1;SetLastError(123u);
    CHECK(fm08_uefa_private_retention_dispatch((void *)0x11110000u,(void *)0x22220000u,(void *)0x33330000u,
        retention_original_owned,retention_observer_owned)==1,"DDT original this/args RET8 through before/after observer");
    CHECK(retention_calls==1&&retention_observers==2&&retention_order==3&&!retention_errors&&GetLastError()==456u,
        "DDT parser exactly once; ordered read observers cannot alter native last-error");
    retention_order=retention_calls=retention_errors=retention_observers=0;retention_strict=0;SetLastError(123u);
    CHECK(fm08_uefa_private_retention_dispatch((void *)0x11110000u,(void *)0x22220000u,(void *)0x33330000u,
        retention_original_owned,NULL)==1&&retention_calls==1&&!retention_observers&&!retention_errors&&GetLastError()==456u,
        "foreign/disabled diagnostic forwards original unchanged");
    retention_order=retention_calls=retention_errors=retention_observers=0;SetLastError(123u);
    CHECK(!fm08_uefa_private_retention_dispatch(NULL,NULL,NULL,NULL,retention_observer_owned)
        &&!retention_calls&&!retention_observers&&GetLastError()==123u,"missing original never manufactures successful call");
    return 0;
}
static void *empty_original_expected;
static int empty_original_calls,empty_original_errors,empty_original_result;
static int __fastcall empty_original_owned(void *club,void *unused)
{
    if(club!=empty_original_expected||unused)++empty_original_errors;
    ++empty_original_calls;SetLastError(654u);return empty_original_result;
}
static int empty_marked_club_checks(void)
{
    unsigned char club[0x100],team[0xC0],club_before[0x100],team_before[0xC0];
    const void *items[1];int kept=0,i;static const int fields[]={0,0x14,0x3C,0x38,0x40,0xB8};
    memset(club,0,sizeof club);memset(team,0,sizeof team);items[0]=team;
    STORE_PTR(club,0,(void *)0x015996C4);STORE_INT(club,0x14,1300727);club[0xEC]=8;
    STORE_PTR(club,0x64,(void *)0x012274B4);STORE_PTR(club,0x68,items);club[0x6C]=1;
    STORE_PTR(team,0,(void *)0x015A9E0C);STORE_INT(team,0x14,1300727);STORE_PTR(team,0x38,club);
    memcpy(club_before,club,sizeof club);memcpy(team_before,team,sizeof team);
    empty_original_expected=club;empty_original_calls=empty_original_errors=empty_original_result=0;
    CHECK(fm08_uefa_private_retain_dispatch(club,1,empty_original_owned,&kept)==1&&kept
        &&empty_original_calls==1&&!empty_original_errors&&GetLastError()==654u,
        "explicit DDT empty senior CLUB retained; original exact receiver once and last-error preserved");
    CHECK(!memcmp(club,club_before,sizeof club)&&!memcmp(team,team_before,sizeof team),
        "retention does not create players or mutate any CLUB/TEAM byte");
    CHECK(!fm08_uefa_private_retain_dispatch(club,0,empty_original_owned,&kept)&&!kept,
        "disabled extension preserves stock rejection");
    empty_original_result=0x123401;
    CHECK(fm08_uefa_private_retain_dispatch(club,1,empty_original_owned,&kept)==0x123401&&!kept,
        "stock accepted AL preserves whole original result");empty_original_result=0;
    club[0xEC]=0;
    CHECK(!fm08_uefa_private_retain_dispatch(club,1,empty_original_owned,&kept)&&!kept,
        "unmarked clubs do not bypass stock filter");club[0xEC]=8;
    club[0x6C]=2;
    CHECK(!fm08_uefa_private_retain_dispatch(club,1,empty_original_owned,&kept)&&!kept,
        "multiple children do not invent senior identity");club[0x6C]=1;
    STORE_INT(club,0x64,0);
    CHECK(!fm08_uefa_private_retain_dispatch(club,1,empty_original_owned,&kept)&&!kept,
        "wrong inline child-array class refuses");STORE_PTR(club,0x64,(void *)0x012274B4);
    items[0]=NULL;
    CHECK(!fm08_uefa_private_retain_dispatch(club,1,empty_original_owned,&kept)&&!kept,
        "missing child pointer refuses");items[0]=team;
    for(i=0;i<(int)(sizeof fields/sizeof fields[0]);++i){
        if(fields[i]==0||fields[i]==0x14||fields[i]==0x38)STORE_INT(team,fields[i],0);
        else STORE_INT(team,fields[i],1);
        CHECK(!fm08_uefa_private_retain_dispatch(club,1,empty_original_owned,&kept)&&!kept,
            "foreign TEAM class/UID, wrong owner, reserve/nonclub or populated roster refuses");
        memcpy(team,team_before,sizeof team);
    }
    STORE_INT(club,0,0);
    CHECK(!fm08_uefa_private_retain_dispatch(club,1,empty_original_owned,&kept)&&!kept,
        "foreign CLUB class refuses");memcpy(club,club_before,sizeof club);
    empty_original_expected=(void *)1;
    CHECK(!fm08_uefa_private_retain_dispatch((void *)1,1,empty_original_owned,&kept)&&!kept,
        "unsupported source read refuses after original callback");
    empty_original_calls=0;kept=1;
    CHECK(!fm08_uefa_private_retain_dispatch(club,1,NULL,&kept)&&!kept&&!empty_original_calls,
        "missing native predicate never manufactures keep");
    CHECK(!memcmp(club,club_before,sizeof club)&&!memcmp(team,team_before,sizeof team)&&!empty_original_errors,
        "all rejection guards preserve source objects and original receiver");
    return 0;
}
static fm08_uefa_xml_award_call xml_expected;
static int xml_order,xml_calls,xml_observers,xml_errors,xml_strict,xml_balance;
static void __fastcall xml_original_owned(void *stage,void *unused,void *team,
    unsigned int p2,unsigned int p3,unsigned int p4,unsigned int p5)
{
    if(stage!=xml_expected.stage||unused||team!=xml_expected.team||p2!=xml_expected.p2
        ||p3!=xml_expected.p3||p4!=xml_expected.p4||p5!=xml_expected.p5
        ||GetLastError()!=321u||(xml_strict&&xml_order!=1))++xml_errors;
    ++xml_calls;++xml_order;xml_balance+=(int)(xml_expected.endpoint==1?p2:p4);SetLastError(765u);
}
static void __cdecl xml_observer_owned(void *observation_context,const fm08_uefa_xml_award_call *call,int after)
{
    if(observation_context!=&xml_balance||memcmp(call,&xml_expected,sizeof *call)||after<0||after>1
        ||xml_order!=(after?2:0)||xml_balance!=(after?1011:1000))++xml_errors;
    ++xml_observers;++xml_order;SetLastError(900u+(unsigned int)after);
}
static int xml_award_dispatch_checks(void)
{
    int endpoint;fm08_uefa_xml_award_call input,before;
    memset(&input,0,sizeof input);input.stage=(void *)0x11110000u;input.team=(void *)0x22220000u;
    for(endpoint=1;endpoint<=2;++endpoint){
        input.endpoint=(unsigned int)endpoint;input.p2=endpoint==1?11u:222u;input.p3=333u;
        input.p4=endpoint==2?11u:444u;input.p5=555u;before=input;xml_expected=input;
        xml_order=xml_calls=xml_observers=xml_errors=0;xml_strict=1;xml_balance=1000;SetLastError(321u);
        CHECK(fm08_uefa_private_xml_award_dispatch(&input,xml_original_owned,xml_observer_owned,&xml_balance)
            &&xml_calls==1&&xml_observers==2&&xml_order==3&&!xml_errors&&xml_balance==1011&&GetLastError()==765u,
            "both actual RET20 ABI variants: exact stage/team/all5arguments; ordered observer; native once; last-error preserved");
        CHECK(!memcmp(&input,&before,sizeof input),"award observation preserves entire native call descriptor");
    }
    xml_order=xml_calls=xml_observers=xml_errors=0;xml_strict=0;xml_balance=1000;SetLastError(321u);
    CHECK(fm08_uefa_private_xml_award_dispatch(&input,xml_original_owned,NULL,NULL)
        &&xml_calls==1&&!xml_observers&&!xml_errors&&xml_balance==1011&&GetLastError()==765u,
        "disabled observation forwards native payment unchanged once");
    xml_calls=xml_observers=0;SetLastError(321u);
    CHECK(!fm08_uefa_private_xml_award_dispatch(NULL,xml_original_owned,xml_observer_owned,&xml_balance)
        &&!xml_calls&&!xml_observers&&GetLastError()==321u,"null input does not manufacture a payment");
    CHECK(!fm08_uefa_private_xml_award_dispatch(&input,NULL,xml_observer_owned,&xml_balance)
        &&!xml_calls&&!xml_observers&&GetLastError()==321u,"missing original never becomes an observed payout");
    return 0;
}
int main(int argc,char **argv)
{
    fm08_uefa_runtime_full_snapshot *closed,*pending,*qualified,*active,*raw;
    fm08_uefa_finance_state *seed;fm08_uefa_world_snapshot *world;
    fm08_uefa_financial_world_ops ops;fm08_uefa_finance_api api;fm08_uefa_financial_world *owner;
    int i,e,old_calls,old_holds,old_conversions;unsigned int epoch;unsigned char foreign[0x250];
    CHECK(argc==6,"closedFull,pendingFull,qualifiedFull,activeFull,outputFolder");
    closed=malloc(sizeof *closed);pending=malloc(sizeof *pending);qualified=malloc(sizeof *qualified);active=malloc(sizeof *active);raw=malloc(sizeof *raw);
    seed=calloc(1,sizeof *seed);world=malloc(sizeof *world);
    CHECK(closed&&pending&&qualified&&active&&raw&&seed&&world,"all large packets onheap");
    CHECK(read_file(argv[1],closed,sizeof *closed)&&read_file(argv[2],pending,sizeof *pending)
        &&read_file(argv[3],qualified,sizeof *qualified)&&read_file(argv[4],active,sizeof *active),"actual retained Runtime sportingframes");
    CHECK(closed->phase_season==2008&&closed->annual_flags==3&&active->annual_flags==7
        &&qualified->annual_flags==4&&qualified->annual.completed==0x7FFFFu,"fullannual+fullfirstqualifier fixtures, no direct exception");
    if(fairplay_scope_checks(closed))return 1;
    if(retention_dispatch_checks())return 1;
    if(empty_marked_club_checks())return 1;
    if(xml_award_dispatch_checks())return 1;
    native_objects(&api,closed);memset(&context,0,sizeof context);context.sport=raw;context.scratch=world;memcpy(raw,closed,sizeof *raw);
    memset(&ops,0,sizeof ops);ops.abi=1;ops.context=&context;ops.export_raw=export_raw;ops.prepare_restore_raw=prepare;ops.prepare_restore_initial=prepare;
    ops.finish_load=finish;ops.resolve_comp=resolve;ops.fresh=fresh;ops.load_ready=load_ready;context.load_ready=1;
    owner=fm08_uefa_financial_world_create(&ops,&api);context.owner=owner;callbacks();epoch=closed->phase.status.world_epoch;
    CHECK(owner&&fm08_uefa_finance_state_init(seed)&&fm08_uefa_finance_state_begin_year(seed,&closed->phase.slot_uids[0][0],108,2008,0,&e),"owned verifiedunpaidcurrentyear");
    raw->retired_events++;raw->event_sequence++;CHECK(fm08_uefa_world_wrap(raw,seed,epoch,0,world,sizeof *world)
        &&fm08_uefa_financial_world_restore(owner,world,sizeof *world,epoch),"actual financialowner restored, notstubbed");
    conf_final[0x20]=0;
    CHECK(!run_callback()&&npaid==0&&last_hold==-73&&captures==0,"invalidthirdnativefinal holdsBEFORE anylateentrycredit");conf_final[0x20]=1;
    *(unsigned short *)(conf_comp+0xD8)=2007;
    CHECK(!run_callback()&&npaid==0&&last_hold==-70,"mismatchedcanonicalyear holdsbeforeanycredit");*(unsigned short *)(conf_comp+0xD8)=2008;
    context.partial_after=12;old_holds=holds;
    CHECK(!run_callback()&&npaid==12&&holds==old_holds+1&&last_hold==-72&&captures==1&&world->finance.event_count==15,
        "actualcallback invokesENTRY; partial12publishedbeforeexplicit hold");
    CHECK(complete_calls==3&&activation_calls==0&&selector_calls==0,"runtimecompletion forwarded beforemoney; no activationneeded");
    CHECK(emit(argv[5],"stage-payment-partial.bin",world,sizeof *world),"retain actualstagecallback partialbook");
    future_qualifiers(closed);raw->annual.completed&=~(1u<<18);raw->annual.revision--;
    memset(raw->annual.winners[18],0,sizeof raw->annual.winners[18]);raw->event_sequence--;
    *(unsigned short *)(ncomp[1]+0xD8)=2008;old_holds=holds;old_calls=activation_calls;
    CHECK(run_callback()&&holds==old_holds&&activation_calls==old_calls&&npaid==12,
        "incompleteordinaryqualifiers tolerateonlyold/targetnativeyears withnomoney/noRNG");
    future_qualifiers(closed);old_calls=activation_calls;
    CHECK(!run_callback()&&last_hold==-76&&activation_calls==old_calls&&npaid==12,"ordinary19complete cannot reachactivation/RNG withoutold116retention");
    restore_closed_objects(closed);context.partial_after=0;
    CHECK(run_callback()&&npaid==116&&!nerrors&&activation_calls==0,
        "repeatcallback resumes24CL+36EL thenactualTV36+8 BEFOREactivationearlyreturn");
    CHECK(fm08_uefa_financial_world_export(owner,epoch,world,sizeof *world)&&world->finance.event_count==121
        &&world->finance.years[0].flags==15&&world->finance.years[0].book.teams[72].paid==0,"116receipts/121events, noConference money");
    CHECK(emit(argv[5],"stage-payment-complete.bin",world,sizeof *world),"retain actualcallback completefinanceWorld");
    old_calls=npaid;old_conversions=nconversion_calls;nbad_conversion=1;
    CHECK(run_callback()&&npaid==old_calls&&nconversion_calls==old_conversions,"duplicatecallback neither requotes norrepaysentryorTV");nbad_conversion=0;
    CHECK(fm08_uefa_financial_world_acknowledge(owner,world,sizeof *world,epoch,world->whole_event_sequence),"immutableownerreceipt exactcurrentWorld");
    future_qualifiers(closed);activation_ok=0;
    CHECK(!run_callback()&&last_hold==-77&&activation_calls==1&&npaid==116,"retained116 allowsactivation; failedactivation holdswithoutnewcredit");
    CHECK(fm08_uefa_financial_world_destroy(owner),"retire firstownedworld");
    native_objects(&api,active);memset(&context,0,sizeof context);context.sport=raw;context.scratch=world;context.fresh=1;
    memcpy(raw,pending,sizeof *raw);raw->phase.status.world_epoch=active->phase.status.world_epoch;epoch=active->phase.status.world_epoch;
    owner=fm08_uefa_financial_world_create(&ops,&api);context.owner=owner;
    CHECK(owner&&fm08_uefa_financial_world_enable(owner,epoch),"firstseason starts freshpending4 emptyarchive");
    memcpy(raw,qualified,sizeof *raw);raw->phase.status.world_epoch=epoch;
    for(i=0;i<3;i++)stage_lists[i][0]=NULL;
    activation_target=active;activation_ok=1;activation_calls=selector_calls=selector_errors=nested_calls=0;nested_selector=1;context.partial_after=12;
    CHECK(!run_callback()&&last_hold==-72&&activation_calls==1&&selector_calls==3&&nested_calls==1&&!selector_errors&&npaid==12,
        "initial4 skipsfakeold116, selectorall3complete beforeactualentry and reentryneverpays early");
    CHECK(world->finance.event_count==15&&world->finance.years[0].season==2007,
        "firstseason yearbegin+2freeze+12actualreceipts retained beforehold");
    context.partial_after=0;old_conversions=nconversion_calls;nbad_conversion=1;
    CHECK(run_callback()&&npaid==72&&selector_calls==3&&activation_calls==1&&nconversion_calls==old_conversions,
        "repeatpumpmarker resumesremaining60 withoutselectors/RNG/repricing");nbad_conversion=0;
    CHECK(fm08_uefa_financial_world_export(owner,epoch,world,sizeof *world)&&world->finance.event_count==75
        &&world->finance.years[0].flags==3,"unfinishedinitialphase paysentryonly, no inventedTV");
    CHECK(emit(argv[5],"stage-payment-initial-entry.bin",world,sizeof *world),"retain actualinitialcallback entryWorld");
    game_thread_ok=0;old_holds=holds;CHECK(!run_callback()&&holds==old_holds+1&&last_hold==-75&&npaid==72,"unverifiedworkerthread holdsbeforecredit");
    archive_loading=1;old_holds=holds;CHECK(run_callback()&&holds==old_holds&&npaid==72,"archivecompletion forwardsbutcannotpay ordraw");archive_loading=0;
    selected_mode=0;activation_ok=0;old_calls=npaid;CHECK(run_callback()&&npaid==old_calls,"legacy mode remains nofinancialwriter");selected_mode=1;game_thread_ok=1;
    memset(foreign,0,sizeof foreign);STORE_INT(foreign,0x14,1301394);old_holds=holds;
    CHECK(fm08_uefa_private_stage_complete_with_api(foreign,NULL,NULL,&callback_api)&&holds==old_holds&&npaid==72,"foreign/template receiver remainsuntouched");
    CHECK(fm08_uefa_financial_world_destroy(owner),"ownedheaprelease nofiledeletion");
    // Actual DLL wrapper dispatch with explicit MOCK modern-money endpoints.
    // Real FinancialWorld2 + approved managed pricing are checked separately;
    // these prove routing/activation ordering, not a combined FM payment.
    selected_mode=2;native_objects(&api,closed);restore_closed_objects(closed);callbacks();legacy_owner_calls=0;modern_calls=0;
    CHECK(!run_callback()&&last_hold==-71&&!modern_calls&&!legacy_owner_calls,"modern mode requires its explicit callbacks; no legacy owner fallback");
    callback_api.modern_settle=callback_modern;callback_api.modern_can_advance=callback_modern_advance;
    CHECK(run_callback()&&modern_calls==1&&!legacy_owner_calls&&!npaid,"completed modern stages route only to modern money, never legacy entry or TV");
    old_calls=modern_calls;game_thread_ok=0;
    CHECK(!run_callback()&&last_hold==-75&&modern_calls==old_calls,"modern money cannot run on unverified worker");game_thread_ok=1;
    archive_loading=1;CHECK(run_callback()&&modern_calls==old_calls,"modern archive replay forwards completion without money");archive_loading=0;
    modern_ok=0;old_holds=holds;old_calls=captures;
    CHECK(!run_callback()&&last_hold==-72&&holds==old_holds+1&&captures==old_calls&&!legacy_owner_calls,
        "modern failure holds without legacy fallback; its own protocol owns partial-credit capture, not a second legacy export");modern_ok=1;
    // New owned world, so the previous initial-phase pump marker is stale.
    active->phase.status.world_epoch++;
    native_objects(&api,active);memcpy(raw,qualified,sizeof *raw);raw->phase.status.world_epoch=active->phase.status.world_epoch;
    for(i=0;i<3;i++)stage_lists[i][0]=NULL;
    activation_target=active;activation_ok=1;activation_calls=selector_calls=selector_errors=nested_calls=0;nested_selector=1;modern_calls=0;
    CHECK(run_callback()&&activation_calls==1&&selector_calls==3&&nested_calls==1&&!selector_errors&&modern_calls==1&&!legacy_owner_calls&&!npaid,
        "modern initial activation verifies all three real phase objects before one modern settle; reentry cannot pay");
    old_calls=modern_calls;CHECK(run_callback()&&modern_calls==old_calls+1&&selector_calls==3&&!legacy_owner_calls,
        "modern repeat callback reaches idempotent money owner without drawing phases again");
    printf("PASS %d actualstagecallback financialowner controls OWNED ONLY noFM\n",checks);return 0;
}
