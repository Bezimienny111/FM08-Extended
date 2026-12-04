#include "Fm08UefaPrivateTransport.h"
#include "Fm08UefaPrivateModernOwner.h"
#include <windows.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>

typedef char transport_header_stays_24[(offsetof(fm08_uefa_private_transport_state,snapshot)==24)?1:-1];
typedef char transport_calendar_offset_64396[(offsetof(fm08_uefa_private_transport_state,calendar)==64396)?1:-1];
typedef char transport_capacity_72332[(sizeof(fm08_uefa_private_transport_state)==72332)?1:-1];

fm08_uefa_private_transport_state fm08_uefa_private_transport = {
    2, FM08_UEFA_PRIVATE_TRANSPORT_FULL_BYTES, 0, 0, 0, 0, {0}, {0}
};

// One current immutable calendar. Never borrow runtime/caller arrays or reopen
// native fixture-year files on a cache hit. World epochs revoke this key.
static struct {
    int valid,season;
    unsigned int epoch;
    int slots[3][36];
    complg_draw_t plans[3];
    fm08_uefa_calendar_snapshot calendar;
} calendar_cache;
static int cache_matches(const fm08_uefa_runtime_full_snapshot *s)
{
    return calendar_cache.valid&&calendar_cache.epoch==s->phase.status.world_epoch
        &&calendar_cache.season==s->phase_season&&!memcmp(calendar_cache.slots,s->phase.slot_uids,sizeof calendar_cache.slots)
        &&!memcmp(calendar_cache.plans,s->plans,sizeof calendar_cache.plans);
}
static int calendar_header(const fm08_uefa_calendar_snapshot *c,const fm08_uefa_runtime_full_snapshot *s)
{
    return c->abi==1&&c->bytes==sizeof *c&&c->season==s->phase_season&&c->count==396;
}

fm08_uefa_private_transport_state *__cdecl fm08_uefa_private_transport_address(void)
{ return &fm08_uefa_private_transport; }

int fm08_uefa_private_capture_with_api(void *save_gate,const fm08_uefa_private_capture_api *api)
{
    fm08_uefa_runtime_status status;
    fm08_uefa_runtime_full_snapshot captured,after;
    fm08_uefa_calendar_snapshot calendar;
    fm08_uefa_private_transport_state *t = &fm08_uefa_private_transport;
    volatile unsigned int *gate = (volatile unsigned int *)save_gate;
    int cup,has_calendar=0,cache_new=0;
    if (!gate || gate[1] != 1||!api||!api->ready||!api->status||!api->export_full) return 0; // UefaSaveBarrierPatch.Lock
    if (!api->ready()) return 0;
    api->status(&status);
    if (status.configured && status.world_mode == 1) return 2;
    if (!status.configured || status.world_mode != 2 || status.setup_status < 1
        || t->serial == LONG_MAX || InterlockedCompareExchange(&t->writing, 1, 0)) return 0;
    if (!api->export_full(&captured, sizeof captured)) {
        InterlockedExchange(&t->writing, 0); return 0;
    }
    if(captured.abi!=2||captured.bytes!=sizeof captured||captured.phase.abi!=1
        ||captured.phase.bytes!=sizeof captured.phase||captured.phase.status.world_epoch!=status.world_epoch
        ||captured.phase.status.world_mode!=2){InterlockedExchange(&t->writing,0);return 0;}
    for (cup = 0; cup < 3; ++cup) if (captured.phase.cards[cup].problem) {
        InterlockedExchange(&t->writing, 0); return 0;
    }
    memset(&calendar,0,sizeof calendar);
    if(captured.annual_flags==3){
        if(cache_matches(&captured)){
            memcpy(&calendar,&calendar_cache.calendar,sizeof calendar);has_calendar=1;
        }else if(api->calendar&&api->calendar(&captured,&calendar,sizeof calendar)==1&&calendar_header(&calendar,&captured)){
            has_calendar=cache_new=1;
        }
        // This is still the held native pre-save thread. A callback changing
        // ANY full event/world/phase/plan byte cannot publish a mixed capture,
        // including when calendar returned PENDING or invalid. No cache commit.
        if(!api->ready()||!api->export_full(&after,sizeof after)||memcmp(&captured,&after,sizeof after)){
            InterlockedExchange(&t->writing,0);return 0;
        }
    }
    if(cache_new){
        calendar_cache.valid=0;calendar_cache.epoch=captured.phase.status.world_epoch;calendar_cache.season=captured.phase_season;
        memcpy(calendar_cache.slots,captured.phase.slot_uids,sizeof calendar_cache.slots);
        memcpy(calendar_cache.plans,captured.plans,sizeof calendar_cache.plans);
        memcpy(&calendar_cache.calendar,&calendar,sizeof calendar);calendar_cache.valid=1;
    }
    memcpy(&t->snapshot,&captured,sizeof captured);
    if(has_calendar)memcpy(&t->calendar,&calendar,sizeof calendar);else memset(&t->calendar,0,sizeof t->calendar);
    t->abi=has_calendar?3:2;
    t->bytes=has_calendar?FM08_UEFA_PRIVATE_TRANSPORT_CALENDAR_BYTES:FM08_UEFA_PRIVATE_TRANSPORT_FULL_BYTES;
    t->epoch = captured.phase.status.world_epoch; t->watermark = captured.event_sequence;
    // Gate EventLow/High are written by this game-thread capture, never by an
    // asynchronous observer guessing how far the native runtime has advanced.
    gate[10] = t->watermark; gate[11] = 0;
    InterlockedIncrement(&t->serial); InterlockedExchange(&t->writing, 0);
    return 1;
}

static int native_calendar_bind(fm08_uefa_calendar_api *api)
{
    static const int uids[3]={1301394,1301396,99000001};
    int c;const unsigned char *owner;
    memset(api,0,sizeof *api);owner=*(const unsigned char *const *)0x01B1FAB8;
    if(!owner)return 0;
    // DB6EB0 constructs DA9950's calendar base at the owner itself. D521A0
    // instead returns owner+5F0's separate service, NOT this calendar root.
    api->abi=1;api->manager=owner;api->categories=*(const signed char *)0x01B1FB38;
    api->fixture_array_vtable=(void *)0x015FC378;api->year_array_vtable=(void *)0x015FC470;
    api->fixture_vtable=(void *)0x0152CFD0;api->past_fixture_vtable=(void *)0x0152CC74;api->short_date_vtable=(void *)0x0121A5BC;
    api->database=(void *)0x01B1ECD0;api->team_lookup=(uefa_team_lookup)0x00C21640;api->competition_lookup=(uefa_team_lookup)0x00C21500;
    for(c=0;c<3;++c)api->competitions[c]=api->competition_lookup(api->database,NULL,uids[c]);
    return 1;
}
static int __cdecl native_calendar(const fm08_uefa_runtime_full_snapshot *source,
    fm08_uefa_calendar_snapshot *output,unsigned int bytes)
{
    fm08_uefa_calendar_api api;int result;
    // These pinned bindings run only in the configured, hash-verified private
    // native process. Missing owned-fixture globals simply mean no calendar.
    __try {
        if(!native_calendar_bind(&api))return 0;
        result=fm08_uefa_read_phase_calendar(source,&api,output,bytes);
    }__except(EXCEPTION_EXECUTE_HANDLER){result=-1;}
    return result;
}
static int private_read_scores(const fm08_uefa_runtime_full_snapshot *source,int cup,
    fm08_uefa_score_archive *output,unsigned int bytes,fm08_uefa_score_archive_progress *progress)
{
    fm08_uefa_calendar_api calendar;fm08_uefa_score_api score;fm08_uefa_score_archive_api api;int result;
    if(!progress)return -1;memset(progress,0,sizeof *progress);
    __try {
        if(!native_calendar_bind(&calendar)){progress->reason=UEFA_ARCHIVE_MISSING_YEAR;return 0;}
        score.abi=1;score.database=calendar.database;
        score.team_lookup=(fm08_uefa_score_lookup)calendar.team_lookup;
        score.competition_lookup=(fm08_uefa_score_lookup)calendar.competition_lookup;
        memset(&api,0,sizeof api);api.calendar=&calendar;api.score=&score;
        // load_existing_year deliberately remainsNULL: DA9A80 may SAVE files.
        result=cup<0?fm08_uefa_read_score_archive(source,&api,output,bytes,progress)
            :fm08_uefa_read_phase_scores(source,cup,&api,output,bytes,progress);
    }__except(EXCEPTION_EXECUTE_HANDLER){progress->reason=UEFA_ARCHIVE_INVALID;result=-1;}
    return result;
}
int __cdecl fm08_uefa_private_score_archive(const fm08_uefa_runtime_full_snapshot *source,
    fm08_uefa_score_archive *output,unsigned int bytes,fm08_uefa_score_archive_progress *progress)
{return private_read_scores(source,-1,output,bytes,progress);}
int __cdecl fm08_uefa_private_phase_scores(const fm08_uefa_runtime_full_snapshot *source,int cup,
    fm08_uefa_score_archive *output,unsigned int bytes,fm08_uefa_score_archive_progress *progress)
{return cup>=0&&cup<3?private_read_scores(source,cup,output,bytes,progress):-1;}
static const fm08_uefa_private_capture_api native_api={fm08_uefa_runtime_ready,fm08_uefa_runtime_read_status,
    fm08_uefa_runtime_export_full,native_calendar};
int __cdecl fm08_uefa_private_capture(void *save_gate)
{int mode=fm08_uefa_private_world_mode();if(mode<0)return 0;return mode==2?fm08_uefa_private_modern_capture_now(save_gate)
    :mode?fm08_uefa_private_world_capture_now(save_gate):fm08_uefa_private_capture_with_api(save_gate,&native_api);}
#include "Fm08UefaPrivateLoad.h"
#include <stdlib.h>
typedef char world_options32[sizeof(fm08_uefa_private_world_options_state)==32?1:-1];
typedef char world_capture1072912[sizeof(fm08_uefa_private_world_transport_state)==1072912?1:-1];
typedef char world_payload32[offsetof(fm08_uefa_private_world_transport_state,snapshot)==32?1:-1];
fm08_uefa_private_world_options_state fm08_uefa_private_world_options={1,32,0,0,{0}};
fm08_uefa_private_world_transport_state fm08_uefa_private_world_capture={4,1072912,0,0,0,0,0,0,{0},{0}};
static fm08_uefa_financial_world *financial_owner;
static unsigned int sealed_flags;
static int options_sealed,initial_armed;
int __cdecl fm08_uefa_private_world_mode(void)
{
    fm08_uefa_private_world_options_state *o=&fm08_uefa_private_world_options;int i;
    if(o->abi!=1||o->bytes!=32||(o->flags!=0&&o->flags!=1&&o->flags!=3&&o->flags!=5&&o->flags!=7)||o->sealed<0||o->sealed>1)return -1;
    for(i=0;i<4;++i)if(o->reserved[i])return -1;
    if((o->sealed&&!options_sealed)||(options_sealed&&(!o->sealed||o->flags!=sealed_flags)))return -1;
    if(o->flags&4u)return fm08_uefa_private_modern_policy_ready()?2:-1;
    return (o->flags&1u)?1:0;
}
static int seal_options(void)
{
    int mode=fm08_uefa_private_world_mode();if(mode<0)return -1;
    if(!options_sealed){sealed_flags=fm08_uefa_private_world_options.flags;options_sealed=1;
        InterlockedExchange(&fm08_uefa_private_world_options.sealed,1);}
    return fm08_uefa_private_world_mode();
}
fm08_uefa_financial_world *__cdecl fm08_uefa_private_financial_world_owner(void)
{return fm08_uefa_private_world_mode()==1?financial_owner:NULL;}
static int __cdecl owner_export(void *ctx,fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{(void)ctx;return fm08_uefa_runtime_export_full(out,bytes);}
static int __cdecl owner_prepare(void *ctx,const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch)
{(void)ctx;return fm08_uefa_private_world_prepare_raw(p,bytes,epoch,0);}
static int __cdecl owner_prepare_initial(void *ctx,const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch)
{(void)ctx;return fm08_uefa_private_world_prepare_raw(p,bytes,epoch,1);}
static int __cdecl owner_finish(void *ctx,unsigned int epoch,unsigned int events)
{(void)ctx;return fm08_uefa_private_world_finish_raw(epoch,events);}
static void *__cdecl owner_comp(void *ctx,int uid)
{(void)ctx;return ((uefa_finance_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,uid);}
static int __cdecl owner_fresh(void *ctx,unsigned int epoch)
{
    fm08_uefa_runtime_status s;(void)ctx;fm08_uefa_runtime_read_status(&s);
    return initial_armed&&sealed_flags==3&&!fm08_uefa_private_world_load_control.active&&s.world_epoch==epoch;
}
static int __cdecl owner_load_ready(void *ctx,unsigned int epoch)
{(void)ctx;return fm08_uefa_private_world_load_ready(epoch);}
int __cdecl fm08_uefa_private_finance_bind(fm08_uefa_finance_api *out)
{
    fm08_uefa_finance_api api;if(!out)return 0;memset(&api,0,sizeof api);
    api.abi=1;api.database=(void *)0x01B1ECD0;api.team=(uefa_finance_lookup)0x00C21640;
    api.club=(uefa_finance_owner)0x00C7C7A0;api.nation=(uefa_finance_owner)0x00C7C7B0;
    api.qualification=(uefa_finance_team_record)0x00D6E1B0;api.stats_row=(uefa_finance_team_record)0x00D42B30;
    api.parameter=(uefa_finance_parameter)0x00D42AE0;api.convert=(uefa_finance_convert)0x00F599C0;
    api.pay=(uefa_finance_native_credit)0x00D6F310;api.comp_vtable=(void *)0x015F6D4C;
    api.league_vtable=(void *)0x015FF21C;api.cup_vtable=(void *)0x015F6914;
    api.finance_vtable=(void *)0x015994B4;
    api.stats_vtable=(void *)0x015F040C; /* pinned D51E00 COMP_STATS constructor */
    *out=api;return 1;
}
int __cdecl fm08_uefa_private_native_calendar(const fm08_uefa_runtime_full_snapshot *p,fm08_uefa_calendar_snapshot *out,unsigned int bytes)
{return native_calendar(p,out,bytes);}
static int create_owner(void)
{
    fm08_uefa_finance_api api;fm08_uefa_financial_world_ops ops;
    if(financial_owner)return 1;memset(&ops,0,sizeof ops);
    if(!fm08_uefa_private_finance_bind(&api))return 0;
    ops.abi=1;ops.export_raw=owner_export;ops.prepare_restore_raw=owner_prepare;
    ops.prepare_restore_initial=owner_prepare_initial;ops.finish_load=owner_finish;ops.resolve_comp=owner_comp;
    ops.fresh=owner_fresh;ops.load_ready=owner_load_ready;
    financial_owner=fm08_uefa_financial_world_create(&ops,&api);return financial_owner!=NULL;
}
int __cdecl fm08_uefa_private_world_bootstrap_before_setup(void)
{
    int mode=seal_options();if(mode<=0)return mode;
    if(mode==2)return fm08_uefa_private_modern_before_setup();
    if(!create_owner())return -1;
    if(!fm08_uefa_private_world_load_control.active&&!initial_armed){
        if(sealed_flags!=3||!fm08_uefa_runtime_enable_initial_qualifying())return -1;
        initial_armed=1;
    }return 1;
}
int __cdecl fm08_uefa_private_world_bootstrap_after_setup(void)
{
    fm08_uefa_runtime_full_snapshot *raw;fm08_uefa_runtime_status status;int mode=fm08_uefa_private_world_mode(),result;
    if(mode==2)return fm08_uefa_private_modern_after_setup();
    if(mode<=0)return mode;if(!financial_owner)return -1;
    if(fm08_uefa_private_world_load_control.active)return 1;
    fm08_uefa_runtime_read_status(&status);raw=malloc(sizeof *raw);if(!raw)return -1;
    result=fm08_uefa_runtime_export_full(raw,sizeof *raw);
    if(!result||raw->phase_season<1900){free(raw);return 1;} // canonical common year not bound yet
    free(raw);return fm08_uefa_financial_world_enable(financial_owner,status.world_epoch)?1:-1;
}
int __cdecl fm08_uefa_private_world_begin_load(unsigned int epoch)
{
    int mode=seal_options();if(!epoch)return 0;
    if(mode==2)return fm08_uefa_private_modern_begin_load(epoch);
    if(mode!=1)return 0;
    if(financial_owner&&!fm08_uefa_financial_world_destroy(financial_owner))return 0;
    financial_owner=NULL;initial_armed=0;return create_owner();
}
static int __cdecl native_world_export(fm08_uefa_world_snapshot *out,unsigned int bytes,unsigned int epoch)
{return financial_owner&&fm08_uefa_financial_world_export(financial_owner,epoch,out,bytes);}
static const fm08_uefa_private_world_capture_api native_world_api={fm08_uefa_runtime_ready,
    fm08_uefa_runtime_read_status,native_world_export,native_calendar};
int fm08_uefa_private_world_capture_with_api(void *save_gate,const fm08_uefa_private_world_capture_api *api)
{
    fm08_uefa_runtime_status status;fm08_uefa_world_snapshot *captured,*after;
    fm08_uefa_calendar_snapshot calendar;fm08_uefa_private_world_transport_state *t=&fm08_uefa_private_world_capture;
    volatile unsigned int *gate=save_gate;int has_calendar=0,cache_new=0,result=0;
    if(!gate||gate[1]!=1||!api||!api->ready||!api->status||!api->export_world||!api->ready())return 0;
    api->status(&status);if(status.configured&&status.world_mode==1)return 2;
    if(!status.configured||status.world_mode!=2||status.setup_status<1||t->serial==LONG_MAX
        ||InterlockedCompareExchange(&t->writing,1,0))return 0;
    captured=malloc(sizeof *captured);after=malloc(sizeof *after);
    if(!captured||!after||!api->export_world(captured,sizeof *captured,status.world_epoch)
        ||!fm08_uefa_world_validate(captured,status.world_epoch))goto done;
    memset(&calendar,0,sizeof calendar);
    if((captured->full.annual_flags&3u)==3u){
        if(cache_matches(&captured->full)){memcpy(&calendar,&calendar_cache.calendar,sizeof calendar);has_calendar=1;}
        else if(api->calendar&&api->calendar(&captured->full,&calendar,sizeof calendar)==1
            &&calendar_header(&calendar,&captured->full)){has_calendar=cache_new=1;}
    }
    // Always compare complete World (including prices and partial receipts),
    // also while initial-pending or calendar unavailable. Never publish a mix.
    if(!api->ready()||!api->export_world(after,sizeof *after,status.world_epoch)||memcmp(captured,after,sizeof *after))goto done;
    if(cache_new){calendar_cache.valid=0;calendar_cache.epoch=captured->epoch;calendar_cache.season=captured->phase_season;
        memcpy(calendar_cache.slots,captured->full.phase.slot_uids,sizeof calendar_cache.slots);
        memcpy(calendar_cache.plans,captured->full.plans,sizeof calendar_cache.plans);
        memcpy(&calendar_cache.calendar,&calendar,sizeof calendar);calendar_cache.valid=1;}
    memcpy(&t->snapshot,captured,sizeof *captured);
    if(has_calendar)memcpy(&t->calendar,&calendar,sizeof calendar);else memset(&t->calendar,0,sizeof t->calendar);
    t->abi=4;t->bytes=sizeof *t;t->epoch=captured->epoch;t->watermark=captured->whole_event_sequence;
    t->flags=(unsigned int)has_calendar;t->reserved=0;gate[10]=t->watermark;gate[11]=0;
    InterlockedIncrement(&t->serial);result=1;
 done:free(after);free(captured);InterlockedExchange(&t->writing,0);return result;
}
int __cdecl fm08_uefa_private_world_capture_now(void *gate)
{int mode=fm08_uefa_private_world_mode();return mode==2?fm08_uefa_private_modern_capture_now(gate)
    :mode==1?fm08_uefa_private_world_capture_with_api(gate,&native_world_api):0;}
int __cdecl fm08_uefa_private_world_export_full(fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{
    fm08_uefa_world_snapshot *world;fm08_uefa_runtime_status status;int ok=0;
    if(fm08_uefa_private_world_mode()==2)return fm08_uefa_private_modern_export_full(out,bytes);
    if(!out||bytes!=sizeof *out||fm08_uefa_private_world_mode()!=1||!financial_owner)return 0;
    world=malloc(sizeof *world);if(!world)return 0;fm08_uefa_runtime_read_status(&status);
    if(fm08_uefa_financial_world_export(financial_owner,status.world_epoch,world,sizeof *world)){memcpy(out,&world->full,sizeof *out);ok=1;}
    free(world);return ok;
}
int __cdecl fm08_uefa_private_world_capture_full(fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{
    unsigned int gate[16]={1,1};fm08_uefa_private_world_transport_state *t=&fm08_uefa_private_world_capture;
    long serial;if(fm08_uefa_private_world_mode()==2)return fm08_uefa_private_modern_capture_full(out,bytes);
    if(!out||bytes!=sizeof *out||fm08_uefa_private_world_capture_now(gate)!=1)return 0;
    serial=t->serial;if(t->writing||serial<=0)return 0;memcpy(out,&t->snapshot.full,sizeof *out);
    return !t->writing&&serial==t->serial&&out->phase.status.world_epoch==t->epoch&&out->event_sequence==t->watermark;
}
int __cdecl fm08_uefa_private_world_ack_qualifying(const fm08_uefa_qualifying_state *history,
    unsigned int bytes,unsigned int epoch,unsigned int aggregate)
{
    fm08_uefa_world_snapshot *world;int ok=0;
    if(fm08_uefa_private_world_mode()==2)return fm08_uefa_private_modern_ack_qualifying(history,bytes,epoch,aggregate);
    if(!history||bytes!=sizeof *history||!financial_owner||fm08_uefa_private_world_mode()!=1)return 0;
    world=malloc(sizeof *world);if(!world)return 0;
    // Trusted annual owner invokes ONLY after exact immutable World retention
    // receipt. This is not an unpaired physical .uefa write acknowledgement.
    if(fm08_uefa_financial_world_export(financial_owner,epoch,world,sizeof *world)
        &&world->whole_event_sequence==aggregate&&!memcmp(history,&world->full.annual,sizeof *history)
        &&fm08_uefa_financial_world_acknowledge(financial_owner,world,sizeof *world,epoch,aggregate))
        ok=fm08_uefa_runtime_acknowledge_qualifying(history,bytes,epoch,aggregate-world->finance_event_count);
    free(world);return ok;
}
int __cdecl fm08_uefa_private_world_retain_full(const fm08_uefa_runtime_full_snapshot *retained,
    unsigned int bytes,unsigned int epoch,unsigned int aggregate)
{
    fm08_uefa_world_snapshot *world;int ok=0;
    if(fm08_uefa_private_world_mode()==2)return fm08_uefa_private_modern_retain_full(retained,bytes,epoch,aggregate);
    if(!retained||bytes!=sizeof *retained||!financial_owner||fm08_uefa_private_world_mode()!=1)return 0;
    world=malloc(sizeof *world);if(!world)return 0;
    if(fm08_uefa_financial_world_export(financial_owner,epoch,world,sizeof *world)
        &&world->whole_event_sequence==aggregate&&fm08_uefa_loaded_state_equal(retained,&world->full))
        ok=fm08_uefa_financial_world_acknowledge(financial_owner,world,sizeof *world,epoch,aggregate);
    free(world);return ok;
}
