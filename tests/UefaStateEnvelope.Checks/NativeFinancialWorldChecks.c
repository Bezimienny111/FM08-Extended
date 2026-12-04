#define main old_finance_main
#include "NativeFinanceChecks.c"
#undef main
#include "Fm08UefaFinancialWorld.h"
#include <stdlib.h>

typedef struct {
    fm08_uefa_runtime_full_snapshot *sport;
    unsigned int last_restore_watermark,last_finish_watermark;
    int fresh,load_ready,finish_fail,restore_fail,export_fail,export_calls,mutate_on_convert,mutate_on_club;
    fm08_uefa_financial_world *owner;fm08_uefa_world_snapshot *scratch;
    int partial_after,reentrant,reentrant_refused;
} owned_context;
static owned_context context;

static unsigned char conf_comp[0x250],conf_phase[0x60],conf_final[0x60];
static void *all_comps[3],*all_phases[3],*all_finals[3];
static const void *stage_lists[3][6];
static int owids[108],received[108][2];
static int ow_index(void *team){int i;for(i=0;i<108;++i)if(team==nt[i])return i;return -1;}
static void *__fastcall ow_team(void *db,void *unused,int uid)
{int i;(void)unused;if(db!=&database_marker)return 0;for(i=0;i<108;++i)if(owids[i]==uid)return nt[i];return 0;}
static void *__fastcall ow_club(void *team,void *unused)
{int i=ow_index(team);(void)unused;if(context.mutate_on_club){context.mutate_on_club=0;context.sport->phase.status.result_calls++;}if(i<0||(context.partial_after>0&&npaid==context.partial_after))return 0;return nc[i];}
static void *__fastcall ow_nation(void *team,void *unused){int i=ow_index(team);(void)unused;return i<0?0:nn[i];}
static __int64 __cdecl ow_convert(int cash,int high,int source,int target)
{
    __int64 result=nconvert(cash,high,source,target);
    if(context.mutate_on_convert){context.mutate_on_convert=0;context.sport->phase.status.result_calls++;}
    return result;
}
static void __fastcall ow_pay(void *comp,void *unused,void *team,int amount,int income,void *stage)
{
    int i=ow_index(team),kind=income==3?0:1,cup=i/36;(void)unused;
    if(i<0||cup>1||comp!=all_comps[cup]||amount<=0||(income!=3&&income!=8)
        ||stage!=(kind&&cup?all_finals[cup]:all_phases[cup])){nerrors++;return;}
    if(received[i][kind]++)nerrors++;
    STORE_INT(nf[i],4,(*(int *)(nf[i]+4))+amount);++npaid;
    if(context.reentrant){fm08_uefa_financial_delta d;context.reentrant=0;
        if(!fm08_uefa_financial_world_export(context.owner,context.sport->phase.status.world_epoch,context.scratch,sizeof *context.scratch)
            &&!fm08_uefa_financial_world_entry(context.owner,context.sport->phase.status.world_epoch,&d)&&!d.events&&!d.credits)context.reentrant_refused++;
        else nerrors++;
    }
}
static void native_objects(fm08_uefa_finance_api *api,const fm08_uefa_runtime_full_snapshot *sport)
{
    int dummy[108],i,c;native_fixture(api,dummy);memset(received,0,sizeof received);
    for(i=0;i<108;++i){owids[i]=sport->phase.slot_uids[i/36][i%36];STORE_INT(nt[i],0x14,owids[i]);}
    all_comps[0]=ncomp[0];all_comps[1]=ncomp[1];all_comps[2]=conf_comp;
    all_phases[0]=ns[0];all_phases[1]=ns[1];all_phases[2]=conf_phase;
    all_finals[0]=nfinal[0];all_finals[1]=nfinal[1];all_finals[2]=conf_final;
    memset(conf_comp,0,sizeof conf_comp);memset(conf_phase,0,sizeof conf_phase);memset(conf_final,0,sizeof conf_final);
    for(c=0;c<3;++c){unsigned char *comp=all_comps[c],*phase=all_phases[c],*final=all_finals[c];
        STORE_PTR(comp,0,&cvt);STORE_INT(comp,0x14,c==0?1301394:c==1?1301396:99000001);
        comp[0xE9]=(unsigned char)(c?22:21);*(unsigned short *)(comp+0xD8)=(unsigned short)sport->phase_season;
        comp[0xD4]=6;STORE_PTR(comp,0xD0,stage_lists[c]);stage_lists[c][0]=phase;stage_lists[c][5]=final;
        STORE_PTR(phase,0,&lvt);STORE_PTR(phase,0x30,comp);phase[0x38]=36;phase[0x20]=1;
        STORE_PTR(final,0,&kvt);STORE_PTR(final,0x30,comp);final[0x18]=5;final[0x20]=1;
    }
    api->team=ow_team;api->club=ow_club;api->nation=ow_nation;api->convert=ow_convert;api->pay=ow_pay;
}
static int __cdecl export_raw(void *ctx,fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{owned_context *c=ctx;c->export_calls++;if(c->export_calls==c->export_fail||bytes!=sizeof *out)return 0;memcpy(out,c->sport,sizeof *out);return 1;}
static int __cdecl prepare(void *ctx,const fm08_uefa_runtime_full_snapshot *in,unsigned int bytes,unsigned int epoch)
{owned_context *c=ctx;if(c->restore_fail||bytes!=sizeof *in||in->phase.status.world_epoch!=epoch)return 0;
    c->last_restore_watermark=in->event_sequence;memcpy(c->sport,in,sizeof *in);return 1;}
static int __cdecl finish(void *ctx,unsigned int epoch,unsigned int watermark)
{owned_context *c=ctx;c->last_finish_watermark=watermark;return !c->finish_fail&&epoch==c->sport->phase.status.world_epoch&&watermark==c->sport->event_sequence;}
static void *__cdecl resolve(void *ctx,int uid)
{int c;(void)ctx;for(c=0;c<3;++c)if(*(int *)((unsigned char *)all_comps[c]+0x14)==uid)return all_comps[c];return 0;}
static int __cdecl fresh(void *ctx,unsigned int epoch){owned_context *c=ctx;return c->fresh&&epoch==c->sport->phase.status.world_epoch;}
static int __cdecl load_ready(void *ctx,unsigned int epoch){owned_context *c=ctx;return c->load_ready&&epoch!=0;}
static int read_file(const char *name,void *out,size_t bytes)
{FILE *f=fopen(name,"rb");int ok;if(!f)return 0;ok=fread(out,1,bytes,f)==bytes&&fgetc(f)==EOF;fclose(f);return ok;}
static int emit(const char *folder,const char *name,const void *data,size_t bytes)
{char path[2048];FILE *f;if(sprintf_s(path,sizeof path,"%s/%s",folder,name)<0)return 0;
 f=fopen(path,"wbx");if(!f)return 0;if(fwrite(data,1,bytes,f)!=bytes){fclose(f);return 0;}return fclose(f)==0;}
int main(int argc,char **argv)
{
    fm08_uefa_financial_world_ops ops;fm08_uefa_finance_api api;fm08_uefa_financial_world *owner;
    fm08_uefa_runtime_full_snapshot *final,*pending,*raw_saved;
    fm08_uefa_finance_state *seed;fm08_uefa_world_snapshot *frame,*saved,*scratch,*bad;
    fm08_uefa_financial_delta d;unsigned int epoch,raw_events,raw_retired;int e,i,before;
    CHECK(argc==5,"args actual raw completedFull pendingFull activeFull newOutputDirectory");
    if(old_finance_main())return 1;
    final=malloc(sizeof *final);pending=malloc(sizeof *pending);raw_saved=malloc(sizeof *raw_saved);seed=calloc(1,sizeof *seed);
    frame=malloc(sizeof *frame);saved=malloc(sizeof *saved);scratch=malloc(sizeof *scratch);bad=malloc(sizeof *bad);
    CHECK(final&&pending&&raw_saved&&seed&&frame&&saved&&scratch&&bad,"all megabyte packets allocated on heap");
    CHECK(read_file(argv[1],final,sizeof *final)&&read_file(argv[2],pending,sizeof *pending),"load actual retained C32 sporting frames");
    epoch=final->phase.status.world_epoch;raw_events=final->event_sequence;raw_retired=final->retired_events;
    CHECK(final->phase_season==2008&&final->annual_flags==3&&final->annual.season==2008,"actual earned2008 complete annual source");
    for(i=0;i<3;++i)CHECK(final->phase.status.completed_stages[i]==63&&final->phase.knockout[i].completed==23,"all3 actual raw completed finals");
    native_objects(&api,final);memset(&context,0,sizeof context);context.sport=raw_saved;memcpy(raw_saved,final,sizeof *final);context.scratch=scratch;
    memset(&ops,0,sizeof ops);ops.abi=1;ops.context=&context;ops.export_raw=export_raw;ops.prepare_restore_raw=prepare;
    ops.prepare_restore_initial=prepare;ops.finish_load=finish;ops.resolve_comp=resolve;ops.fresh=fresh;ops.load_ready=load_ready;
    owner=fm08_uefa_financial_world_create(&ops,&api);context.owner=owner;CHECK(owner!=0,"owner created defaultOFF");
    CHECK(!fm08_uefa_financial_world_entry(owner,epoch,&d)&&!d.events&&!npaid,"defaultOFF cannot pay");
    context.fresh=1;CHECK(!fm08_uefa_financial_world_enable(owner,epoch),"cannot enable on progressed complete career even with claimedfresh");
    memcpy(raw_saved,pending,sizeof *pending);CHECK(fm08_uefa_financial_world_enable(owner,pending->phase.status.world_epoch),"explicit freshpending4 enable before consumers");
    CHECK(fm08_uefa_financial_world_export(owner,pending->phase.status.world_epoch,frame,sizeof *frame)
        &&!frame->finance.year_count&&!frame->finance_event_count,"pending4 exports honest empty financial archive");
    CHECK(fm08_uefa_finance_state_init(seed)&&fm08_uefa_finance_state_begin_year(seed,&final->phase.slot_uids[0][0],108,2008,0,&e)&&e==1,"owned verified load fixture starts exact earned108 financeyear");
    memcpy(raw_saved,final,sizeof *final);raw_saved->retired_events++;raw_saved->event_sequence++;
    CHECK(fm08_uefa_world_wrap(raw_saved,seed,epoch,0,frame,sizeof *frame),"build owned unpaid financialWorld with actual completed sportingFull");
    context.load_ready=0;CHECK(!fm08_uefa_financial_world_restore(owner,frame,sizeof *frame,epoch),"restore requires verifiedload boundary");
    context.load_ready=1;CHECK(fm08_uefa_financial_world_restore(owner,frame,sizeof *frame,epoch),"restore archives before finishload");
    CHECK(context.last_restore_watermark==raw_events&&context.last_finish_watermark==raw_events
        &&raw_saved->retired_events==raw_retired&&raw_saved->event_sequence==raw_events,"restore subtractsfinance exactly once beforeRAWcallbacks");
    memcpy(saved,frame,sizeof *saved);STORE_PTR(nc[71],0x11C,0);
    CHECK(!fm08_uefa_financial_world_entry(owner,epoch,&d)&&!d.events&&!d.credits&&!npaid,"badlastELfinance prevents any CLcredit orfreeze");
    STORE_PTR(nc[71],0x11C,nf[71]);context.export_fail=context.export_calls+2;
    CHECK(!fm08_uefa_financial_world_entry(owner,epoch,&d)&&!d.events&&!npaid,"secondRAWexportfailure before firstcredit leavesarchive unchanged");context.export_fail=0;
    context.mutate_on_convert=1;before=raw_saved->phase.status.result_calls;
    CHECK(!fm08_uefa_financial_world_entry(owner,epoch,&d)&&!d.events&&!npaid,"native converter mutatingFull detected before anycredit");raw_saved->phase.status.result_calls=before;
    context.mutate_on_club=1;before=raw_saved->phase.status.result_calls;
    CHECK(!fm08_uefa_financial_world_entry(owner,epoch,&d)&&!d.events&&!npaid,"native preflight club callback mutatingFull refuses beforecredit");raw_saved->phase.status.result_calls=before;
    before=(int)raw_saved->annual_flags;raw_saved->annual_flags=1;
    CHECK(!fm08_uefa_financial_world_entry(owner,epoch,&d)&&!d.events&&!npaid,"invalid requiredWorld envelope refuses beforecredit");raw_saved->annual_flags=(unsigned int)before;
    context.partial_after=12;context.reentrant=1;
    CHECK(!fm08_uefa_financial_world_entry(owner,epoch,&d)&&d.credits==12&&d.events==14&&npaid==12,"entry freezes2plans thenpartial12returns14events evenfailure");
    CHECK(context.reentrant_refused==1&&!nerrors,"credit callback cannot capture or recursivelysettle intermediatebook");
    CHECK(fm08_uefa_financial_world_export(owner,epoch,frame,sizeof *frame)&&frame->finance.event_count==15
        &&frame->whole_event_sequence==raw_events+15&&frame->full.retired_events==raw_retired+15,"requiredWorldexports partial receipts andfinancecount ONCE");
    CHECK(raw_saved->event_sequence==raw_events&&raw_saved->retired_events==raw_retired,"raw sportingFull counters never changedbyowner");
    CHECK(emit(argv[4],"financial-world-partial.bin",frame,sizeof *frame),"retain actual partial ownerWorldpacket");memcpy(saved,frame,sizeof *saved);
    CHECK(fm08_uefa_financial_world_destroy(owner),"unload owner without filedeletion");
    owner=fm08_uefa_financial_world_create(&ops,&api);context.owner=owner;CHECK(owner!=0,"fresh owner for rawsave/load resume");
    context.finish_fail=1;CHECK(!fm08_uefa_financial_world_restore(owner,saved,sizeof *saved,epoch),"finishfailure blocks restored archive before consumers");
    CHECK(!fm08_uefa_financial_world_export(owner,epoch,frame,sizeof *frame)&&!fm08_uefa_financial_world_entry(owner,epoch,&d),"pendingfinish refuses export/credit");
    context.finish_fail=0;CHECK(fm08_uefa_financial_world_retry_finish_load(owner,epoch),"explicitfinishretry resumes exactrestored archive");
    context.partial_after=0;before=nconversion_calls;nbad_conversion=1;
    CHECK(fm08_uefa_financial_world_entry(owner,epoch,&d)&&d.credits==60&&d.events==60&&npaid==72,"restoredpartial resumes24CL+36EL with no duplicate");
    CHECK(nconversion_calls==before&&!nerrors,"entry prices never requoted afterfreeze");
    CHECK(fm08_uefa_financial_world_entry(owner,epoch,&d)&&!d.events&&!d.credits&&npaid==72,"exactentryretry zeroevents/payments");nbad_conversion=0;
    CHECK(!fm08_uefa_financial_world_can_advance(owner,epoch),"annualadvance refuses beforeTV/116complete");
    all_finals[2]=conf_final;conf_final[0x20]=0;
    CHECK(!fm08_uefa_financial_world_tv(owner,epoch,&d)&&!d.events&&npaid==72,"TV requires ALL3native finals, notjustCL/EL");conf_final[0x20]=1;
    before=raw_saved->annual.season;raw_saved->annual.season++;
    CHECK(!fm08_uefa_financial_world_tv(owner,epoch,&d)&&!d.events&&npaid==72,"wrongqualificationyear cannot inventdirectentry facts");raw_saved->annual.season=before;
    CHECK(fm08_uefa_financial_world_export(owner,epoch,frame,sizeof *frame)
        &&fm08_uefa_financial_world_acknowledge(owner,frame,sizeof *frame,epoch,frame->whole_event_sequence),"retain exact entry-paid archive beforeTV");
    CHECK(fm08_uefa_financial_world_tv(owner,epoch,&d)&&d.credits==44&&d.events==46&&npaid==116&&!nerrors,"actualannualorigin+LPpositions+ELbracket freeze2plans/pay44");
    CHECK(fm08_uefa_financial_world_export(owner,epoch,frame,sizeof *frame)&&frame->finance.event_count==121
        &&frame->whole_event_sequence==raw_events+121&&frame->full.retired_events==raw_retired+121,"completeWorld rawsportplus121 exactlyonce");
    CHECK(emit(argv[4],"financial-world-complete.bin",frame,sizeof *frame),"retain complete ownerWorldpacket");
    CHECK(!fm08_uefa_financial_world_can_advance(owner,epoch),"complete116 still needs durable exactarchiveACK");
    CHECK(fm08_uefa_financial_world_acknowledge(owner,frame,sizeof *frame,epoch,frame->whole_event_sequence)
        &&fm08_uefa_financial_world_can_advance(owner,epoch),"exactretainedcompleteWorld ACK unlocks annualgate");
    before=nconversion_calls;nbad_conversion=1;
    CHECK(fm08_uefa_financial_world_tv(owner,epoch,&d)&&!d.events&&!d.credits&&npaid==116
        &&nconversion_calls==before&&fm08_uefa_financial_world_can_advance(owner,epoch),"TV exactretry noquote/nopay preserves validACK");nbad_conversion=0;
    raw_saved->phase.status.result_calls++;raw_saved->retired_events++;raw_saved->event_sequence++;
    CHECK(fm08_uefa_financial_world_can_advance(owner,epoch),"laternonfinancialsportingprogress preserves exactfinancialretentionreceipt");
    CHECK(!fm08_uefa_financial_world_acknowledge(owner,frame,sizeof *frame,epoch,frame->whole_event_sequence),"staleWorld cannotcreateaNEWretentionACK despite unchangedfinance");
    raw_saved->phase.status.result_calls--;raw_saved->retired_events--;raw_saved->event_sequence--;
    memcpy(bad,frame,sizeof *bad);bad->finance.years[0].cl_entry[0].amount_base++;
    CHECK(!fm08_uefa_financial_world_restore(owner,bad,sizeof *bad,epoch),"paidprice rewrite refuses beforeRuntime restore");
    memcpy(bad,frame,sizeof *bad);bad->abi=4;CHECK(!fm08_uefa_financial_world_restore(owner,bad,sizeof *bad,epoch),"unknownWorldversion guard");
    CHECK(!fm08_uefa_financial_world_entry(owner,epoch+1,&d)&&!d.events&&!d.credits,"staleepoch cannotsettle");
    CHECK(fm08_uefa_financial_world_restore(owner,frame,sizeof *frame,epoch)&&!fm08_uefa_financial_world_can_advance(owner,epoch),"load revokes annualarchiveACK");
    CHECK(fm08_uefa_financial_world_tv(owner,epoch,&d)&&!d.events&&!d.credits&&npaid==116,"restoredcompleteTV neverduplicates");
    CHECK(!memcmp(&frame->full.phase,&final->phase,sizeof final->phase)&&raw_saved->event_sequence==raw_events,"sportingphase stays exactactualrawframe");
    CHECK(fm08_uefa_financial_world_destroy(owner),"final ownerreleased heaponly");
    CHECK(read_file(argv[3],final,sizeof *final)&&final->annual_flags==7&&final->phase_season==2007,
        "actual C32 firstseason FULLqualifications flags7 earnedfield retained");
    native_objects(&api,final);memcpy(raw_saved,pending,sizeof *pending);context.partial_after=0;context.owner=0;
    /* These retained C32 frames came from distinct restore epochs. Rebase ONLY
       the owned pending frame epoch to the active frame, preserving earned108. */
    raw_saved->phase.status.world_epoch=final->phase.status.world_epoch;
    owner=fm08_uefa_financial_world_create(&ops,&api);context.owner=owner;
    CHECK(owner&&fm08_uefa_financial_world_enable(owner,final->phase.status.world_epoch),"fresh firstseason owner starts pending4");
    memcpy(raw_saved,final,sizeof *final);epoch=final->phase.status.world_epoch;
    context.partial_after=12;
    e=fm08_uefa_financial_world_entry(owner,epoch,&d);
    CHECK(!e&&d.events==15&&d.credits==12&&npaid==12,
        "first earnedactive7 entry begins once/freezes2/retains12 actualreceipts");
    CHECK(fm08_uefa_financial_world_export(owner,epoch,frame,sizeof *frame)&&frame->finance.year_count==1
        &&frame->finance.years[0].season==2007&&frame->finance.event_count==15
        &&frame->whole_event_sequence==final->event_sequence+15,"firstseason flags7 World includes finances once");
    context.partial_after=0;
    CHECK(fm08_uefa_financial_world_entry(owner,epoch,&d)&&d.events==60&&d.credits==60&&npaid==72,
        "firstseason partial entry resumes exact60 without directorigin exception");
    CHECK(!fm08_uefa_financial_world_tv(owner,epoch,&d)&&!d.events&&npaid==72,
        "actual active7 unfinishedphases cannotpayTV");
    CHECK(emit(argv[4],"financial-world-initial-active.bin",frame,sizeof *frame),"retain actual flags7 financialowner partialpacket");
    CHECK(fm08_uefa_financial_world_destroy(owner),"firstseason ownerreleased heaponly");
    printf("PASS %d native financial owner and baseline checks; OWNED ONLY no FM\n",checks);return 0;
}
