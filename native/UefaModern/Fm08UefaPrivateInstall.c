#include "Fm08UefaPrivateInstall.h"
#include "Fm08UefaRuntime.h"
#include "Fm08UefaStage.h"
#include "Fm08UefaPrivateLoad.h"
#include "Fm08UefaPrivateTransport.h"
#include "Fm08UefaAnnualBoundary.h"
#include "Fm08UefaCoefficientRollover.h"
#include "Fm08UefaPrivateModernOwner.h"
#include "Fm08UefaPickerNative.h"
#include "Fm08UefaPickerTransport.h"
#include "Fm08UefaAllocationNative.h"
#include "Fm08UefaAllocationTransport.h"
#include "Fm08UefaPhaseDisplayNative.h"
#include "Fm08UefaPhaseDisplay.h"
#include "Fm08UefaSummaryNative.h"
#include "Fm08UefaSummaryTransport.h"
#include "Fm08UefaDomesticRulesNative.h"
#include "Fm08UefaDomesticRules.h"
#include "Fm08UefaMenu.h"
#include "Fm08UefaHistory.h"
#include "Fm08UefaSuperCupBinding.h"
#include "Fm08UefaClubInfo.h"
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#ifdef FM08_PRIVATE_RANKINFO
#include "../ClubReputationObserver/AnnualRankInfo/ReputationRankInfoNative.h"
#include "../ClubReputationObserver/AnnualRankInfo/ReputationRankInfoInstall.h"
#include "../ClubReputationObserver/AnnualRankInfo/ReputationRankInfoConstructor.h"
#endif
#ifdef FM08_PRIVATE_NEWGEN_OBSERVATION
#include "../NewgenRoleShaping/FactoryObserverInstall.h"
#endif
#ifdef FM08_PRIVATE_AI_OBSERVATION
#include "../AiDecisionDiagnostics/DecisionInstall.h"
#endif
#ifdef FM08_PRIVATE_DOMESTIC_PERMIT
#include "../EnglandDomesticPermit/DomesticPermitInstall.h"
int fm08_private_domestic_permit_install_result;
static int __cdecl permit_trial_acquire(void)
{
    const fm08_uefa_private_modern_load_state *load=&fm08_uefa_private_modern_load_control;
    fm08_uefa_runtime_status state;
    if(!fm08_ai_observation_acquire())return 0;
    fm08_uefa_runtime_read_status(&state);
    if(load->phase==7 && !load->active && load->result==1 && load->has_companion==1
        && load->generation==fm08_ai_control.generation && load->token==fm08_ai_control.world_token
        && state.world_epoch==load->epoch && state.world_mode==2 && !state.last_error
        && fm08_uefa_private_world_mode()==2 && fm08_uefa_runtime_ready())return 1;
    fm08_ai_observation_release();return 0;
}
#endif
#include <intrin.h>

typedef unsigned char byte;
typedef void *(__fastcall *xml_value)(void *, void *, unsigned int);
typedef int (__fastcall *xml_byte)(void *, void *);
static int installed;
static unsigned int phase_pump_epoch;
static int phase_pump_year;
static int initial_pump_active;
static unsigned int initial_pump_epoch;
static int initial_pump_year;
static volatile long annual_hold_logged;
static volatile long stage_payment_busy;
static unsigned int financial_game_thread;
static volatile LONG stage_fallback_worker_queries[3]; // diagnostic only; no native/world mutation
static volatile long coefficient_projection_busy;
static const void *initial_seed_building;
static unsigned int initial_seed_building_thread;
static const void *preloaded_rollover_seed;
static unsigned int preloaded_rollover_epoch,preloaded_wait_epoch;
static fm08_uefa_coefficient_roll_original native_coefficient_roll;
// Prefix ABI is deliberately identical in World3/World4 load controls. Copy
// ONLY its 64 bytes; the large restore object is always addressed by its own
// typed branch, never by casting one version's archive to another version.
typedef struct {
    unsigned int abi,bytes;long phase;unsigned int generation,active,thread,epoch,token,date;
    long begin_decision,prestate_decision,finish_decision;
    unsigned int path_chars;int result;unsigned int expected_events,has_companion;
} financial_load_header;
typedef char financial_load_header64[sizeof(financial_load_header)==64?1:-1];
typedef char financial_load_result52[offsetof(financial_load_header,result)==52?1:-1];
typedef char financial_load_events56[offsetof(financial_load_header,expected_events)==56?1:-1];
typedef char financial_load_companion60[offsetof(financial_load_header,has_companion)==60?1:-1];
typedef char financial_load_legacy_tail[offsetof(financial_load_header,result)==offsetof(fm08_uefa_private_world_load_state,result)
    &&offsetof(financial_load_header,expected_events)==offsetof(fm08_uefa_private_world_load_state,expected_events)
    &&offsetof(financial_load_header,has_companion)==offsetof(fm08_uefa_private_world_load_state,has_companion)?1:-1];
typedef char financial_load_modern_tail[offsetof(financial_load_header,result)==offsetof(fm08_uefa_private_modern_load_state,result)
    &&offsetof(financial_load_header,expected_events)==offsetof(fm08_uefa_private_modern_load_state,expected_events)
    &&offsetof(financial_load_header,has_companion)==offsetof(fm08_uefa_private_modern_load_state,has_companion)?1:-1];
typedef struct {financial_load_header h;const fm08_uefa_runtime_full_snapshot *full;int image_valid;} financial_load_view;
static int financial_load_read(financial_load_view *v)
{
    int mode=fm08_uefa_private_world_mode();if(!v)return 0;memset(v,0,sizeof *v);
    if(mode==1){
        const fm08_uefa_private_world_load_state *l=&fm08_uefa_private_world_load_control;
        if(l->abi!=4||l->bytes!=sizeof *l)return 0;memcpy(&v->h,l,sizeof v->h);v->full=&l->restore.full;
        v->image_valid=l->restore.abi==3&&l->restore.bytes==sizeof l->restore&&l->restore.flags==1&&!l->restore.reserved
            &&l->restore.epoch==l->epoch&&l->restore.whole_event_sequence==l->expected_events
            &&l->restore.phase_season==l->restore.full.phase_season;
    }else if(mode==2){
        const fm08_uefa_private_modern_load_state *l=&fm08_uefa_private_modern_load_control;
        if(l->abi!=5||l->bytes!=sizeof *l)return 0;memcpy(&v->h,l,sizeof v->h);v->full=&l->restore.full;
        v->image_valid=l->restore.abi==4&&l->restore.bytes==sizeof l->restore&&l->restore.flags==2&&!l->restore.reserved
            &&l->restore.epoch==l->epoch&&l->restore.whole_event_sequence==l->expected_events
            &&l->restore.phase_season==l->restore.full.phase_season;
    }else return 0;
    return 1;
}
static void (__fastcall *native_seed_access_update)(void *,void *,unsigned int);
static int initial_fresh_ready(void);
static int initial_owner_and_pump(void *);
static int __cdecl apply_projection(const fm08_uefa_runtime_full_snapshot *,unsigned int);

// EXACT existing PrivateLoad token/date/yield bindings, not new engine guesses.
static unsigned int __cdecl annual_token(void){return *(const unsigned int *)0x01911160;}
static unsigned int __cdecl annual_date(void){return *(const unsigned int *)0x01B1EE14;}
static void __cdecl annual_yield(void){Sleep(10);}
static int __cdecl boundary_export(fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{
    int mode=fm08_uefa_private_world_mode();
    return mode<0?0:mode?fm08_uefa_private_world_export_full(out,bytes):fm08_uefa_runtime_export_full(out,bytes);
}
static int __cdecl boundary_ack(const fm08_uefa_qualifying_state *history,unsigned int bytes,unsigned int epoch,unsigned int whole)
{
    int mode=fm08_uefa_private_world_mode();
    return mode<0?0:mode?fm08_uefa_private_world_ack_qualifying(history,bytes,epoch,whole)
        :fm08_uefa_runtime_acknowledge_qualifying(history,bytes,epoch,whole);
}
static int __cdecl initialize_selected(const fm08_uefa_coefficient_request *rows,int count,int season,
    fm08_uefa_coefficient_receipt *output,unsigned int bytes)
{
    static const fm08_uefa_coefficient_api api={1,(void *)0x01B1ECD0,
        (fm08_uefa_coefficient_lookup)0x00C21640,(fm08_uefa_coefficient_lookup)0x00C21520,
        (fm08_uefa_coefficient_getter)0x00C600B0,fm08_uefa_coefficient_binding_valid};
    fm08_uefa_coefficient_progress progress;int result;
    result=fm08_uefa_coefficient_init_selected(&api,season,rows,count,output,bytes,&progress);
    if(result!=1)fm08_uefa_private_log("UEFA coefficient initialization HELD: season%d result%d stage%d UID%d calls%d created%d; no zero fallback\n",
        season,result,progress.stage,progress.failed_uid,progress.create_calls,progress.created_count);
    return result;
}
static const fm08_uefa_annual_boundary_api annual_api={annual_token,annual_date,annual_yield,
    boundary_export,boundary_ack,
    fm08_uefa_runtime_prepare_seeded_qualifying,fm08_uefa_game_rng,(void *)0x01B212B8,
    fm08_uefa_private_log,fm08_uefa_runtime_ready,fm08_uefa_runtime_prepare_initial_qualifying,initialize_selected,
    fm08_uefa_private_score_archive,apply_projection};
__declspec(noreturn) static void annual_hold(int reason,int uid,int year)
{
    fm08_uefa_annual_boundary_state *s=&fm08_uefa_annual_boundary_control;
    s->result=reason;InterlockedExchange(&s->active,1);InterlockedExchange(&s->phase,reason);
    if(!InterlockedCompareExchange(&annual_hold_logged,1,0))fm08_uefa_private_log(
        "UEFA annual renewal HELD before D648F0: cup%d year%d reason%d. No native clear/year/setup/build; no automatic next-day retry. Close this fresh private test manually.\n",
        uid,year,reason);
    // This native void caller has no verified failure return or automatic retry.
    // Preserve its whole entry context by never returning a false success.
    for(;;)Sleep(10);
}
#ifdef FM08_PRIVATE_RANKINFO
__declspec(noreturn) static void __cdecl rankinfo_native_hold(int reason,int kind)
{annual_hold(reason,kind,0);}
#endif
const void *__cdecl fm08_uefa_private_existing_eur_seed(const void *inline_byte_list)
{
    static const byte getter[]={0x8A,0x44,0x24,4,0x84,0xC0,0x7C,0x11,0x3A,0x41,8,0x7D,0x0C,0x8B,0x49,4,0x0F,0xBE,0xC0,0x8B,4,0x81,0xC2,4,0};
    const byte *list=inline_byte_list,*seed=NULL,*items[127];const void *const *data;const void *const *vt;
    int count,i,found=0;
    __try {
        if(!list)return NULL;vt=*(const void *const *const *)list;count=(signed char)list[8];
        data=*(const void *const *const *)(list+4);
        if(!vt||!vt[11]||memcmp(vt[11],getter,sizeof getter)||count<1||count>127||!data)return NULL;
        for(i=0;i<count;++i)items[i]=data[i];
        for(i=0;i<count;++i){const byte *wrapper=items[i],*states,*candidate;
            if(!wrapper)return NULL;if(wrapper[0x2D]!=5)continue;states=*(const byte *const *)(wrapper+0x28);
            if(!states)continue;candidate=*(const byte *const *)(states+0x60);
            if(candidate&&*(const unsigned int *)candidate==0x0160E5E4u){seed=candidate;++found;}
        }
        if(found!=1||*(const unsigned int *)(seed+0x54)!=0x0160E568u||*(const short *)(seed+0x5C)!=53)return NULL;
        if(*(const void *const *const *)list!=vt||*(const void *const *const *)(list+4)!=data||(signed char)list[8]!=count)return NULL;
        for(i=0;i<count;++i)if(items[i]!=data[i])return NULL;
        return seed;
    }__except(EXCEPTION_EXECUTE_HANDLER){return NULL;}
}
typedef struct {
    const fm08_uefa_private_projection_api *api;const fm08_uefa_runtime_full_snapshot *source;
    unsigned int generation,token,date;fm08_uefa_runtime_full_snapshot *scratch;
} private_projection_context;
static int projection_coherent(private_projection_context *c)
{
    const fm08_uefa_private_projection_api *a=c->api;const fm08_uefa_annual_boundary_state *s=&fm08_uefa_annual_boundary_control;
    return coefficient_projection_busy==1&&a->binding_valid(a->context)==1&&a->on_game_thread(a->context)==1
        &&a->selected_ready(a->context)==1&&!a->loading(a->context)&&a->token(a->context)==c->token&&a->date(a->context)==c->date
        &&s->abi==2&&s->bytes==sizeof *s&&s->enabled==1&&s->active==1&&s->phase==1&&s->decision==6&&!s->result
        &&s->generation==c->generation&&s->world_token==c->token&&s->date==c->date&&!s->initial_cl_holder_uid
        &&s->epoch==c->source->phase.status.world_epoch&&s->events==c->source->event_sequence
        &&s->source_year==c->source->phase_season&&s->target_year==s->source_year+(c->source->annual_flags==4?0:1)
        &&!memcmp(&s->captured,c->source,sizeof *c->source)
        &&a->export_full(a->context,c->scratch,sizeof *c->scratch)==1&&!memcmp(c->scratch,c->source,sizeof *c->source);
}
static int __cdecl projection_held(void *raw,unsigned int epoch,unsigned int token,int season)
{private_projection_context *c=raw;return epoch==c->source->phase.status.world_epoch&&token==c->token&&season==c->source->phase_season&&projection_coherent(c);}
static int __cdecl projection_owner_held(void *raw,const fm08_uefa_runtime_full_snapshot *source,unsigned int generation,unsigned int serial)
{private_projection_context *c=raw;return serial&&generation==c->generation&&!memcmp(source,c->source,sizeof *source)&&projection_coherent(c);}
static const void *__cdecl projection_seed(void *raw){private_projection_context *c=raw;return c->api->canonical_seed(c->api->context);}
static unsigned int __cdecl projection_token(void *raw){private_projection_context *c=raw;return c->api->token(c->api->context);}
static int __cdecl projection_export(void *raw,fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{private_projection_context *c=raw;return c->api->export_full(c->api->context,out,bytes);}
static void __cdecl projection_log(void *raw,int reason,int detail)
{private_projection_context *c=raw;c->api->log(c->api->context,reason,detail);}
static void __cdecl projection_hold(void *raw,int reason,int detail)
{private_projection_context *c=raw;c->api->hold(c->api->context,reason,detail);}
static int __cdecl projection_write(void *raw,void *dst,const void *src,unsigned int bytes,int rollback)
{private_projection_context *c=raw;return c->api->native.write(c->api->native.context,dst,src,bytes,rollback);}
static int __cdecl projection_sort(void *raw,void **rows,int count)
{private_projection_context *c=raw;return c->api->native.sort_shadow(c->api->native.context,rows,count);}
int __cdecl fm08_uefa_private_projection_with_api(const fm08_uefa_runtime_full_snapshot *source,unsigned int generation,
    const fm08_uefa_private_projection_api *a)
{
    private_projection_context c;fm08_uefa_coefficient_owner_api owner;int result=-1;
    if(!source||!generation||!a||a->abi!=1||!a->binding_valid||!a->on_game_thread||!a->selected_ready||!a->loading
        ||!a->token||!a->date||!a->export_full||!a->canonical_seed||!a->log||!a->hold)return -1;
    if(InterlockedCompareExchange(&coefficient_projection_busy,1,0))return -1;
    memset(&c,0,sizeof c);c.api=a;c.source=source;c.generation=generation;c.scratch=malloc(sizeof *c.scratch);
    __try {if(c.scratch){c.token=a->token(a->context);c.date=a->date(a->context);
        if(c.token&&c.date&&projection_coherent(&c)){
            memset(&owner,0,sizeof owner);owner.abi=1;owner.context=&c;owner.projection=a->native;
            owner.projection.euro_seed=(void *)a->canonical_seed(a->context);owner.projection.context=&c;
            owner.projection.held=projection_held;owner.projection.write=a->native.write?projection_write:NULL;
            owner.projection.sort_shadow=a->native.sort_shadow?projection_sort:NULL;
            owner.canonical_seed=projection_seed;owner.token=projection_token;owner.export_full=projection_export;
            owner.held=projection_owner_held;owner.log=projection_log;owner.hold=projection_hold;
            result=fm08_uefa_coefficient_owner_process(source,generation,&owner);
            if((result==1||result==2)&&!projection_coherent(&c))result=-1;
        }
    }}__except(EXCEPTION_EXECUTE_HANDLER){result=-1;}
    free(c.scratch);InterlockedExchange(&coefficient_projection_busy,0);return result;
}
static int __cdecl production_projection_binding(void *unused)
{
    static const byte club[]={0x8B,0x44,0x24,4,0x83,0xF8,0xFF,0x74,0x0C,0x89,0x44,0x24,4,0x8B,0x49,0x10,0xE9,0x6B,0x11,0,0,0x33,0xC0,0xC2,4,0};
    static const byte nation[]={0x8B,0x44,0x24,4,0x83,0xF8,0xFF,0x74,0x0C,0x89,0x44,0x24,4,0x8B,0x49,0x30,0xE9,0x0B,0xD1,0xFF,0xFF,0x33,0xC0,0xC2,4,0};
    static const byte team[]={0xE9,0xBB,0xBF,0xFF,0xFF};int valid=0;(void)unused;
    static const byte sort[]={0x8B,0x44,0x24,0x08,0x81,0xEC,0,1,0,0,0x83,0xF8,2,0x0F,0x82,0x69,2,0,0,0x55,0x8B,0xAC,0x24,0x10,1,0,0,0x85,0xED,0x0F,0x84,0x58};
    static const byte compare[]={0x8B,0x44,0x24,4,0x8B,8,0x8B,0x54,0x24,8,0xD9,0x41,0x10,0x8B,0x12,0xD8,0x5A,0x10,0xDF,0xE0,0xF6,0xC4,0x41,0x75,6,0xB8,0xFF,0xFF,0xFF,0xFF,0xC3,
        0xD9,0x41,0x10,0xD8,0x5A,0x10,0xDF,0xE0,0xF6,0xC4,5,0x7A,6,0xB8,1,0,0,0,0xC3,0x33,0xC0,0xC3};
    __try {valid=!memcmp((const void *)0x00C1D4C0,club,sizeof club)&&!memcmp((const void *)0x00C21520,nation,sizeof nation)
        &&!memcmp((const void *)0x00C21640,team,sizeof team)&&!memcmp((const void *)0x0112F3C0,sort,sizeof sort)
        &&!memcmp((const void *)0x00E1B9A0,compare,sizeof compare);}
    __except(EXCEPTION_EXECUTE_HANDLER){valid=0;}return valid;
}
static int __cdecl production_projection_thread(void *unused){(void)unused;return financial_game_thread&&financial_game_thread==GetCurrentThreadId();}
static int __cdecl production_projection_ready(void *unused){int mode=fm08_uefa_private_world_mode();(void)unused;return (mode==1||mode==2)&&fm08_uefa_runtime_ready();}
static int __cdecl production_projection_loading(void *unused){(void)unused;return fm08_uefa_private_load_control.active||fm08_uefa_private_world_load_control.active
    ||fm08_uefa_private_modern_load_control.active||fm08_uefa_private_modern_load_control.phase<0
    ||fm08_uefa_private_load_control.phase<0||fm08_uefa_private_world_load_control.phase<0;}
static unsigned int __cdecl production_projection_token(void *unused){(void)unused;return annual_token();}
static unsigned int __cdecl production_projection_date(void *unused){(void)unused;return annual_date();}
static int __cdecl production_projection_export(void *unused,fm08_uefa_runtime_full_snapshot *out,unsigned int bytes){(void)unused;return boundary_export(out,bytes);}
static const void *__cdecl production_projection_seed(void *unused){(void)unused;return fm08_uefa_private_existing_eur_seed((const void *)0x01B1FABC);}
static void __cdecl production_projection_log(void *unused,int reason,int detail){(void)unused;fm08_uefa_private_log("UEFA coefficient owner HELD: reason%d projectionResult%d; no native rollover fallback\n",reason,detail);}
static void __cdecl production_projection_hold(void *unused,int reason,int detail){(void)unused;(void)detail;annual_hold(reason,0,fm08_uefa_annual_boundary_control.source_year);}
static int __cdecl production_projection_sort(void *unused,void **rows,int count)
{
    typedef int (__cdecl *compare_t)(const void *,const void *);
    typedef void (__cdecl *sort_t)(void *,size_t,size_t,compare_t);
    (void)unused;if(!rows||count<1||count>64)return 0;
    // ONLY caller-owned shadow pointer arrays; no native array is passed.
    ((sort_t)0x0112F3C0)(rows,(size_t)count,sizeof(void *),(compare_t)0x00E1B9A0);return 1;
}
static int __cdecl apply_projection(const fm08_uefa_runtime_full_snapshot *source,unsigned int generation)
{
    static const fm08_uefa_private_projection_api a={1,NULL,production_projection_binding,production_projection_thread,
        production_projection_ready,production_projection_loading,production_projection_token,production_projection_date,
        production_projection_export,production_projection_seed,
        {1,(void *)0x01B1ECD0,NULL,NULL,(fm08_uefa_projection_lookup)0x00C21640,
            (fm08_uefa_projection_lookup)0x00C1D4C0,(fm08_uefa_projection_lookup)0x00C21520,NULL,NULL,production_projection_sort},
        production_projection_log,production_projection_hold};
    return fm08_uefa_private_projection_with_api(source,generation,&a);
}
typedef struct {
    fm08_uefa_coefficient_load_api api;
    fm08_uefa_runtime_full_snapshot scratch;
    unsigned int final_readback;
} private_coefficient_load_context;
static unsigned int coefficient_load_generation;
static int __cdecl coefficient_next_rollover(void *unused)
{
    const byte *seed=production_projection_seed(NULL);int year;(void)unused;
    if(!seed)return 0;year=*(const unsigned short *)(seed+0x1E);
    return year>=1901&&year<=2201?year:0;
}
static int __cdecl coefficient_load_attest(void *raw,const fm08_uefa_coefficient_load_api *a)
{
    private_coefficient_load_context *c=raw;
    financial_load_view view;const financial_load_header *s=&view.h;
    if(!financial_load_read(&view)||!view.image_valid)return 0;
    return a==&c->api&&coefficient_projection_busy==1&&production_projection_binding(NULL)==1
        &&fm08_uefa_runtime_ready()&&s->active==1&&s->phase==7&&s->thread==GetCurrentThreadId()
        &&s->generation==a->load_generation&&s->epoch==a->epoch&&s->token==a->owner_token&&s->date==a->date
        &&s->has_companion==1&&s->begin_decision==1&&s->prestate_decision==1
        &&(s->finish_decision==0||(c->final_readback==1&&s->finish_decision==2))
        &&s->expected_events==view.full->event_sequence&&a->source==view.full
        &&a->epoch==a->source->phase.status.world_epoch&&annual_token()==a->owner_token&&annual_date()==a->date
        &&coefficient_next_rollover(NULL)==a->next_rollover_year
        &&boundary_export(&c->scratch,sizeof c->scratch)==1&&fm08_uefa_loaded_state_equal(&c->scratch,a->source);
}
static int __cdecl coefficient_load_held(void *raw,unsigned int epoch,unsigned int token,int season)
{
    private_coefficient_load_context *c=raw;
    return epoch==c->api.epoch&&token==c->api.owner_token
        &&(season==c->api.source->phase_season||season==c->api.next_rollover_year-1)
        &&coefficient_load_attest(c,&c->api);
}
static const void *__cdecl coefficient_load_seed(void *raw){(void)raw;return production_projection_seed(NULL);}
static int __cdecl coefficient_load_export(void *raw,fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{(void)raw;return boundary_export(out,bytes);}
static int __cdecl coefficient_loaded_owner_held(void *raw,const fm08_uefa_runtime_full_snapshot *source,unsigned int generation,unsigned int serial)
{
    private_coefficient_load_context *c=raw;(void)generation;(void)serial;
    return !memcmp(source,c->api.source,sizeof *source)&&coefficient_load_attest(c,&c->api);
}
static void __cdecl coefficient_load_log(void *raw,int reason,int detail)
{(void)raw;fm08_uefa_private_log("UEFA matched-load coefficient result%d detail%d; native histories are not appended\n",reason,detail);}
static void __cdecl coefficient_load_hold(void *raw,int reason,int detail)
{(void)raw;coefficient_load_log(NULL,reason,detail);for(;;)Sleep(10);}
// Called only by the EXISTING native WorldLoad phase7 wait. No attach endpoint,
// archive file rewrite or artificial season/final is introduced here.
int __cdecl fm08_uefa_private_coefficient_load_service(unsigned int action)
{
    fm08_uefa_coefficient_owner_state *s=&fm08_uefa_coefficient_owner_control;
    financial_load_view view;const financial_load_header *load=&view.h;
    private_coefficient_load_context *c;int result=-1;
    if(!s->enabled)return 1; // older private/owned World mode remains unchanged
    if(action>1||s->enabled!=1||s->abi!=2||s->bytes!=sizeof *s)return -1;
    if(!financial_load_read(&view)||!view.image_valid)return -1;
    if(InterlockedCompareExchange(&coefficient_projection_busy,1,0))return -1;
    c=calloc(1,sizeof *c);
    if(c){
        fm08_uefa_coefficient_load_api *a=&c->api;
        c->final_readback=action;
        a->abi=1;a->load_generation=load->generation;a->epoch=load->epoch;a->owner_token=load->token;a->date=load->date;
        a->next_rollover_year=coefficient_next_rollover(NULL);a->source=view.full;a->context=c;
        a->projection.abi=1;a->projection.database=(void *)0x01B1ECD0;a->projection.euro_seed=(void *)production_projection_seed(NULL);
        a->projection.context=c;a->projection.team_lookup=(fm08_uefa_projection_lookup)0x00C21640;
        a->projection.club_lookup=(fm08_uefa_projection_lookup)0x00C1D4C0;
        a->projection.nation_lookup=(fm08_uefa_projection_lookup)0x00C21520;
        a->projection.held=coefficient_load_held;a->projection.sort_shadow=production_projection_sort;
        a->canonical_seed=coefficient_load_seed;a->export_full=coefficient_load_export;a->attest=coefficient_load_attest;
        a->log=coefficient_load_log;a->hold=coefficient_load_hold;
        __try{
            if(coefficient_load_attest(c,a)){
                if(coefficient_load_generation!=load->generation){
                    result=fm08_uefa_coefficient_owner_begin_matched_load(a);
                    if(result==1||result==2)coefficient_load_generation=load->generation;
                }else result=1;
                if(result==1||result==2){
                    if(!action)result=s->phase==1?fm08_uefa_coefficient_owner_process_matched_load(a):1;
                    else{
                        fm08_uefa_coefficient_owner_api owner;fm08_uefa_projection_receipt receipt;
                        memset(&owner,0,sizeof owner);owner.abi=1;owner.context=c;owner.projection=a->projection;
                        owner.canonical_seed=coefficient_load_seed;owner.token=production_projection_token;owner.export_full=coefficient_load_export;
                        owner.held=coefficient_loaded_owner_held;owner.log=coefficient_load_log;owner.hold=coefficient_load_hold;
                        owner.next_rollover_year=coefficient_next_rollover;
                        result=s->phase==2&&!s->active&&(s->result==1||s->result==2)
                            &&s->receipt.epoch==load->epoch&&s->receipt.owner_token==load->token
                            &&fm08_uefa_coefficient_owner_get_retained_lifecycle(s->receipt.mode,&owner,&receipt,sizeof receipt)==1?1:-1;
                    }
                }
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){result=-1;}
        free(c);
    }
    InterlockedExchange(&coefficient_projection_busy,0);return result;
}
typedef struct {
    fm08_uefa_runtime_full_snapshot source,scratch;
    const void *seed;unsigned int token,date;
} private_coefficient_roll_context;
static int __cdecl coefficient_roll_live(void *raw)
{
    private_coefficient_roll_context *c=raw;
    return coefficient_projection_busy==1&&production_projection_binding(NULL)==1&&production_projection_thread(NULL)==1
        &&production_projection_ready(NULL)==1&&!production_projection_loading(NULL)
        &&production_projection_seed(NULL)==c->seed&&annual_token()==c->token&&annual_date()==c->date
        &&boundary_export(&c->scratch,sizeof c->scratch)==1&&!memcmp(&c->scratch,&c->source,sizeof c->source);
}
static int __cdecl coefficient_roll_projection_held(void *raw,unsigned int epoch,unsigned int token,int season)
{
    private_coefficient_roll_context *c=raw;
    return epoch==c->source.phase.status.world_epoch&&token==c->token
        &&(season==c->source.phase_season||season==coefficient_next_rollover(NULL)-1)&&coefficient_roll_live(c);
}
static int __cdecl coefficient_roll_selected(void *raw){return coefficient_roll_live(raw)?1:-1;}
static int __cdecl coefficient_roll_owner_held(void *raw,const fm08_uefa_runtime_full_snapshot *source,unsigned int generation,unsigned int serial)
{private_coefficient_roll_context *c=raw;(void)source;(void)generation;(void)serial;return coefficient_roll_live(c);}
static int __cdecl coefficient_roll_canonical(void *raw,const void *seed)
{private_coefficient_roll_context *c=raw;return seed==c->seed;}
static int __cdecl coefficient_roll_ready(void *raw,const void *seed,unsigned int mode)
{
    private_coefficient_roll_context *c=raw;fm08_uefa_coefficient_owner_api a;fm08_uefa_projection_receipt receipt;
    if(seed!=c->seed||!coefficient_roll_live(c))return 0;
    memset(&a,0,sizeof a);a.abi=1;a.context=c;
    a.projection.abi=1;a.projection.database=(void *)0x01B1ECD0;a.projection.euro_seed=(void *)c->seed;a.projection.context=c;
    a.projection.team_lookup=(fm08_uefa_projection_lookup)0x00C21640;a.projection.club_lookup=(fm08_uefa_projection_lookup)0x00C1D4C0;
    a.projection.nation_lookup=(fm08_uefa_projection_lookup)0x00C21520;a.projection.held=coefficient_roll_projection_held;
    a.projection.sort_shadow=production_projection_sort;a.canonical_seed=coefficient_load_seed;a.token=production_projection_token;
    a.export_full=coefficient_load_export;a.held=coefficient_roll_owner_held;a.log=coefficient_load_log;a.hold=coefficient_load_hold;
    a.next_rollover_year=coefficient_next_rollover;
    return fm08_uefa_coefficient_owner_get_retained_lifecycle(mode,&a,&receipt,sizeof receipt)==1&&coefficient_roll_live(c);
}
static int __cdecl coefficient_roll_initial(void *raw,const void *seed){return coefficient_roll_ready(raw,seed,1);}
static int __cdecl coefficient_roll_closed(void *raw,const void *seed){return coefficient_roll_ready(raw,seed,2);}
static void __cdecl coefficient_roll_log(void *raw,int reason,const void *seed,unsigned int mode)
{(void)raw;fm08_uefa_private_log("UEFA stock coefficient call HELD: reason%d seed%p mode%u; no duplicate native history push\n",reason,seed,mode);}
static void __cdecl coefficient_roll_hold(void *raw,int reason,const void *seed,unsigned int mode)
{coefficient_roll_log(raw,reason,seed,mode);for(;;)Sleep(10);}
static int read_preloaded_rows(const void *seed,fm08_uefa_preloaded_history_row *out)
{
    const byte *p=seed;int i;const byte *const *rows;
    __try{
        if(!p||!out||*(const void *const *)p!=(const void *)0x0160E5E4
            ||*(const void *const *)(p+0x54)!=(const void *)0x0160E568
            ||*(const short *)(p+0x5C)!=53||*(const unsigned short *)(p+0x60)<53
            ||*(const unsigned short *)(p+0x60)>64)return 0;
        rows=*(const byte *const *const *)(p+0x58);if(!rows)return 0;
        for(i=0;i<53;++i){const byte *nation,*history;
            if(!rows[i])return 0;nation=*(const byte *const *)rows[i];
            if(!nation||*(const void *const *)nation!=(const void *)0x015AA73C
                ||*(const void *const *)(nation+0x1BC)!=(const void *)0x015A9FB4||nation[0x1C4]!=6)return 0;
            history=*(const byte *const *)(nation+0x1C0);if(!history)return 0;
            out[i].nation_uid=*(const int *)(nation+0x14);memcpy(out[i].history_bits,history,24);
            memcpy(&out[i].current_bits,rows[i]+0x10,4);memcpy(&out[i].previous_bits,rows[i]+0x1C,4);
        }return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static int __fastcall coefficient_roll_entry(void *seed,void *unused,unsigned int mode)
{
    fm08_uefa_runtime_status status;private_coefficient_roll_context *c;fm08_uefa_coefficient_roll_api a;int result,selected;
    financial_load_view load;
    const void *canonical;
    (void)unused;fm08_uefa_runtime_read_status(&status);
    selected=fm08_uefa_private_world_mode();
    if(selected==0||fm08_uefa_coefficient_owner_control.enabled==0)return UEFA_COEF_ROLL_DELEGATE;
    if((selected!=1&&selected!=2)||fm08_uefa_coefficient_owner_control.enabled!=1||fm08_uefa_coefficient_owner_control.abi!=2)
        coefficient_roll_hold(NULL,-86,seed,mode);
    if(!financial_load_read(&load))coefficient_roll_hold(NULL,-86,seed,mode);
    if(status.world_mode==1)return UEFA_COEF_ROLL_DELEGATE; //proven classic career
    if(status.world_mode==0&&mode==1&&!status.setup_status&&!status.entry_calls&&!status.event_sequence)
        return UEFA_COEF_ROLL_DELEGATE; //before classified cups: native cache-only initialization
    if(status.world_mode!=2)coefficient_roll_hold(NULL,-87,seed,mode);
    canonical=production_projection_seed(NULL);
    if(!canonical)coefficient_roll_hold(NULL,-88,seed,mode);
    if(canonical!=seed)return UEFA_COEF_ROLL_DELEGATE; //known canonical seed proves this receiver foreign
    // The natural first E21F40 owns this narrow scope. It populated53 rows,
    // but no initial Full/source exists until E21F40 has finished its cache
    // and access setup. mode1 recalculates caches WITHOUT rotating history.
    if(mode==1&&initial_seed_building==seed&&initial_seed_building_thread==GetCurrentThreadId()
        &&initial_fresh_ready())return UEFA_COEF_ROLL_DELEGATE;
    // Stock initialization during archive deserialization precedes the matched
    // phase7 cache20 refresh. It never appends history (native mode1 only).
    if(mode==1&&load.h.active==1&&load.h.thread==GetCurrentThreadId()
        &&load.h.phase>=2&&load.h.phase<=4)return UEFA_COEF_ROLL_DELEGATE;
    if(InterlockedCompareExchange(&coefficient_projection_busy,1,0))coefficient_roll_hold(NULL,-90,seed,mode);
    c=calloc(1,sizeof *c);if(!c)coefficient_roll_hold(NULL,-91,seed,mode);
    c->seed=seed;c->token=annual_token();c->date=annual_date();
    if(boundary_export(&c->source,sizeof c->source)!=1)coefficient_roll_hold(c,-92,seed,mode);
    // The initial owner must run AFTER this natural pre-career rotation, not
    // create a fictitious completed2006 mod season or freeze an obsolete cache.
    // Native E20E20 explicitly skips current counters/club updates in2007.
    if(mode==0&&initial_fresh_ready()&&c->source.phase_season==2007&&c->source.annual_flags==4
        &&!c->source.annual.abi&&!c->source.event_sequence&&!c->source.retired_events
        &&!c->source.phase.status.entry_calls&&!c->source.phase.status.result_calls){
        fm08_uefa_preloaded_history_row before[53],after[53];
        if((preloaded_rollover_seed==seed&&preloaded_rollover_epoch==c->source.phase.status.world_epoch)
            ||!native_coefficient_roll||!read_preloaded_rows(seed,before)
            ||!fm08_uefa_preloaded_2007_before(before,53,2007,c->date,coefficient_next_rollover(NULL)))
            coefficient_roll_hold(c,-101,seed,mode);
        native_coefficient_roll(seed,NULL,0);
        if(!coefficient_roll_live(c)||!read_preloaded_rows(seed,after)
            ||!fm08_uefa_preloaded_2007_after(before,after,53))coefficient_roll_hold(c,-102,seed,mode);
        preloaded_rollover_seed=seed;preloaded_rollover_epoch=c->source.phase.status.world_epoch;
        free(c);InterlockedExchange(&coefficient_projection_busy,0);
        fm08_uefa_private_log("UEFA native preloaded2006 history rotation verified for53 federations; initial2007 allocation awaits native post-sort boundary\n");
        return UEFA_COEF_ROLL_INITIAL; // original already called ONCE above
    }
    // Provably untouched fresh setup may still run its native cache initializer.
    // The required annual source replaces caches BEFORE any qualifying draw.
    if(mode==1&&!load.h.generation&&c->source.annual_flags==4
        &&!c->source.annual.abi&&!c->source.event_sequence&&!c->source.retired_events){
        free(c);InterlockedExchange(&coefficient_projection_busy,0);return UEFA_COEF_ROLL_DELEGATE;
    }
    memset(&a,0,sizeof a);a.abi=1;a.context=c;a.is_selected=coefficient_roll_selected;a.canonical_seed=coefficient_roll_canonical;
    a.initial_or_load_projection_ready=coefficient_roll_initial;a.closed_projection_receipt=coefficient_roll_closed;
    a.log=coefficient_roll_log;a.hold=coefficient_roll_hold;
    result=fm08_uefa_coefficient_roll_decide(seed,mode,&a);
    free(c);InterlockedExchange(&coefficient_projection_busy,0);return result;
}
static int annual_capture(fm08_uefa_runtime_full_snapshot *out)
{
    unsigned int gate[16]={1,1};const fm08_uefa_private_transport_state *t;
    int mode=fm08_uefa_private_world_mode();
    if(mode<0)return 0;
    if(mode)return fm08_uefa_private_world_capture_full(out,sizeof *out);
    if(fm08_uefa_private_capture(gate)!=1)return 0;
    t=fm08_uefa_private_transport_address();
    if(t->writing||t->serial<=0||(t->abi!=2&&t->abi!=3)
        ||t->bytes!=(t->abi==3?FM08_UEFA_PRIVATE_TRANSPORT_CALENDAR_BYTES:FM08_UEFA_PRIVATE_TRANSPORT_FULL_BYTES)
        ||!fm08_uefa_runtime_export_full(out,sizeof *out)||t->epoch!=out->phase.status.world_epoch
        ||t->watermark!=out->event_sequence||gate[10]!=t->watermark||gate[11]
        ||memcmp(&t->snapshot,out,sizeof *out))return 0;
    return 1;
}
static int retain_prepared(const fm08_uefa_runtime_full_snapshot *prepared)
{
    int mode=fm08_uefa_private_world_mode();
    return mode<0?0:!mode?1:fm08_uefa_private_world_retain_full(prepared,sizeof *prepared,
        prepared->phase.status.world_epoch,prepared->event_sequence);
}
static int financial_can_advance(unsigned int epoch)
{
    int mode=fm08_uefa_private_world_mode();
    return mode<0?0:!mode?1:mode==2?fm08_uefa_private_modern_can_advance(epoch)
        :fm08_uefa_financial_world_can_advance(fm08_uefa_private_financial_world_owner(),epoch);
}
static int annual_phase2_valid(unsigned int generation,const fm08_uefa_runtime_full_snapshot *source,
    unsigned int token,unsigned int date,int uid,unsigned int abi)
{
    const fm08_uefa_annual_boundary_state *s=&fm08_uefa_annual_boundary_control;
    return s->abi==abi&&(abi==1||abi==2)&&s->bytes==sizeof *s&&s->enabled==1&&!s->active&&s->phase==2&&s->result==1
        &&s->generation==generation&&s->epoch==source->phase.status.world_epoch&&s->events==source->event_sequence
        &&s->source_year==source->phase_season&&s->target_year==source->phase_season+1&&s->receiver_uid==uid
        &&s->world_token==token&&s->date==date&&!s->initial_cl_holder_uid
        &&!memcmp(&s->captured,source,sizeof *source)&&fm08_uefa_runtime_ready()
        &&annual_token()==token&&annual_date()==date;
}
void __cdecl fm08_uefa_private_call_selector(void *comp,fm08_uefa_private_selector selector)
{selector(comp,NULL,0);}
static int initial_fresh_ready(void)
{
    int mode=fm08_uefa_private_world_mode();
    return (mode==1||mode==2)&&!fm08_uefa_private_modern_load_control.active&&!fm08_uefa_private_modern_load_control.phase
        &&!fm08_uefa_private_modern_load_control.generation&&!fm08_uefa_private_load_control.active&&!fm08_uefa_private_load_control.phase
        &&!fm08_uefa_private_load_control.generation&&!fm08_uefa_private_world_load_control.active
        &&!fm08_uefa_private_world_load_control.phase&&!fm08_uefa_private_world_load_control.generation&&fm08_uefa_runtime_ready();
}
int __cdecl fm08_uefa_private_seed_initialization_state(const void *seed)
{
    const byte *p=seed;short count,capacity;
    if(!p)return 0;
    if(*(const void *const *)p!=(const void *)0x0160E5E4
        ||*(const void *const *)(p+0x54)!=(const void *)0x0160E568)return -1;
    count=*(const short *)(p+0x5C);capacity=*(const short *)(p+0x60);
    if(count<0||capacity<count||capacity>64)return -1;
    if(!count)return 0; // a constructed EUR_SEEDING is not initialized yet
    return count==53&&*(const void *const *)(p+0x58)?1:-1;
}
static int initial_phase2_valid(unsigned int generation,const fm08_uefa_runtime_full_snapshot *source,
    unsigned int token,unsigned int date,int uid,int holder)
{
    const fm08_uefa_annual_boundary_state *s=&fm08_uefa_annual_boundary_control;
    return s->abi==2&&s->bytes==sizeof *s&&s->enabled==1&&!s->active&&s->phase==2&&s->result==1
        &&s->generation==generation&&s->epoch==source->phase.status.world_epoch&&s->events==source->event_sequence
        &&s->source_year==source->phase_season&&s->target_year==source->phase_season&&s->receiver_uid==uid
        &&s->world_token==token&&s->date==date&&s->initial_cl_holder_uid==holder&&holder>0
        &&!memcmp(&s->captured,source,sizeof *source)&&initial_fresh_ready()
        &&annual_token()==token&&annual_date()==date;
}
static int stage_present(const byte *comp,int index)
{
    const void *const *stages=*(const void *const *const *)(comp+0xD0);
    return index>=0&&index<comp[0xD4]&&stages&&stages[index]!=NULL;
}
static int initial_owner_and_pump(void *receiver)
{
    static const int uids[3]={1301394,1301396,99000001};
    fm08_uefa_annual_boundary_state *s=&fm08_uefa_annual_boundary_control;
    fm08_uefa_runtime_full_snapshot source,prepared,again;
    fm08_uefa_annual_boundary_api api=annual_api;
    void *canonical[3];unsigned int generation,token,date,polls=0;int c,uid,result,holder;
    if(s->abi!=2||s->enabled!=1||initial_pump_active)return 0;
    if(fm08_uefa_private_world_mode()<0)annual_hold(-63,0,0);
    if(!initial_fresh_ready())return 0;
    result=fm08_uefa_private_seed_initialization_state(production_projection_seed(NULL));
    if(result<0)annual_hold(-98,0,0);
    if(!result)return 0; // defer BEFORE binding/capturing a source or starting its owner
    uid=*(const int *)((const byte *)receiver+0x14);
    for(c=0;c<3&&uids[c]!=uid;++c){}
    if(c==3||((uefa_team_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,uid)!=receiver)return 0;
    result=fm08_uefa_runtime_bind_initial_cups();
    if(result<0)annual_hold(-50,uid,0);
    if(!result)return 0; // first cups may not yet have native years
    // 46AE00 writes the final native entry date before C5B040 / seeding.
    // July careers also pass through earlier simulation dates: never infer
    // their initial sporting year from annual_date() alone.
    if(*(const unsigned int *)0x01B1EE1C!=0x0121A5BCu)annual_hold(-117,uid,0);
    result=fm08_uefa_runtime_select_initial_season(annual_date(),*(const unsigned int *)0x01B1EE20);
    if(result!=1&&result!=2)annual_hold(-118,uid,0);
    if(result==2)fm08_uefa_private_log("UEFA initial entry date selects native2006/07 from chosen2007 entry before July; all three fresh COMP years aligned, native histories and fixture epoch unchanged\n");
    if(fm08_uefa_private_world_bootstrap_after_setup()<0)annual_hold(-59,uid,0);
    if(!boundary_export(&source,sizeof source)||source.annual_flags!=4||source.annual.abi
        ||source.event_sequence||source.retired_events)annual_hold(-51,uid,0);
    if(source.phase_season==2007&&(coefficient_next_rollover(NULL)==2007
        ||preloaded_rollover_seed!=production_projection_seed(NULL)||preloaded_rollover_epoch!=source.phase.status.world_epoch)){
        if(annual_date()>0x07D700A5u)annual_hold(-104,uid,source.phase_season);
        if(preloaded_wait_epoch!=source.phase.status.world_epoch){
            preloaded_wait_epoch=source.phase.status.world_epoch;
            fm08_uefa_private_log("UEFA initial2007 allocation deferred until verified native preloaded-history rollover AND next-date update; no RNG or initial plan spent\n");
        }return 0;
    }
    if(initial_pump_epoch==source.phase.status.world_epoch&&initial_pump_year==source.phase_season)return 0;
    if(!annual_capture(&again)||memcmp(&again,&source,sizeof source))annual_hold(-52,uid,source.phase_season);
    generation=s->generation;token=annual_token();date=annual_date();api.ready=initial_fresh_ready;
#ifdef FM08_PRIVATE_RANKINFO
    if(!fm08_reputation_rankinfo_plan_begin(source.phase.status.world_epoch,token,generation+1,1,annual_yield))annual_hold(-242,uid,source.phase_season);
#endif
    result=fm08_uefa_annual_boundary_begin_initial_with_api(uid,&source,&api);
    if(result!=1)annual_hold(result<0?result:-53,uid,source.phase_season);
    ++generation;holder=s->initial_cl_holder_uid;
#ifdef FM08_PRIVATE_RANKINFO
    if(!fm08_reputation_rankinfo_plan_prepare(source.phase.status.world_epoch,token,generation,1))annual_hold(-243,uid,source.phase_season);
#endif
    if(!initial_phase2_valid(generation,&source,token,date,uid,holder)||!annual_capture(&prepared)
        ||prepared.phase_season!=source.phase_season||prepared.annual_flags!=4
        ||prepared.event_sequence!=1||prepared.retired_events
        ||memcmp(&prepared.phase,&source.phase,sizeof source.phase)
        ||memcmp(&prepared.annual,&s->plan,sizeof prepared.annual)
        ||prepared.proposal.teams[0][0].uid!=holder)annual_hold(-54,uid,source.phase_season);
    while(s->decision!=3){
        if((s->decision!=0&&s->decision!=1)||!initial_phase2_valid(generation,&source,token,date,uid,holder)
            ||polls++>=3000)annual_hold(-55,uid,source.phase_season);
        annual_yield();
    }
    if(!initial_phase2_valid(generation,&source,token,date,uid,holder)
        ||!boundary_export(&again,sizeof again)||memcmp(&again,&prepared,sizeof again))
        annual_hold(-56,uid,source.phase_season);
    if(!retain_prepared(&prepared))annual_hold(-62,uid,source.phase_season);
#ifdef FM08_PRIVATE_RANKINFO
    if(!fm08_reputation_rankinfo_plan_complete(source.phase.status.world_epoch,token,generation,1))annual_hold(-244,uid,source.phase_season);
#endif
    for(c=0;c<3;++c){
        const byte *object=canonical[c]=((uefa_team_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,uids[c]);
        if(!object||*(const void *const *)object!=(const void *)0x015F6D4C
            ||*(const int *)(object+0x14)!=uids[c]||object[0xE9]!=(c?22:21)
            ||*(const unsigned short *)(object+0xD8)!=source.phase_season||stage_present(object,0))
            annual_hold(-57,uid,source.phase_season);
    }
    initial_pump_epoch=source.phase.status.world_epoch;initial_pump_year=source.phase_season;initial_pump_active=1;
    for(c=0;c<3;++c)fm08_uefa_private_call_selector(canonical[c],(fm08_uefa_private_selector)0x00D7CE90);
    initial_pump_active=0;
    // July initialization may defer the first plan past private_setup until
    // the native preloaded-history/post-sort boundary. Synchronize only after
    // that exact plan is published and the initial selectors have returned.
    // The existing native guard preserves played/matching fixtures and waits
    // for actual finals when a pre-July start still owns the preceding phase.
    if(fm08_uefa_private_world_mode()==2){
        result=fm08_uefa_supercup_native_sync();
        if(result<0)annual_hold(-150,1301397,source.phase_season);
        fm08_uefa_private_log("UEFA initial%d plan published: Super Cup synchronization result%d after initial selectors\n",source.phase_season,result);
    }
    return 1;
}
static void (__fastcall *native_seed_initialize)(void *,void *);
static void (__fastcall *native_seed_unloaded)(void *,void *);
static unsigned int unloaded_seed_epoch;
static int unloaded_seed_year;

int __cdecl fm08_uefa_private_seed_unloaded_scope(const void *raw,const void *canonical,
    const fm08_uefa_runtime_full_snapshot *p,int mode,int loading)
{
    const byte *seed=raw;
    if(mode!=2||!seed||seed!=canonical)return 2;
    if(loading||!p||p->abi!=2||p->bytes!=sizeof *p
        ||!p->phase.status.configured||p->phase.status.world_mode!=2
        ||p->phase.status.setup_status<1)return -1;
    // Unclassified startup / historical fixed108 prototypes have no annual
    // ownership to replace. Never suppress the stock initializer there.
    if(!p->annual.abi)return 2;
    if(*(const unsigned int *)seed!=0x0160E5E4u
        ||p->annual.abi!=2||p->annual.bytes!=sizeof p->annual
        ||!fm08_uefa_qualifying_validate(&p->annual)
        ||p->annual.season<1901||p->annual.season>2200
        ||*(const unsigned short *)(seed+0x1E)!=p->annual.season
        ||(p->annual.season!=p->phase_season&&p->annual.season!=p->phase_season+1))return -1;
    return 1;
}

static void __fastcall private_seed_unloaded(void *seed,void *unused)
{
    fm08_uefa_runtime_full_snapshot p;int scope,mode=fm08_uefa_private_world_mode(),year;
    const void *canonical;int loading;(void)unused;
    if(mode!=2){native_seed_unloaded(seed,NULL);return;}
    canonical=production_projection_seed(NULL);
    if(seed!=canonical){native_seed_unloaded(seed,NULL);return;}
    loading=fm08_uefa_private_load_control.active||fm08_uefa_private_world_load_control.active
        ||fm08_uefa_private_modern_load_control.active;
    if(!boundary_export(&p,sizeof p))annual_hold(-114,0,0);
    scope=fm08_uefa_private_seed_unloaded_scope(seed,canonical,&p,mode,loading);
    if(scope==2){native_seed_unloaded(seed,NULL);return;}
    if(scope!=1)annual_hold(-114,0,p.phase_season);
    year=p.annual.season;
    if(unloaded_seed_epoch!=p.phase.status.world_epoch||unloaded_seed_year!=year){
        unloaded_seed_epoch=p.phase.status.world_epoch;unloaded_seed_year=year;
        fm08_uefa_private_log("UEFA modern annual admission owns season%d; stock E23440 unloaded-nation clear/pick skipped before all three legacy cup picks; no native quota repick\n",year);
    }
}
static void __cdecl private_preloaded_date_ready(void *seed)
{
    fm08_uefa_runtime_full_snapshot p;void **rows;void *cl;
    if(fm08_uefa_private_world_mode()!=2||!initial_fresh_ready()
        ||seed!=production_projection_seed(NULL)||seed!=preloaded_rollover_seed)return;
    if(!boundary_export(&p,sizeof p))annual_hold(-154,0,0);
    if(p.phase.status.world_epoch!=preloaded_rollover_epoch||p.phase_season!=2007
        ||p.annual_flags!=4||p.annual.abi||p.event_sequence||p.retired_events)return;
    // Native E25F30 has NOW finished both history rotation and next-date
    // assignment. E23440 is too early: it exposes shifted histories alongside
    // the old2007 deadline and the existing EPS reader correctly rejects that
    // transitional state. Do not alter the reader or synthesize a deadline.
    if(annual_date()!=0x07D700A5u||coefficient_next_rollover(NULL)!=2008
        ||!production_projection_binding(NULL)||fm08_uefa_private_seed_initialization_state(seed)!=1)
        annual_hold(-154,0,2007);
    rows=*(void ***)( (byte *)seed+0x58);
    if(!fm08_uefa_preloaded_sort_rows(rows,53,production_projection_sort,NULL))annual_hold(-152,0,2007);
    fm08_uefa_private_log("UEFA first2007 allocation resumes after native history AND next-date update, verified deadline2008; no wait for30June access update\n");
    cl=((uefa_team_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,1301394);
    if(!cl||initial_owner_and_pump(cl)!=1)annual_hold(-153,1301394,2007);
}
// The caller still advances its native June dates. Only obsolete extra-place
// notice/draw calls are suppressed, never fair-play match statistics or history.
int __cdecl fm08_uefa_private_seed_fairplay_scope(const void *raw,const void *canonical,
    const fm08_uefa_runtime_full_snapshot *p,int mode,int loading,int enabled)
{
    const byte *seed=raw;
    if(mode!=2||!seed||seed!=canonical||enabled==0)return 2;
    if(enabled!=1||loading||!p||p->abi!=2||p->bytes!=sizeof *p
        ||!p->phase.status.configured||p->phase.status.world_mode!=2
        ||p->phase.status.setup_status<1)return -1;
    // Frozen fixed-field prototypes never owned annual access.
    if(!p->annual.abi)return 2;
    if(*(const unsigned int *)seed!=0x0160E5E4u||p->annual.abi!=2
        ||p->annual.bytes!=sizeof p->annual||!fm08_uefa_qualifying_validate(&p->annual)
        ||p->annual.season<1901||p->annual.season>2200
        ||(p->annual.season!=p->phase_season&&p->annual.season!=p->phase_season+1))return -1;
    return 1;
}
static void private_seed_fairplay(void *seed,int draw)
{
    fm08_uefa_runtime_full_snapshot p;int mode=fm08_uefa_private_world_mode(),scope,loading;
    const void *canonical;
    void (__fastcall *original)(void *,void *)=(void (__fastcall *)(void *,void *))
        (draw?0x00E20100:0x00E221B0);
    if(mode!=2||!fm08_uefa_annual_boundary_control.enabled){original(seed,NULL);return;}
    canonical=production_projection_seed(NULL);
    if(seed!=canonical){original(seed,NULL);return;}
    loading=fm08_uefa_private_load_control.active||fm08_uefa_private_world_load_control.active
        ||fm08_uefa_private_modern_load_control.active;
    if(!boundary_export(&p,sizeof p))annual_hold(-116,0,0);
    scope=fm08_uefa_private_seed_fairplay_scope(seed,canonical,&p,mode,loading,
        fm08_uefa_annual_boundary_control.enabled);
    if(scope==2){original(seed,NULL);return;}
    if(scope!=1)annual_hold(-116,0,p.phase_season);
    fm08_uefa_private_log("UEFA modern access owns season%d; obsolete Fair Play %s skipped; native calendar and statistics retained\n",
        p.annual.season,draw?"extra-place draw":"extra-place notice");
}
static void __fastcall private_seed_fairplay_notice(void *seed,void *unused)
{(void)unused;private_seed_fairplay(seed,0);}
static void __fastcall private_seed_fairplay_draw(void *seed,void *unused)
{(void)unused;private_seed_fairplay(seed,1);}
static void __fastcall private_seed_initialize(void *seed,void *unused)
{
    void *cl;int state,first_scope=0;fm08_uefa_runtime_status status;
    (void)unused;
    // E21F40 is thiscall(EUR_SEEDING), plain RET. Its natural initialization
    // builds/sorts all53 rows and runs cache-only E20E20(1)/E1C4F0(1).
    // The trampoline preserves the original entry; never call an initializer
    // from the managed read-only input collector.
    fm08_uefa_runtime_read_status(&status);
    if(status.world_mode==2&&initial_fresh_ready()
        &&fm08_uefa_private_seed_initialization_state(seed)==0){
        if(initial_seed_building||initial_seed_building_thread)annual_hold(-100,0,0);
        initial_seed_building=seed;initial_seed_building_thread=GetCurrentThreadId();first_scope=1;
    }
    __try {native_seed_initialize(seed,NULL);}
    __finally {if(first_scope){initial_seed_building=NULL;initial_seed_building_thread=0;}}
    fm08_uefa_runtime_read_status(&status);
    if(status.world_mode!=2)return;
    if(!initial_fresh_ready()||seed!=production_projection_seed(NULL))return;
    state=fm08_uefa_private_seed_initialization_state(seed);
    if(state!=1)annual_hold(-99,0,0);
    fm08_uefa_private_log("UEFA native federation initialization finished:53 rows; first allocation may start\n");
    cl=((uefa_team_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,1301394);
    if(cl)initial_owner_and_pump(cl);
}
static void __fastcall private_seed_access_update(void *seed,void *unused,unsigned int flag)
{
    (void)unused;
    // Native caller performs E20E20, then qsort, then E1C4F0(0). Only the
    // proven FIRST preloaded rotation resumes our still-untouched initial plan.
    // The natural mode1 initializer, loads, classic worlds and later seasons
    // retain the exact original E1C4F0 call/argument.
    if(flag==0&&initial_fresh_ready()&&seed==preloaded_rollover_seed){
        fm08_uefa_runtime_full_snapshot p;
        if(!boundary_export(&p,sizeof p))annual_hold(-105,0,0);
        if(p.phase.status.world_epoch==preloaded_rollover_epoch&&p.phase_season==2007
            &&p.annual_flags==4&&!p.annual.abi&&!p.event_sequence&&!p.retired_events){
            void *cl=((uefa_team_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,1301394);
            if(!cl||initial_owner_and_pump(cl)!=1)annual_hold(-103,1301394,2007);
        }
    }
    native_seed_access_update(seed,NULL,flag);
}
int __fastcall fm08_uefa_private_annual_entry(void *manager,void *unused,void *receiver,
    unsigned int flag_a,unsigned int flag_b,unsigned int flag_c)
{
    static const int uids[3]={1301394,1301396,99000001};
    fm08_uefa_annual_boundary_state *s=&fm08_uefa_annual_boundary_control;
    fm08_uefa_runtime_status status;
    fm08_uefa_runtime_full_snapshot source,prepared,again;
    const byte *comp=receiver;void *canonical;
    unsigned int generation,token,date,control_abi,polls=0;int c,uid=0,year=0,result;
    (void)unused;(void)flag_a;(void)flag_b;(void)flag_c;
    if(coefficient_projection_busy)annual_hold(-96,0,0);
    if(!s->enabled)return 2; // default OFF: exact previous private behavior
    fm08_uefa_runtime_read_status(&status);
    if(!status.configured||status.world_mode==1)return 2;
    if(fm08_uefa_private_load_control.active||fm08_uefa_private_world_load_control.active||fm08_uefa_private_modern_load_control.active)return 2;
    if(status.world_mode==0&&status.setup_status==0){
#ifdef FM08_PRIVATE_RANKINFO
        if(fm08_reputation_rankinfo_initial_year_arm(manager,receiver,flag_a,flag_b,flag_c)<0)annual_hold(-250,0,0);
#endif
        return 2;
    }
    __try {
        if(!comp)return 2;
        uid=*(const int *)(comp+0x14);for(c=0;c<3&&uid!=uids[c];++c){}
        if(c==3)return 2;
        canonical=((uefa_team_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,uid);
        if(canonical!=receiver)return 2; // untouched foreign/template receiver
        year=*(const unsigned short *)(comp+0xD8);
        if(s->enabled!=1||!manager||*(const void *const *)comp!=(const void *)0x015F6D4C
            ||comp[0xE9]!=(c?22:21)||status.world_mode!=2||status.setup_status<1)annual_hold(-40,uid,year);
        // Provable initialization before the native competition has a year or
        // stages. Do not classify an empty/unfinished existing season as init.
        if(year<1900&&!comp[0xD4]&&!status.event_sequence&&!status.entry_calls
            &&!status.completed_stages[0]&&!status.completed_stages[1]&&!status.completed_stages[2]){
#ifdef FM08_PRIVATE_RANKINFO
            if(fm08_reputation_rankinfo_initial_year_arm(manager,receiver,flag_a,flag_b,flag_c)!=1)annual_hold(-251,uid,year);
#endif
            return 2;
        }
        if(!fm08_uefa_runtime_ready()||!boundary_export(&source,sizeof source)
            ||year!=source.phase_season||source.phase.status.world_epoch!=status.world_epoch)annual_hold(-41,uid,year);
        // Publish the immutable old complete world on THIS game thread, even
        // when the player never saved during its phase. This performs no file IO.
        if(!annual_capture(&again)||memcmp(&source,&again,sizeof source))annual_hold(-42,uid,year);
        generation=s->generation;control_abi=s->abi;token=annual_token();date=annual_date();
#ifdef FM08_PRIVATE_RANKINFO
        if(!fm08_reputation_rankinfo_plan_begin(source.phase.status.world_epoch,token,generation+1,0,annual_yield))annual_hold(-245,uid,year);
#endif
        result=fm08_uefa_annual_boundary_begin_with_api(uid,&source,&annual_api);
        if(result==2){
#ifdef FM08_PRIVATE_RANKINFO
            if(!fm08_reputation_rankinfo_plan_cancel(source.phase.status.world_epoch,token,generation+1))annual_hold(-246,uid,year);
#endif
            if(!financial_can_advance(source.phase.status.world_epoch))annual_hold(-48,uid,year);
            return 2; // existing prepared world/load: no RNG/owner rerun
        }
        if(result!=1)annual_hold(result<0?result:-43,uid,year);
        ++generation;
#ifdef FM08_PRIVATE_RANKINFO
        if(!fm08_reputation_rankinfo_plan_prepare(source.phase.status.world_epoch,token,generation,0))annual_hold(-247,uid,year);
#endif
        if(!annual_phase2_valid(generation,&source,token,date,uid,control_abi)||!annual_capture(&prepared)
            ||prepared.phase_season!=source.phase_season||prepared.event_sequence!=source.event_sequence+1u
            ||prepared.phase.status.world_epoch!=source.phase.status.world_epoch||prepared.annual_flags
            ||memcmp(&prepared.phase,&source.phase,sizeof source.phase)
            ||memcmp(&prepared.annual,&s->plan,sizeof prepared.annual))annual_hold(-44,uid,year);
        // SECOND owner ACK. Native old stages remain intact until the exact
        // prepared Full is retained by PublishNextAnnual and owner writes3 last.
        while(s->decision!=3){
            if((s->decision!=0&&s->decision!=1)||!annual_phase2_valid(generation,&source,token,date,uid,control_abi)
                ||polls++>=3000)annual_hold(-45,uid,year);
            annual_yield();
        }
        if(!annual_phase2_valid(generation,&source,token,date,uid,control_abi)
            ||!boundary_export(&again,sizeof again)||memcmp(&again,&prepared,sizeof again))annual_hold(-46,uid,year);
        if(!retain_prepared(&prepared)||!financial_can_advance(source.phase.status.world_epoch))annual_hold(-49,uid,year);
#ifdef FM08_PRIVATE_RANKINFO
        if(!fm08_reputation_rankinfo_plan_complete(source.phase.status.world_epoch,token,generation,0))annual_hold(-248,uid,year);
#endif
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){annual_hold(-47,uid,year);}
}

static int __fastcall stage_index(void *node, void *unused)
{
    void *value;
    (void)unused;
    if (!node) return -1;
    value = ((xml_value)0x00F4C200)(node, NULL, 0x696E6478u); // indx
    return value ? ((xml_byte)0x00F5BD60)(value, NULL) : -1;
}

static int xml_cell_type(const void *cell,const void *expected)
{const byte *p=cell;return p&&*(const void *const *)(p+4)&&**(const void *const *const *)(p+4)==expected;}
static int xml_string_numbers(const void *comp,void *node,int index,int teams,int matches,
    const fm08_uefa_private_xml_numbers_api *a,void *rounds,void *list,void *record_cell,void *record,
    void **cells,int *writes,int *rollbacks)
{
    unsigned int backups[2][3]={{0}},keys[2],original[2],values[2],descriptors[2];
    int i,started=0,ok=0,restored=1,cleanup=1;
    if(!a->string_type||!a->integer_descriptor||!a->destroy
        ||*(void *const *)a->integer_descriptor!=a->integer_type
        ||!xml_cell_type(cells[0],a->string_type)||!xml_cell_type(cells[1],a->string_type))return 0;
    values[0]=(unsigned int)teams;values[1]=(unsigned int)matches;
    keys[0]=0x6E746D73u;keys[1]=0x6E6D6D74u;
    __try{
        for(i=0;i<2;++i){
            if(((unsigned int *)cells[i])[2]!=keys[i])goto finished;
            descriptors[i]=((unsigned int *)cells[i])[1];original[i]=(unsigned int)a->integer(cells[i],NULL);
        }
        if(original[0]<2||original[0]>128||(original[0]&1u)||original[1]!=original[0]/2
            ||a->held(a->context,comp,index,teams,matches)!=1)goto finished;
        // Owning native copies retain the original strings across assignment's
        // destructive release. Never mutate an interned/shared STRING buffer.
        for(i=0;i<2;++i){
            backups[i][2]=keys[i];
            if(a->assign(backups[i],NULL,cells[i])!=backups[i]
                ||!xml_cell_type(backups[i],a->string_type)||!backups[i][0]
                ||backups[i][1]!=descriptors[i]||a->integer(backups[i],NULL)!=(int)original[i])goto finished;
        }
        if(a->held(a->context,comp,index,teams,matches)!=1)goto finished;
        ok=1;
        for(i=0;i<2;++i){
            unsigned int desired[3]={values[i],(unsigned int)a->integer_descriptor,keys[i]};
            started=1;
            if(a->assign(cells[i],NULL,desired)!=cells[i]){ok=0;break;}
            ++*writes;
        }
        for(i=0;ok&&i<2;++i)if(!xml_cell_type(cells[i],a->integer_type)
            ||((unsigned int *)cells[i])[0]!=values[i]||((unsigned int *)cells[i])[1]!=(unsigned int)a->integer_descriptor
            ||((unsigned int *)cells[i])[2]!=keys[i]||a->integer(cells[i],NULL)!=(int)values[i])ok=0;
        if(ok&&(a->find(node,NULL,0x726E6473u)!=rounds||a->list(rounds,NULL)!=list
            ||*(const short *)((const byte *)list+8)!=1||a->item(list,NULL,0)!=record_cell
            ||a->record(record_cell,NULL)!=record||a->find(record,NULL,keys[0])!=cells[0]
            ||a->find(record,NULL,keys[1])!=cells[1]||a->held(a->context,comp,index,teams,matches)!=1))ok=0;
finished:;
    }__except(EXCEPTION_EXECUTE_HANDLER){ok=0;}
    if(!ok&&started){
        __try{
            for(i=0;i<2;++i){if(a->assign(cells[i],NULL,backups[i])!=cells[i])restored=0;else ++*rollbacks;}
            for(i=0;i<2;++i)if(!xml_cell_type(cells[i],a->string_type)
                ||((unsigned int *)cells[i])[1]!=descriptors[i]||((unsigned int *)cells[i])[2]!=keys[i]
                ||a->integer(cells[i],NULL)!=(int)original[i])restored=0;
        }__except(EXCEPTION_EXECUTE_HANDLER){restored=0;}
    }
    for(i=0;i<2;++i){
        __try{if(backups[i][1])a->destroy(backups[i],NULL);if(backups[i][1])cleanup=0;}
        __except(EXCEPTION_EXECUTE_HANDLER){cleanup=0;}
    }
    return !cleanup||!restored?-1:ok?1:0;
}
int __cdecl fm08_uefa_private_qualifier_xml_numbers(const void *comp,void *node,int index,int teams,int matches,
    const fm08_uefa_private_xml_numbers_api *a,int *writes,int *rollbacks)
{
    void *rounds=NULL,*list=NULL,*record_cell=NULL,*record=NULL,*cells[2]={NULL,NULL};
    unsigned int before[2][3],values[2];int i,started=0,ok=0,restored=0;
    if(!writes||!rollbacks||writes==rollbacks)return 0;*writes=*rollbacks=0;
    if(!comp||!node||index<6||teams<2||teams>128||(teams&1)||matches!=teams/2||!a||a->abi!=1
        ||!a->find||!a->list||!a->record||!a->item||!a->integer||!a->assign||!a->held
        ||!a->list_type||!a->record_type||!a->integer_type)return 0;
    values[0]=(unsigned int)teams;values[1]=(unsigned int)matches;
    __try{
        if(a->held(a->context,comp,index,teams,matches)==1){
            rounds=a->find(node,NULL,0x726E6473u); //rnds
            if(xml_cell_type(rounds,a->list_type))list=a->list(rounds,NULL);
            if(list&&*(const short *)((const byte *)list+8)==1)record_cell=a->item(list,NULL,0);
            if(xml_cell_type(record_cell,a->record_type))record=a->record(record_cell,NULL);
            if(record){cells[0]=a->find(record,NULL,0x6E746D73u);cells[1]=a->find(record,NULL,0x6E6D6D74u);}
            if(cells[0]&&cells[1]&&((ULONG_PTR)cells[0]+12<=(ULONG_PTR)cells[1]||(ULONG_PTR)cells[1]+12<=(ULONG_PTR)cells[0])
                &&a->string_type&&xml_cell_type(cells[0],a->string_type)&&xml_cell_type(cells[1],a->string_type))
                return xml_string_numbers(comp,node,index,teams,matches,a,rounds,list,record_cell,record,cells,writes,rollbacks);
            if(cells[0]&&cells[1]&&((ULONG_PTR)cells[0]+12<=(ULONG_PTR)cells[1]||(ULONG_PTR)cells[1]+12<=(ULONG_PTR)cells[0])
                &&xml_cell_type(cells[0],a->integer_type)&&xml_cell_type(cells[1],a->integer_type)){
                for(i=0;i<2;++i)memcpy(before[i],cells[i],12);
                if(before[0][2]==0x6E746D73u&&before[1][2]==0x6E6D6D74u
                    &&before[0][0]>=2&&before[0][0]<=128&&!(before[0][0]&1u)&&before[1][0]==before[0][0]/2
                    &&a->integer(cells[0],NULL)==(int)before[0][0]&&a->integer(cells[1],NULL)==(int)before[1][0]
                    &&a->held(a->context,comp,index,teams,matches)==1){
                    ok=1;
                    for(i=0;i<2;++i)if(before[i][0]!=values[i]){
                        unsigned int desired[2]={values[i],before[i][1]};started=1;
                        if(a->assign(cells[i],NULL,desired)!=cells[i]){ok=0;break;}
                        ++*writes;
                    }
                    for(i=0;ok&&i<2;++i)if(!xml_cell_type(cells[i],a->integer_type)
                        ||*(const unsigned int *)cells[i]!=values[i]
                        ||memcmp((const byte *)cells[i]+4,&before[i][1],8)||a->integer(cells[i],NULL)!=(int)values[i])ok=0;
                    if(ok&&(a->find(node,NULL,0x726E6473u)!=rounds||a->list(rounds,NULL)!=list
                        ||*(const short *)((const byte *)list+8)!=1||a->item(list,NULL,0)!=record_cell
                        ||a->record(record_cell,NULL)!=record||a->find(record,NULL,0x6E746D73u)!=cells[0]
                        ||a->find(record,NULL,0x6E6D6D74u)!=cells[1]||a->held(a->context,comp,index,teams,matches)!=1))ok=0;
                    for(i=0;ok&&i<2;++i)if(*(const unsigned int *)cells[i]!=values[i]
                        ||memcmp((const byte *)cells[i]+4,&before[i][1],8))ok=0;
                }
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){ok=0;}
    if(ok)return 1;
    if(!started)return 0;
    __try{
        restored=1;
        for(i=0;i<2;++i){if(a->assign(cells[i],NULL,before[i])!=cells[i])restored=0;else ++*rollbacks;}
        for(i=0;i<2;++i)if(memcmp(cells[i],before[i],12))restored=0;
    }__except(EXCEPTION_EXECUTE_HANDLER){restored=0;}
    return restored?0:-1;
}
typedef struct {const void *comp;void *node;int index,teams,matches;unsigned int token,date;} qualifier_xml_context;
static void *__fastcall qualifier_xml_item(void *list,void *unused,int index)
{
    static const byte short_item[]={0x66,0x8B,0x44,0x24,4,0x66,0x85,0xC0,0x7C,0x12,0x66,0x3B,0x41,8,0x7D,0x0C,0x8B,0x49,4,0x0F,0xBF,0xC0,0x8B,4,0x81,0xC2,4,0};
    void *const *vt;typedef void *(__fastcall *getter)(void *,void *,int);(void)unused;
    if(!list||index!=0||*(const short *)((byte *)list+8)!=1)return NULL;
    vt=*(void *const *const *)list;
    if(!vt||!vt[11]||memcmp(vt[11],short_item,sizeof short_item))return NULL;
    return ((getter)vt[11])(list,NULL,0);
}
static int __cdecl qualifier_xml_held(void *raw,const void *comp,int index,int teams,int matches)
{
    qualifier_xml_context *c=raw;int actual_teams,actual_matches;
    return c&&c->comp==comp&&c->index==index&&c->teams==teams&&c->matches==matches
        &&production_projection_thread(NULL)==1&&!production_projection_loading(NULL)&&!coefficient_projection_busy
        &&annual_token()==c->token&&annual_date()==c->date&&stage_index(c->node,NULL)==index
        &&fm08_uefa_runtime_qualifying_round_size(comp,index,&actual_teams,&actual_matches)==1&&actual_teams==teams&&actual_matches==matches;
}
static int qualifier_xml_prepare(const void *comp,void *node,int index)
{
    fm08_uefa_private_xml_numbers_api a;qualifier_xml_context c;int writes,rollbacks,result;
    memset(&c,0,sizeof c);c.comp=comp;c.node=node;c.index=index;c.token=annual_token();c.date=annual_date();
    if(!fm08_uefa_runtime_qualifying_round_size(comp,index,&c.teams,&c.matches))return 0;
    memset(&a,0,sizeof a);a.abi=1;a.context=&c;a.find=(xml_value)0x00F4C200;
    a.list=(void *(__fastcall *)(void *,void *))0x00F5BF50;a.record=(void *(__fastcall *)(void *,void *))0x00F5BF40;
    a.item=qualifier_xml_item;a.integer=(int (__fastcall *)(void *,void *))0x00F5BDA0;
    a.assign=(void *(__fastcall *)(void *,void *,const void *))0x00F5BCA0;
    a.list_type=(void *)0x0166E21C;a.record_type=(void *)0x0166E1A4;a.integer_type=(void *)0x0166DDE4;a.held=qualifier_xml_held;
    a.string_type=(void *)0x0166DC7C;
    a.destroy=(void (__fastcall *)(void *,void *))0x00F5BC90;
    __try{
        const byte *types=*(const byte *const *)0x01B24238; // existing TYPE_TRAITS table; never lazy-create
        if(types&&*(const void *const *)(types+4)==a.string_type&&*(const void *const *)(types+0x10)==a.integer_type
            &&*(const void *const *)(types+0x30)==a.record_type&&*(const void *const *)(types+0x34)==a.list_type)
            a.integer_descriptor=types+0x10;
    }__except(EXCEPTION_EXECUTE_HANDLER){a.integer_descriptor=NULL;}
    result=fm08_uefa_private_qualifier_xml_numbers(comp,node,index,c.teams,c.matches,&a,&writes,&rollbacks);
    fm08_uefa_private_log("UEFA qualifier XML cup%d stage%d teams%d ties%d result%d writes%d rollbacks%d BEFORE round allocation\n",
        *(const int *)((const byte *)comp+0x14),index,c.teams,c.matches,result,writes,rollbacks);
    return result;
}

int __cdecl fm08_uefa_private_phase_xml_year(const void *comp,void *root,int year,
    const fm08_uefa_private_xml_numbers_api *a,int *writes,int *rollbacks)
{
    void *outer=NULL,*list=NULL,*entry=NULL,*record=NULL,*cell=NULL,*index=NULL,*fixtures=NULL;
    unsigned int backup[3]={0},before[3]={0},desired[3];int old=0,started=0,ok=0,restored=1,cleanup=1;
    if(!writes||!rollbacks||writes==rollbacks)return 0;*writes=*rollbacks=0;
    if(!comp||!root||year<1901||year>=2200||!a||a->abi!=1||!a->find||!a->list||!a->record
        ||!a->item||!a->integer||!a->assign||!a->held||!a->destroy||!a->integer_descriptor
        ||*(const void *const *)a->integer_descriptor!=a->integer_type)return 0;
    __try{
        if(a->held(a->context,comp,0,year,0)!=1)goto finished;
        outer=a->find(root,NULL,0x6C676678u);
        if(!xml_cell_type(outer,a->list_type)||(list=a->list(outer,NULL))==NULL
            ||*(const short *)((const byte *)list+8)!=1)goto finished;
        entry=a->item(list,NULL,0);
        if(!xml_cell_type(entry,a->record_type)||(record=a->record(entry,NULL))==NULL)goto finished;
        index=a->find(record,NULL,0x696E6478u);fixtures=a->find(record,NULL,0x6C676678u);
        if(!index||a->integer(index,NULL)!=0||!xml_cell_type(fixtures,a->list_type)
            ||!a->list(fixtures,NULL))goto finished;
        cell=a->find(record,NULL,0x79656172u);
        if(!cell||(!xml_cell_type(cell,a->integer_type)&&!xml_cell_type(cell,a->string_type)))goto finished;
        memcpy(before,cell,12);old=a->integer(cell,NULL);
        if(before[2]!=0x79656172u||old<1901||old>=2200||a->held(a->context,comp,0,year,0)!=1)goto finished;
        if(old==year){ok=1;goto finished;}
        // Owning copy: assignment may release a compiled STRING attribute.
        backup[2]=before[2];
        if(a->assign(backup,NULL,cell)!=backup||backup[1]!=before[1]||a->integer(backup,NULL)!=old)goto finished;
        if(a->held(a->context,comp,0,year,0)!=1)goto finished;
        desired[0]=(unsigned int)year;desired[1]=(unsigned int)a->integer_descriptor;desired[2]=before[2];started=1;
        if(a->assign(cell,NULL,desired)!=cell)goto finished;++*writes;
        ok=xml_cell_type(cell,a->integer_type)&&((unsigned int *)cell)[0]==(unsigned int)year
            &&((unsigned int *)cell)[1]==desired[1]&&((unsigned int *)cell)[2]==before[2]
            &&a->integer(cell,NULL)==year&&a->find(root,NULL,0x6C676678u)==outer
            &&a->list(outer,NULL)==list&&*(const short *)((const byte *)list+8)==1
            &&a->item(list,NULL,0)==entry&&a->record(entry,NULL)==record
            &&a->find(record,NULL,0x79656172u)==cell&&a->find(record,NULL,0x696E6478u)==index
            &&a->integer(index,NULL)==0&&a->find(record,NULL,0x6C676678u)==fixtures
            &&a->held(a->context,comp,0,year,0)==1;
finished:;
    }__except(EXCEPTION_EXECUTE_HANDLER){ok=0;}
    if(!ok&&started){
        __try{
            restored=a->assign(cell,NULL,backup)==cell;
            if(restored)++*rollbacks;
            if(((unsigned int *)cell)[1]!=before[1]||((unsigned int *)cell)[2]!=before[2]
                ||a->integer(cell,NULL)!=old)restored=0;
        }__except(EXCEPTION_EXECUTE_HANDLER){restored=0;}
    }
    __try{if(backup[1])a->destroy(backup,NULL);if(backup[1])cleanup=0;}
    __except(EXCEPTION_EXECUTE_HANDLER){cleanup=0;}
    return !cleanup||!restored?-1:ok?1:0;
}
static int __cdecl phase_xml_held(void *raw,const void *comp,int index,int year,int unused)
{
    qualifier_xml_context *c=raw;(void)unused;
    return c&&c->comp==comp&&!index&&c->teams==year&&production_projection_thread(NULL)==1
        &&!production_projection_loading(NULL)&&!coefficient_projection_busy&&annual_token()==c->token
        &&annual_date()==c->date&&*(const unsigned short *)((const byte *)comp+0xD8)==year
        &&!stage_present(comp,0)&&fm08_uefa_runtime_stage_ready(comp,0)==1;
}
static int phase_xml_prepare(const void *comp)
{
    fm08_uefa_private_xml_numbers_api a;qualifier_xml_context c;int writes,rollbacks,result;
    const byte *types;
    memset(&c,0,sizeof c);c.comp=comp;c.teams=*(const unsigned short *)((const byte *)comp+0xD8);
    c.token=annual_token();c.date=annual_date();memset(&a,0,sizeof a);a.abi=1;a.context=&c;
    a.find=(xml_value)0x00F4C200;a.list=(void *(__fastcall *)(void *,void *))0x00F5BF50;
    a.record=(void *(__fastcall *)(void *,void *))0x00F5BF40;a.item=qualifier_xml_item;
    a.integer=(int (__fastcall *)(void *,void *))0x00F5BDA0;a.assign=(void *(__fastcall *)(void *,void *,const void *))0x00F5BCA0;
    a.list_type=(void *)0x0166E21C;a.record_type=(void *)0x0166E1A4;a.integer_type=(void *)0x0166DDE4;
    a.string_type=(void *)0x0166DC7C;a.destroy=(void (__fastcall *)(void *,void *))0x00F5BC90;a.held=phase_xml_held;
    types=*(const byte *const *)0x01B24238;
    if(!types||*(const void *const *)(types+0x10)!=a.integer_type)return 0;
    a.integer_descriptor=types+0x10;
    result=fm08_uefa_private_phase_xml_year(comp,(byte *)comp+0xB8,c.teams,&a,&writes,&rollbacks);
    fm08_uefa_private_log("UEFA phase fixture selector cup%d year%d result%d writes%d rollbacks%d BEFORE phase0 allocation\n",
        *(const int *)((const byte *)comp+0x14),c.teams,result,writes,rollbacks);
    return result;
}

static int __fastcall stage_allowed(void *comp,void *unused,void *node)
{
    int index=stage_index(node,NULL),result;
    (void)unused;
    if(coefficient_projection_busy)annual_hold(-91,0,0);
    __try {
        if(comp&&index>=0&&initial_owner_and_pump(comp)&&stage_present(comp,index))return 0; // outer selector skips nested-created stage
    }__except(EXCEPTION_EXECUTE_HANDLER){annual_hold(-58,0,0);}
    result=fm08_uefa_runtime_stage_ready(comp,index);
    if(result==1&&index==0&&!production_projection_loading(NULL)&&phase_xml_prepare(comp)!=1)
        annual_hold(-113,comp?*(const int *)((const byte *)comp+0x14):0,comp?*(const unsigned short *)((const byte *)comp+0xD8):0);
    if(result==1&&index>=6&&qualifier_xml_prepare(comp,node,index)!=1)
        annual_hold(-97,comp?*(const int *)((const byte *)comp+0x14):0,comp?*(const unsigned short *)((const byte *)comp+0xD8):0);
    if(result<0)fm08_uefa_private_log("UEFA stage construction REFUSED: comp%d season%d stage%d; invalid modern state, no stock fallback\n",
        comp?*(const int *)((const byte *)comp+0x14):0,
        comp?*(const unsigned short *)((const byte *)comp+0xD8):0,index);
    return result;
}

static int stage_stop(const fm08_uefa_private_stage_api *api,int reason,int uid,int year,
    const fm08_uefa_financial_delta *delta)
{
    int captured=0;
    if(delta&&(delta->events||delta->credits))captured=api->capture_partial();
    api->log("UEFA financial stage HELD: cup%d year%d reason%d returnedCredits%d financialEvents%d partialWorldCapture%d; receipts retained, no stock fallback\n",
        uid,year,reason,delta?delta->credits:0,delta?delta->events:0,captured);
    api->hold(reason,uid,year);return 0; // production hold never returns; owned tests do
}
static int stage_canonical(const fm08_uefa_private_stage_api *api,const fm08_uefa_runtime_full_snapshot *p,
    void **canonical,int *year,int *phases)
{
    static const int uids[3]={1301394,1301396,99000001};int c;
    *year=p->phase_season;*phases=0;
    if(p->annual.abi&&!(p->annual_flags&5u))*year=p->annual.season;
    if(*year<1900||*year>2200)return 0;
    for(c=0;c<3;c++){
        const byte *owner=canonical[c]=api->competition(uids[c]);const void *const *stages;const byte *phase;
        if(!owner||*(const void *const *)owner!=api->comp_vtable||*(const int *)(owner+0x14)!=uids[c]
            ||owner[0xE9]!=(c?22:21))return 0;
        if(*(const unsigned short *)(owner+0xD8)!=*year
            &&!(p->annual.abi&&!(p->annual_flags&5u)&&p->annual.completed!=0x7FFFFu
                &&*(const unsigned short *)(owner+0xD8)==p->phase_season))return 0;
        stages=*(const void *const *const *)(owner+0xD0);phase=owner[0xD4]&&stages?stages[0]:NULL;
        if(phase){if(*(const void *const *)phase!=api->league_vtable||phase[0x18]||phase[0x38]!=36
                ||*(const void *const *)(phase+0x30)!=owner)return 0;(*phases)++;}
    }return 1;
}
static int stage_final_masks(const fm08_uefa_runtime_full_snapshot *p)
{int c;for(c=0;c<3;c++)if(p->phase.status.completed_stages[c]!=63u||p->phase.knockout[c].completed!=23)return 0;return 1;}
static int stage_finals(const fm08_uefa_private_stage_api *api,void **canonical)
{
    int c;for(c=0;c<3;c++){
        const byte *comp=canonical[c],*final;const void *const *stages=*(const void *const *const *)(comp+0xD0);
        if(comp[0xD4]<6||!stages||!(final=stages[5])||*(const void *const *)final!=api->cup_vtable
            ||final[0x18]!=5||final[0x20]!=1||*(const void *const *)(final+0x30)!=comp)return 0;
    }return 1;
}
static int stage_settle(const fm08_uefa_private_stage_api *api,int financial,fm08_uefa_financial_world *owner,
    unsigned int epoch,fm08_uefa_financial_delta *delta)
{
    memset(delta,0,sizeof *delta);
    return financial==2?api->modern_settle&&api->modern_settle(epoch):fm08_uefa_financial_world_entry(owner,epoch,delta);
}
static int stage_body(void *comp,const fm08_uefa_private_stage_api *api,int financial,
    fm08_uefa_runtime_full_snapshot *p,unsigned int epoch,int uid)
{
    static const int uids[3]={1301394,1301396,99000001};
    void *canonical[3];int c,year=0,phases=0,active,activate_needed;
    fm08_uefa_financial_world *owner=NULL;fm08_uefa_financial_delta delta={0,0};
    if(financial){
        if(!api->export_raw(p,sizeof *p)||p->abi!=2||p->bytes!=sizeof *p||p->phase.status.world_epoch!=epoch
            ||p->phase.status.last_error||!stage_canonical(api,p,canonical,&year,&phases))return stage_stop(api,-70,uid,year,NULL);
        if(financial==1){owner=api->owner();if(!owner)return stage_stop(api,-71,uid,year,NULL);}
        else if(financial!=2||!api->modern_settle||!api->modern_can_advance)return stage_stop(api,-71,uid,year,NULL);
        active=(p->annual_flags&5u)!=4u&&(!p->annual.abi||(p->annual_flags&1u));
        if(active&&stage_final_masks(p)&&(phases!=3||!stage_finals(api,canonical)))return stage_stop(api,-73,uid,year,NULL);
        // EVERY active callback can resume frozen unpaid entry receipts. This
        // precedes both the activation early return and the pump-marker return.
        if(active&&phases==3&&!stage_settle(api,financial,owner,epoch,&delta))return stage_stop(api,-72,uid,year,&delta);
        if(delta.events||delta.credits)api->log("UEFA entry settled year%d: returnedCredits%d financialEvents%d\n",year,delta.credits,delta.events);
        if(financial==1&&active&&stage_final_masks(p)){
            if(phases!=3||!stage_finals(api,canonical))return stage_stop(api,-73,uid,year,NULL);
            // ALL3 finals, after Runtime.complete, BEFORE activation can return.
            if(!fm08_uefa_financial_world_tv(owner,epoch,&delta))return stage_stop(api,-74,uid,year,&delta);
            if(delta.events||delta.credits)api->log("UEFA TV settled year%d: returnedCredits%d financialEvents%d\n",year,delta.credits,delta.events);
        }
        activate_needed=p->annual.abi&&p->annual.completed==0x7FFFFu&&!(p->annual_flags&1u);
        if(activate_needed){
            // Initial4/6 has no preceding116. Ordinary annual renewal MUST
            // pass the retained complete archive gate BEFORE any activation RNG.
            if(!(p->annual_flags&4u)&&!(financial==2?api->modern_can_advance(epoch):fm08_uefa_financial_world_can_advance(owner,epoch)))
                return stage_stop(api,-76,uid,year,NULL);
            if(!api->activate())return stage_stop(api,-77,uid,year,NULL);
        }else if(!(p->annual_flags&1u)||phases==3)return 1;
        if(!api->export_raw(p,sizeof *p)||p->phase.status.world_epoch!=epoch||!(p->annual_flags&1u)
            ||!stage_canonical(api,p,canonical,&year,&phases))return stage_stop(api,-78,uid,year,NULL);
    }else{
        // Exact former optional-money behavior for the untouched legacy mode.
        if(!api->activate())return 1;year=*(const unsigned short *)((const byte *)comp+0xD8);
        for(c=0;c<3;c++)canonical[c]=api->competition(uids[c]);
    }
    if(phase_pump_epoch==epoch&&phase_pump_year==year){
        if(financial){
            if(phases!=3)return stage_stop(api,-79,uid,year,NULL);
            if(!stage_settle(api,financial,owner,epoch,&delta))return stage_stop(api,-72,uid,year,&delta);
        }return 1;
    }
    for(c=0;c<3;c++)if(!canonical[c]||api->stage_ready(canonical[c],0)!=1){
        if(financial)return stage_stop(api,-80,uid,year,NULL);
        api->log("UEFA %d phase construction refused: canonical cup%d not ready\n",year,uids[c]);return 0;
    }
    phase_pump_epoch=epoch;phase_pump_year=year; // guard native selector reentry
    for(c=0;c<3;c++)fm08_uefa_private_call_selector(canonical[c],api->selector);
    for(c=0;c<3;c++){
        const byte *object=canonical[c];const void *const *stages=*(const void *const *const *)(object+0xD0);
        const byte *phase=object[0xD4]&&stages?stages[0]:NULL;
        if(!phase||*(const void *const *)phase!=api->league_vtable||phase[0x18]||phase[0x38]!=36
            ||*(const void *const *)(phase+0x30)!=object){
            phase_pump_epoch=0;phase_pump_year=0;
            if(financial)return stage_stop(api,-81,uid,year,NULL);
            api->log("UEFA %d phase construction refused: missing verified native phase0 cup%d\n",year,uids[c]);return 0;
        }
    }
    if(financial){
        if(!api->export_raw(p,sizeof *p)||p->phase.status.world_epoch!=epoch||!stage_canonical(api,p,canonical,&year,&phases)
            ||phases!=3)return stage_stop(api,-82,uid,year,NULL);
        if(!stage_settle(api,financial,owner,epoch,&delta))return stage_stop(api,-72,uid,year,&delta);
        if(delta.events||delta.credits)api->log("UEFA entry settled after3phase0 year%d: returnedCredits%d financialEvents%d\n",year,delta.credits,delta.events);
    }
    api->log("UEFA %d: completed qualifiers activated all three verified native league phases\n",year);return 1;
}
int __cdecl fm08_uefa_private_stage_complete_with_api(void *comp,void *unused,void *stage,
    const fm08_uefa_private_stage_api *api)
{
    static const int uids[3]={1301394,1301396,99000001};
    fm08_uefa_runtime_status state;fm08_uefa_runtime_full_snapshot *p;const void *dependency;
    int uid,cup,mode,result=1;
    if(!api||api->abi!=1||!api->complete||!api->status||!api->export_raw||!api->ready||!api->mode||!api->loading
        ||!api->on_game_thread||!api->competition||!api->stage_ready||!api->activate||!api->selector||!api->owner
        ||!api->capture_partial||!api->log||!api->hold||!api->comp_vtable||!api->league_vtable||!api->cup_vtable)return 0;
    dependency=fm08_uefa_completed_dependency(comp,stage,api->comp_vtable,api->league_vtable,api->cup_vtable);
    if(dependency&&api->competition(*(const int *)((const byte *)dependency+0x14))!=dependency)dependency=NULL;
    api->complete(comp,unused,stage); // original generic callback remains outside Runtime.state_lock
    if(!comp)return 1;uid=*(const int *)((const byte *)comp+0x14);
    for(cup=0;cup<3&&uids[cup]!=uid;cup++){}if(cup==3||api->competition(uid)!=comp)return 1;
    mode=api->mode();if(mode<0)return stage_stop(api,-83,uid,0,NULL);
    api->status(&state);if(!state.configured||state.world_mode!=2)return 1;
    if(dependency){
        if(state.last_error||api->competition(*(const int *)((const byte *)dependency+0x14))!=dependency)
            return stage_stop(api,-112,uid,0,NULL);
        return 1; // dependency forwarding is not a financial completion of target
    }
    if(mode&&api->loading())return 1; // archive replay must not pay or draw
    if(mode&&(!api->ready()||!api->on_game_thread()))return stage_stop(api,-75,uid,0,NULL);
    // Reentrant completion already forwarded/published above; its financial
    // work is deferred to the owning outer wrapper, never a second payer.
    if(InterlockedCompareExchange(&stage_payment_busy,1,0))return 1;
    p=malloc(sizeof *p);if(!p){InterlockedExchange(&stage_payment_busy,0);return stage_stop(api,-84,uid,0,NULL);}
    __try {result=stage_body(comp,api,mode,p,state.world_epoch,uid);}
    __except(EXCEPTION_EXECUTE_HANDLER){result=stage_stop(api,-85,uid,0,NULL);}
    free(p);InterlockedExchange(&stage_payment_busy,0);return result;
}
static void *__cdecl stage_lookup(int uid){return ((uefa_team_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,uid);}
static int __cdecl stage_loading(void){return fm08_uefa_private_load_control.active||fm08_uefa_private_world_load_control.active
    ||fm08_uefa_private_modern_load_control.active;}
static int __cdecl stage_thread(void)
{
    unsigned int thread=GetCurrentThreadId();fm08_uefa_runtime_status status;
    financial_load_view view;const financial_load_header *load=&view.h;
    if(financial_game_thread&&financial_game_thread==thread)return 1;
    if(!financial_load_read(&view))return 0;
    // A fresh load-only process may reconstruct existing generic COMPs without
    // running fresh setup. Bind ONLY the verified completed load's own thread.
    if(!load->active&&load->phase==7&&load->result==1&&load->generation&&load->thread==thread){
        fm08_uefa_runtime_read_status(&status);
        if(status.world_epoch==load->epoch){financial_game_thread=thread;return 1;}
    }return 0;
}
static int __cdecl stage_activate(void){return fm08_uefa_runtime_activate_seeded_phases(fm08_uefa_game_rng,(void *)0x01B212B8,fm08_uefa_private_log);}
static int __cdecl stage_partial(void)
{fm08_uefa_runtime_full_snapshot *p=malloc(sizeof *p);int r=p?fm08_uefa_private_world_capture_full(p,sizeof *p):0;free(p);return r;}
static int __cdecl stage_modern_settle(unsigned int epoch)
{return fm08_uefa_private_modern_money(epoch,annual_token(),annual_date());}
static const fm08_uefa_private_stage_api stage_api={1,fm08_uefa_runtime_complete,fm08_uefa_runtime_read_status,
    fm08_uefa_runtime_export_full,fm08_uefa_runtime_ready,fm08_uefa_private_world_mode,stage_loading,stage_thread,
    stage_lookup,fm08_uefa_runtime_stage_ready,stage_activate,(fm08_uefa_private_selector)0x00D7CE90,
    fm08_uefa_private_financial_world_owner,stage_partial,fm08_uefa_private_log,annual_hold,
    (void *)0x015F6D4C,(void *)0x015FF21C,(void *)0x015F6914,stage_modern_settle,fm08_uefa_private_modern_can_advance};
static void __fastcall stage_completed(void *comp,void *unused,void *stage)
{
    fm08_uefa_runtime_status before={0},after={0};int c=-1,uid=0,watched=0;
    if(coefficient_projection_busy)annual_hold(-92,0,0);
    if(comp&&stage&&((const byte *)stage)[0x18]==5&&fm08_uefa_runtime_ready()){
        uid=*(const int *)((const byte *)comp+0x14);
        c=uid==1301394?0:uid==1301396?1:uid==99000001?2:-1;
        if(c>=0){fm08_uefa_runtime_read_status(&before);
            watched=before.world_mode==2&&before.world_epoch&&!before.last_error&&!(before.completed_stages[c]&32u);}
    }
    if(!fm08_uefa_private_stage_complete_with_api(comp,unused,stage,&stage_api))return;
    if(watched){
        fm08_uefa_runtime_read_status(&after);
        if(after.world_mode==2&&after.world_epoch==before.world_epoch&&!after.last_error
            &&after.completed_stages[c]==63u&&fm08_uefa_runtime_ready()){
            if(fm08_uefa_history_finish(comp)<1)annual_hold(-140,uid,*(const unsigned short *)((const byte *)comp+0xD8));
            fm08_uefa_private_log("UEFA native trophy history verified after actual final: cup%d season%d\n",uid,
                *(const unsigned short *)((const byte *)comp+0xD8));
            // A pre-July NEW career may simulate an entire previous UEFA year
            // after setup's first sync. The last actual final makes its source
            // available; refresh the current unplayed SC now, not only on load.
            // The selector still waits for ALL three verified final masks.
            if(fm08_uefa_supercup_native_sync()<0)annual_hold(-149,1301397,
                *(const unsigned short *)((const byte *)comp+0xD8));
        }
    }
}
int __fastcall fm08_uefa_private_collect(void *comp,void *unused,void *node,void *array)
{
    int result,uid,mode;
    if(coefficient_projection_busy)annual_hold(-93,0,0);
    result=fm08_uefa_runtime_collect(comp,unused,node,array);
    mode=fm08_uefa_private_world_mode();if(result!=1||!comp||(mode!=1&&mode!=2))return result;
    uid=*(const int *)((const byte *)comp+0x14);
    if(uid!=1301394&&uid!=1301396&&uid!=99000001)return result;
    if(stage_loading()||!stage_thread())annual_hold(-111,uid,2);
    // Native CL E1DF80/E21A30 and OpenFM generic run_chain register this
    // field explicitly. Generic D7C950 only constructs the stage itself.
    __try {
        if(!fm08_uefa_register_entrant_stats(comp,array,(void *)0x01B1ECD0,
            (uefa_team_lookup)0x00C21640,(uefa_register_stats)0x00D7BC00))annual_hold(-111,uid,0);
    }__except(EXCEPTION_EXECUTE_HANDLER){annual_hold(-111,uid,1);}
    return result;
}
void __fastcall fm08_uefa_private_result(void *comp,void *unused,void *stats)
{
    unsigned int caller=(unsigned int)_ReturnAddress();(void)unused;
    if(coefficient_projection_busy)annual_hold(-94,0,0);
    fm08_uefa_runtime_result_from_caller(comp,stats,caller);
}

static void __cdecl private_setup(void *group)
{
    int mode;
    if(coefficient_projection_busy)annual_hold(-95,0,0);
    mode=fm08_uefa_private_world_bootstrap_before_setup();
    if(mode<0)annual_hold(-60,0,0);
    if(mode){
        unsigned int thread=GetCurrentThreadId();financial_load_view view;
        if(!financial_load_read(&view))annual_hold(-86,0,0);
        if(financial_game_thread&&financial_game_thread!=thread
            &&(!view.h.active||view.h.thread!=thread))annual_hold(-86,0,0);
        financial_game_thread=thread;
    }
    fm08_uefa_runtime_setup(group);
    if(fm08_uefa_private_world_bootstrap_after_setup()<0)annual_hold(-61,0,0);
    if(mode&&fm08_uefa_runtime_ready()){
        void *cl=((uefa_team_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,1301394);
        // Constructor-time selectors may all have deferred before setup had
        // bound every canonical year. Start the SAME idempotent initial owner
        // from this ready setup tail; do not wait for a future fixture/reset.
        if(cl)initial_owner_and_pump(cl);
        if(mode==2&&fm08_uefa_supercup_native_sync()<0)annual_hold(-148,1301397,0);
    }
}
int __cdecl fm08_uefa_private_seed_config(const byte *seed, unsigned int bytes, byte *code, fm08_uefa_runtime_config *config)
{
    static const int uids[3] = {1301394,1301396,99000001};
    unsigned int header[3];
    int cup, i;
    if (!seed || bytes != 8256u || sizeof(fm08_uefa_rank_row) != 76) return 0;
    memcpy(header, seed, sizeof header);
    if (header[0] != 0x55534544 || header[1] != 1 || header[2] != 3) return 0;
    memset(config, 0, sizeof *config);
    config->abi = 4; config->factory.abi = 1;
    config->factory.allocate = (uefa_pool_alloc)0x00C933F0;
    config->factory.release_unconstructed = (uefa_pool_free)0x00C93280;
    config->factory.construct = (uefa_comp_ctor)0x00D805B0;
    config->factory.base_vtable = (void **)0x015F6D4C;
    config->database = (void *)0x01B1ECD0; // global DATABASE object, not a pointer slot
    config->team_lookup = (uefa_team_lookup)0x00C21640; // thunk C1D600, UID + fallback
    config->competition_lookup = (uefa_team_lookup)0x00C21500;
    config->stage_index = stage_index;
    config->original_collector = (uefa_entrant_collector)(code + 0);
    config->original_completion = (uefa_stage_complete)(code + 32);
    config->original_result = (uefa_comp_result)(code + 64);
    config->league_vtable = (void *)0x015FF21C; config->cup_vtable = (void *)0x015F6914;
    config->discipline = fm08_uefa_runtime_discipline;
    seed += 12;
    for (cup = 0; cup < 3; ++cup) {
        memcpy(header, seed, sizeof header); seed += sizeof header;
        if ((int)header[0] != uids[cup] || header[1] != (cup == 2 ? 6u : 8u) || header[2] > 4095u) return 0;
        config->bracket_decisions[cup] = header[2];
        memcpy(config->phase_seed[cup], seed, sizeof config->phase_seed[cup]); seed += sizeof config->phase_seed[cup];
        for (i = 0; i < 36; ++i) config->slot_uids[cup][i] = config->phase_seed[cup][i].uid;
    }
    return 1;
}

static void jump(byte *at, const void *target)
{
    int delta = (int)((const byte *)target - (at + 5));
    at[0] = 0xE9; memcpy(at + 1, &delta, sizeof delta);
}

const void *__cdecl fm08_uefa_private_qualifier_stage_fallback(const void *raw,const void *original,
    const fm08_uefa_private_stage_fallback_api *a)
{
    const byte *comp=raw,*stage;const void *const *items;int count,i;
    if(original)return original;
    if(!a||a->abi!=1||!a->selected||!a->comp_vtable||!a->array_vtable||!a->cup_vtable
        ||a->selected(a->context,comp)!=1)return NULL;
    __try {
        if(!comp||*(const void *const *)comp!=a->comp_vtable
            ||*(const void *const *)(comp+0xCC)!=a->array_vtable)return NULL;
        count=(signed char)comp[0xD4];items=*(const void *const *const *)(comp+0xD0);
        if(count<7||count>13||!items||items[0])return NULL;
        for(i=6;i<count;++i)if((stage=items[i])!=NULL){
            if(*(const void *const *)stage!=a->cup_vtable||stage[0x18]!=(byte)i
                ||*(const void *const *)(stage+0x30)!=comp)return NULL;
            if(*(const void *const *const *)(comp+0xD0)!=items||(signed char)comp[0xD4]!=count
                ||items[i]!=stage||items[0])return NULL;
            if(a->selected(a->context,comp)!=1)return NULL;
            return stage;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){return NULL;}
    return NULL;
}
static int __cdecl stage_fallback_selected(void *unused,const void *raw)
{
    fm08_uefa_runtime_status s;const byte *comp=raw;int uid,ready;(void)unused;
    if(!comp)return 0;fm08_uefa_runtime_read_status(&s);
    if(s.world_mode!=2)return 0;
    uid=*(const int *)(comp+0x14);if(uid!=1301394&&uid!=1301396&&uid!=99000001)return 0;
    if(coefficient_projection_busy||fm08_uefa_private_load_control.active)return -1;
    if(fm08_uefa_private_modern_load_control.active){
        const void *canonical=((uefa_team_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,uid);
        return fm08_uefa_private_modern_load_stage_scope(&fm08_uefa_private_modern_load_control,
            &s,comp,canonical,GetCurrentThreadId())==1?1:-1;
    }
    if(fm08_uefa_private_world_load_control.active){
        const void *canonical=((uefa_team_lookup)0x00C21500)((void *)0x01B1ECD0,NULL,uid);
        return fm08_uefa_private_load_stage_scope(&fm08_uefa_private_world_load_control,
            &s,comp,canonical,GetCurrentThreadId())==1?1:-1;
    }
    if(!fm08_uefa_runtime_ready())return -1;
    ready=fm08_uefa_runtime_stage_ready(comp,0);
    return ready==0||ready==1?1:-1; // canonical receiver/year checked without adoption
}
int __cdecl fm08_uefa_private_load_stage_scope(const fm08_uefa_private_world_load_state *l,
    const fm08_uefa_runtime_status *s,const void *raw,const void *canonical,unsigned int thread)
{
    const byte *comp=raw;int uid;
    __try {
        if(!l||!s||!comp||comp!=canonical||!thread||l->abi!=4||l->bytes!=sizeof *l
            ||l->active!=1||l->phase!=4||!l->generation||l->thread!=thread||!l->epoch
            ||l->begin_decision!=1||l->prestate_decision!=1||l->finish_decision||l->result
            ||l->has_companion!=1||!s->configured||s->world_mode!=2||s->world_epoch!=l->epoch
            ||l->restore.abi!=3||l->restore.bytes!=sizeof l->restore||l->restore.epoch!=l->epoch
            ||l->restore.flags!=1||l->restore.reserved
            ||l->restore.whole_event_sequence!=l->expected_events
            ||l->restore.full.abi!=2||l->restore.full.bytes!=sizeof l->restore.full
            ||l->restore.phase_season!=l->restore.full.phase_season
            ||l->restore.full.phase.abi!=1||l->restore.full.phase.bytes!=sizeof l->restore.full.phase
            ||l->restore.full.phase.status.world_mode!=2||l->restore.full.phase.status.world_epoch!=l->epoch
            ||l->restore.full.event_sequence!=l->expected_events
            ||l->restore.full.annual.abi!=2||l->restore.full.annual.bytes!=sizeof l->restore.full.annual
            ||l->restore.full.annual.season<1901||l->restore.full.annual.season>2200
            ||*(const void *const *)comp!=(const void *)0x015F6D4C)return 0;
        uid=*(const int *)(comp+0x14);
        if((uid!=1301394&&uid!=1301396&&uid!=99000001)
            ||*(const unsigned short *)(comp+0xD8)!=l->restore.full.annual.season)return 0;
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
int __cdecl fm08_uefa_private_modern_load_stage_scope(const fm08_uefa_private_modern_load_state *l,
    const fm08_uefa_runtime_status *s,const void *raw,const void *canonical,unsigned int thread)
{
    const byte *comp=raw;const fm08_uefa_runtime_full_snapshot *p;int uid;
    __try {
        if(!l||!s||!comp||comp!=canonical||!thread||l->abi!=5||l->bytes!=sizeof *l
            ||l->active!=1||l->phase!=4||!l->generation||l->thread!=thread||!l->epoch
            ||l->begin_decision!=1||l->prestate_decision!=1||l->finish_decision||l->result
            ||l->has_companion!=1||!s->configured||s->world_mode!=2||s->world_epoch!=l->epoch
            ||l->restore.abi!=4||l->restore.bytes!=sizeof l->restore||l->restore.epoch!=l->epoch
            ||l->restore.flags!=2||l->restore.reserved||l->restore.whole_event_sequence!=l->expected_events
            ||l->restore.phase_season!=l->restore.full.phase_season)return 0;
        p=&l->restore.full;
        if(p->abi!=2||p->bytes!=sizeof *p||p->phase.abi!=1||p->phase.bytes!=sizeof p->phase
            ||p->phase.status.world_mode!=2||p->phase.status.world_epoch!=l->epoch||p->event_sequence!=l->expected_events
            ||p->annual.abi!=2||p->annual.bytes!=sizeof p->annual||p->annual.season<1901||p->annual.season>2200
            ||*(const void *const *)comp!=(const void *)0x015F6D4C)return 0;
        uid=*(const int *)(comp+0x14);
        return (uid==1301394||uid==1301396||uid==99000001)&&*(const unsigned short *)(comp+0xD8)==p->annual.season;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static const void *__cdecl qualifier_stage_fallback(const void *comp,const void *original)
{
    static const fm08_uefa_private_stage_fallback_api a={1,NULL,stage_fallback_selected,
        (const void *)0x015F6D4C,(const void *)0x015F6A08,(const void *)0x015F6914};
    static volatile LONG logged_epoch[3];fm08_uefa_runtime_status before,after;
    const byte *stage;int uid,cup,selected,year;unsigned int token,date,thread,load_generation,load_epoch;
    financial_load_view load;int has_load;
    if(original)return original;
    selected=stage_fallback_selected(NULL,comp);if(!selected)return original;
    uid=*(const int *)((const byte *)comp+0x14);cup=uid==1301394?0:uid==1301396?1:2;
    year=*(const unsigned short *)((const byte *)comp+0xD8);
    if(selected!=1)annual_hold(-108,uid,year);
    fm08_uefa_runtime_read_status(&before);token=annual_token();date=annual_date();
    has_load=financial_load_read(&load);load_generation=has_load&&load.h.active?load.h.generation:0;
    load_epoch=has_load?load.h.epoch:0;
    // Native valuation/info workers also query this fallback. The resolver
    // performs reads only; the writer-thread guards for setup/finance/selector
    // remain untouched. Do not bind financial_game_thread from a reader.
    stage=fm08_uefa_private_qualifier_stage_fallback(comp,original,&a);
    if(!stage)annual_hold(-107,uid,year);
    fm08_uefa_runtime_read_status(&after);
    if(before.world_epoch!=after.world_epoch||after.world_mode!=2||after.setup_status<1
        ||annual_token()!=token||annual_date()!=date
        ||*(const unsigned short *)((const byte *)comp+0xD8)!=year
        ||stage_fallback_selected(NULL,comp)!=1)annual_hold(-109,uid,year);
    if(load_generation&&(!financial_load_read(&load)||load.h.active!=1
        ||load.h.generation!=load_generation||load.h.epoch!=load_epoch))annual_hold(-110,uid,year);
    thread=GetCurrentThreadId();
    if(thread!=financial_game_thread)InterlockedIncrement(&stage_fallback_worker_queries[cup]);
    // Existing private log ring has one writer. Readers use atomic diagnostic
    // counters instead of publishing concurrent messages into that ring.
    else if((unsigned int)InterlockedExchange(&logged_epoch[cup],(LONG)after.world_epoch)!=after.world_epoch){
        fm08_uefa_private_log("UEFA native stage-info fallback cup%d: absent phase0 uses verified existing qualifier%d; no placeholder stage\n",uid,stage[0x18]);}
    return stage;
}
unsigned int __cdecl fm08_uefa_private_stage_fallback_guard(byte *code,unsigned int bytes,
    const void *resolver,const void *continuation)
{
    int delta;
    if(!code||bytes!=30||!resolver||!continuation)return 0;
    // Preserve original stack, registers and flags; only saved EAX gets the
    // resolved stage. Replay MOV ECX,[ESP+34]; MOV EDX,[EAX] at exact old ESP.
    memcpy(code,"\x9C\x60\xFC\x50\x53\xE8",6);
    delta=(int)((const byte *)resolver-(code+10));memcpy(code+6,&delta,4);
    memcpy(code+10,"\x83\xC4\x08\x89\x44\x24\x1C\x61\x9D\x8B\x4C\x24\x34\x8B\x10",15);
    jump(code+25,continuation);return 30;
}

int __cdecl fm08_uefa_private_install_status(void) { return installed; }

unsigned int __cdecl fm08_uefa_private_match_guard(byte *code, unsigned int bytes,
    const void *predicate, const void *single_table, const void *original)
{
    int delta;
    if (!code || bytes < 35 || !predicate || !single_table || !original) return 0;
    // Preserve every register and EFLAGS, including DF, around the C predicate.
    // True: continue after the obsolete subgroup-only CL filter. False: replay
    // exactly the displaced MOV ECX,[ESI+5C]; MOV EAX,[ECX], then continue stock.
    memcpy(code, "\x9C\x60\xFC\x56\xE8", 5);
    delta = (int)((const byte *)predicate - (code + 9)); memcpy(code + 5, &delta, 4);
    memcpy(code + 9, "\x83\xC4\x04\x85\xC0\x74\x07\x61\x9D", 9);
    jump(code + 18, single_table);
    memcpy(code + 23, "\x61\x9D\x8B\x4E\x5C\x8B\x01", 7);
    jump(code + 30, original);
    return 35;
}

unsigned int __cdecl fm08_uefa_private_stage_guard(byte *code,unsigned int bytes,
    const void *predicate,const void *original)
{
    int delta;
    if(!code||bytes<35||!predicate||!original)return 0;
    // [pushad+flags]+40 is the native XML argument, saved ECX is+24.
    // Pushing the argument shifts saved ECX to+28. The fastcall predicate
    // consumes that copied argument. Neither path changes the caller's arg.
    memcpy(code,"\x9C\x60\xFC\x8B\x44\x24\x28\x50\x8B\x4C\x24\x1C\x33\xD2\xE8",15);
    delta=(int)((const byte *)predicate-(code+19));memcpy(code+15,&delta,4);
    memcpy(code+19,"\x85\xC0\x7E\x07\x61\x9D",6);
    jump(code+25,original);
    memcpy(code+30,"\x61\x9D\xC2\x04\x00",5);
    return 35;
}
unsigned int __cdecl fm08_uefa_private_annual_guard(byte *code,unsigned int bytes,
    const void *predicate,const void *original)
{
    int delta,i;
    if(!code||bytes<46||!predicate||!original)return 0;
    memcpy(code,"\x9C\x60\xFC",3);
    // Native args after pushfd/pushad: COMP40,A44,B48,C52. Four PUSH[ESP+52]
    // copy C,B,A,COMP in that order; saved manager ECX then moves24->40.
    for(i=0;i<4;++i)memcpy(code+3+i*4,"\xFF\x74\x24\x34",4);
    memcpy(code+19,"\x8B\x4C\x24\x28\x33\xD2\xE8",7);
    delta=(int)((const byte *)predicate-(code+30));memcpy(code+26,&delta,4);
    memcpy(code+30,"\x85\xC0\x7E\x07\x61\x9D",6);jump(code+36,original);
    memcpy(code+41,"\x61\x9D\xC2\x10\x00",5);return 46;
}

// Private fresh-start diagnostic: preserve the original parser call and its
// Win32 last-error state. Observers own no sporting/filtering authority.
int __cdecl fm08_uefa_private_retention_dispatch(void *database,void *folder,void *extension,
    fm08_uefa_retention_original original,fm08_uefa_retention_observer observer)
{
    DWORD error=GetLastError();
    if(!original)return 0;
    if(observer)observer(database,0);SetLastError(error);
    original(database,NULL,folder,extension);error=GetLastError();
    if(observer)observer(database,1);SetLastError(error);return 1;
}
static void __cdecl retention_observe(const void *database,int after)
{
    static const byte getter[]={0x8B,0x44,0x24,4,0x85,0xC0,0x7C,0x0E,0x3B,0x41,8,0x7D,9,0x8B,0x49,4,0x8B,4,0x81,0xC2,4,0};
    const byte *table,*array,*team=NULL,*club;const void *const *items;int n,capacity,i,hits=0;
    if(database!=(const void *)0x01B1ECD0){
        fm08_uefa_private_log("UEFA retention probe %s DDT: caller database=%p differs from canonical; no object read\n",after?"after":"before",database);return;}

    __try {
        table=*(const byte *const *)((const byte *)database+0x68);
        if(!table)goto unavailable;
        array=*(const byte *const *)(table+4);if(!array)goto unavailable;
        n=*(const int *)(array+8);capacity=*(const int *)(array+12);
        if(n<0||capacity<n||capacity>100000)goto unavailable;
        if(memcmp(*(const void *const *)((const byte *)*(const void *const *)array+0x2C),getter,sizeof getter))goto unavailable;
        items=*(const void *const *const *)(array+4);if(n&&!items)goto unavailable;
        for(i=0;i<n;++i){const byte *candidate=items[i];
            if(candidate&&*(const int *)(candidate+0x14)==1300727){team=candidate;++hits;}}
        if(hits!=1){fm08_uefa_private_log("UEFA retention probe %s DDT: Banga TEAM1300727 hits%d TEAMcount%d; no data changed\n",after?"after":"before",hits,n);return;}
        club=team[0x40]?NULL:*(const byte *const *)(team+0x38);
        fm08_uefa_private_log("UEFA retention probe %s DDT: Banga TEAM1300727 count%d kind%d backing%d flag34=%u flag35=%u clubUID%d clubFlagsEC=%u clubChildren%d roster%d; no data changed\n",
            after?"after":"before",n,*(const int *)(team+0x3C),team[0x40],team[0x34],team[0x35],
            club?*(const int *)(club+0x14):0,club?*(const unsigned short *)(club+0xEC):0,
            club?(int)*(const signed char *)(club+0x6C):0,(int)*(const short *)(team+0xB8));return;
unavailable:
        fm08_uefa_private_log("UEFA retention probe %s DDT: source table not available; no data changed\n",after?"after":"before");
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        fm08_uefa_private_log("UEFA retention probe %s DDT: unsupported source read refused; original parser preserved\n",after?"after":"before");
    }
}
// Pinned C5B398 is thiscall(DATABASE,folder,extension), callee C5B040 RET8.
static void __fastcall private_retention_files(void *database,void *unused,void *folder,void *extension)
{
    (void)unused;
    fm08_uefa_private_retention_dispatch(database,folder,extension,
        (fm08_uefa_retention_original)0x00C5B040,
        extension==(void *)0x01B1EF48?retention_observe:NULL);
}

// C2D209 is the final CLUB retention predicate, not a player-creation path.
// The stock RETAIN_PLAYERS flag alone cannot retain a club with no players.
// Extend only explicit DDT marks on an exact one-senior-team empty CLUB.
static int keep_marked_empty_club(const byte *club)
{
    const byte *team;const byte *const *items;
    if(!club)return 0;
    __try {
        if(*(const void *const *)club!=(const void *)0x015996C4
            ||*(const int *)(club+0x14)<=0||(club[0xEC]&8)!=8
            ||*(const void *const *)(club+0x64)!=(const void *)0x012274B4
            ||*(const signed char *)(club+0x6C)!=1)return 0;
        items=*(const byte *const *const *)(club+0x68);if(!items)return 0;
        team=items[0];if(!team)return 0;
        return *(const void *const *)team==(const void *)0x015A9E0C
            &&*(const int *)(team+0x14)==*(const int *)(club+0x14)
            &&*(const int *)(team+0x3C)==0&&team[0x40]==0
            &&*(const void *const *)(team+0x38)==club
            &&*(const short *)(team+0xB8)==0;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return 0;}
}
int __cdecl fm08_uefa_private_retain_dispatch(void *club,int enabled,
    fm08_uefa_retention_predicate original,int *kept)
{
    int result;DWORD error;
    if(kept)*kept=0;
    if(!original)return 0;
    result=original(club,NULL);error=GetLastError();
    if(enabled&&!(result&255)&&keep_marked_empty_club((const byte *)club)){
        result=1;if(kept)*kept=1;
    }
    SetLastError(error);return result;
}
static int __fastcall private_keep_empty_marked(void *club,void *unused)
{
    int kept=0,result;DWORD error;(void)unused;
    result=fm08_uefa_private_retain_dispatch(club,installed==1,
        (fm08_uefa_retention_predicate)0x00C5E840,&kept);
    error=GetLastError();
    if(kept)fm08_uefa_private_log("UEFA retention: explicitly marked empty CLUB%d retained with native identity; no players created\n",*(const int *)((const byte *)club+0x14));
    SetLastError(error);return result;
}

// Cash evidence only. No quote conversion, credit, retry, receipt, RNG or save changes.
// Native leafs remain the ONLY writers; instrumentation is private fresh-start.
static fm08_uefa_xml_award_original native_xml_league_award,native_xml_cup_award;
int __cdecl fm08_uefa_private_xml_award_dispatch(const fm08_uefa_xml_award_call *input,
    fm08_uefa_xml_award_original original,fm08_uefa_xml_award_observer observer,void *context)
{
    fm08_uefa_xml_award_call call;DWORD error=GetLastError();
    if(!input||!original)return 0;call=*input;
    if(observer)observer(context,&call,0);SetLastError(error);
    original(call.stage,NULL,call.team,call.p2,call.p3,call.p4,call.p5);error=GetLastError();
    if(observer)observer(context,&call,1);SetLastError(error);return 1;
}
typedef struct {
    int valid,cup,season,stage,uid,amount,before;
    const void *finance;unsigned int finance_type;
} private_xml_cash_before;
static void __cdecl private_xml_cash_observe(void *context,const fm08_uefa_xml_award_call *call,int after)
{
    private_xml_cash_before *before=context;const byte *stage=call->stage,*team=call->team,*comp,*club,*finance;
    unsigned int kind;int uid,cup,season,number,amount,balance;
    __try {
        if(installed!=1||!stage||!team||(call->endpoint!=1&&call->endpoint!=2)
            ||fm08_uefa_private_world_mode()!=2)return;
        if(*(const void *const *)stage!=(call->endpoint==1?(void *)0x015FF21C:(void *)0x015F6914)
            ||*(const void *const *)team!=(void *)0x015A9E0C||team[0x40]
            ||*(const int *)(team+0x3C))return;
        comp=*(const byte *const *)(stage+0x30);if(!comp||*(const void *const *)comp!=(void *)0x015F6D4C)return;
        cup=*(const int *)(comp+0x14);if(cup!=1301394&&cup!=1301396&&cup!=99000001)return;
        if(stage_lookup(cup)!=comp)return;
        season=*(const unsigned short *)(comp+0xD8);number=stage[0x18];
        if(season<1900||season>2200||(call->endpoint==1?number!=0:number<1||number>126))return;
        uid=*(const int *)(team+0x14);club=*(const byte *const *)(team+0x38);
        if(uid<=0||!club||*(const void *const *)club!=(void *)0x015996C4||*(const int *)(club+0x14)!=uid)return;
        finance=*(const byte *const *)(club+0x11C);if(!finance)return;
        kind=*(const unsigned int *)finance;if(kind!=0x0159865Cu&&kind!=0x015994B4u)return;
        amount=(int)(call->endpoint==1?call->p2:call->p4);if(amount<=0||amount>1000000000)return;
        balance=*(const int *)(finance+4);
        if(!after){before->valid=1;before->cup=cup;before->season=season;before->stage=number;
            before->uid=uid;before->amount=amount;before->before=balance;before->finance=finance;before->finance_type=kind;return;}
        if(before->valid&&before->cup==cup&&before->season==season&&before->stage==number
            &&before->uid==uid&&before->amount==amount&&before->finance==finance&&before->finance_type==kind){
            fm08_uefa_private_log("UEFA XML cash observed endpoint%u cup%d season%d stage%d TEAM%d amountBase%d balanceBefore%d balanceAfter%d delta64%I64d flags%u/%u/%u; native original only\n",
                call->endpoint,cup,season,number,uid,amount,before->before,balance,
                (__int64)balance-(__int64)before->before,call->p3,call->p4,call->p5);
        }else if(before->valid)fm08_uefa_private_log("UEFA XML cash observation unavailable after native return; no inferred payment\n");
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        if(after&&before->valid)fm08_uefa_private_log("UEFA XML cash unsupported observation refused; native call preserved\n");
    }
}
static void __fastcall private_xml_league_award(void *stage,void *unused,void *team,
    unsigned int amount,unsigned int win,unsigned int silent,unsigned int opponent)
{
    fm08_uefa_xml_award_call input={1,stage,team,amount,win,silent,opponent};
    private_xml_cash_before before={0};(void)unused;
    (void)fm08_uefa_private_xml_award_dispatch(&input,native_xml_league_award,private_xml_cash_observe,&before);
}
static void __fastcall private_xml_cup_award(void *stage,void *unused,void *team,
    unsigned int round,unsigned int opponent,unsigned int amount,unsigned int reason)
{
    fm08_uefa_xml_award_call input={2,stage,team,round,opponent,amount,reason};
    private_xml_cash_before before={0};(void)unused;
    (void)fm08_uefa_private_xml_award_dispatch(&input,native_xml_cup_award,private_xml_cash_observe,&before);
}

int __cdecl fm08_uefa_private_install(const byte *seed, unsigned int bytes)
{
    static const unsigned int sites[56] = {0x00D7C8F0,0x00D7CFB0,0x00D6FDC0,0x00E1BFB0,
        0x0086FE90,0x00870EB3,0x00871297,0x00D7C950,0x00D648F0,0x00E20E20,0x00E21F40,0x00E1C4F0,0x00D73E50,0x00E23440,
        0x00DA0805,0x00758FE8,0x00DA0972,0x00778235,0x007775D3,0x00777C1C,0x007590A7,0x00D9FBC3,0x00E25F8F,0x00E2604C,0x00C5B398,0x00C2D209,0x00DC1130,0x00E099F0,
        0x00D9FCFC,0x00781436,0x00781453,0x0078146A,0x009F544A,0x009F5528,0x009F5606,0x009F5654,
        0x015FF318,0x015FF26C,0x00DC9A7F,0x00DC805D,0x00DC8007,0x00966D6F,0x00966D97,0x009C962A,0x009C81FB,0x0160E618,0x00DD60FB,0x004FC6C5,0x004FC616,0x00D74F84,0x00E21DBC,0x00E1E992,0x00E1E9A4,0x009D59DD,0x009D5A03,0x00E26157};
    static const unsigned int single_table[3] = {0x0086FEA5,0x00870ECC,0x008712AC};
    static const int sizes[56] = {6,7,6,5,5,5,5,7,7,7,7,6,6,7,5,5,5,5,5,5,5,5,5,5,5,5,7,7,5,5,5,5,5,5,5,5,4,4,5,5,5,5,5,5,5,4,5,5,5,6,5,5,5,5,5,7}, offsets[4] = {0,32,64,96};
    static const byte original[56][7] = {{0x53,0x55,0x56,0x57,0x8B,0xE9},
        {0x83,0xEC,8,0x53,0x55,0x56,0x57},{0x83,0xEC,0x10,0x53,0x55,0x57},
        {0x5D,0x83,0xC4,8,0xC3},{0x8B,0x4E,0x5C,0x8B,0x01},
        {0x8B,0x4E,0x5C,0x8B,0x01},{0x8B,0x4E,0x5C,0x8B,0x01},
        {0x6A,0xFF,0x68,0x48,0x42,0x1C,0x01},{0x6A,0xFF,0x68,0x30,0x33,0x1C,0x01},
        {0x83,0xEC,0x10,0x8A,0x44,0x24,0x14},{0x6A,0xFF,0x68,0x50,0xD1,0x1C,0x01},
        {0x83,0xEC,0x64,0xB0,0x01,0x53,0},{0x8B,0x4C,0x24,0x34,0x8B,0x10,0},
        {0x6A,0xFF,0x68,0xFB,0xD2,0x1C,0x01},
        {0xE8,0xB6,0x81,0x9B,0xFF},{0xE8,0x93,0xF1,0xFF,0xFF},
        {0xE8,0x69,0x77,0x9D,0xFF},{0xE8,0x56,0xF6,0xFF,0xFF},
        {0xE8,0x78,0xFF,0xFF,0xFF},{0xE8,0x5F,0x98,0x4A,0x00},
        {0xE8,0xF4,0xC0,0x7E,0x00},{0xE8,0x38,0x4B,0xFD,0xFF},
        {0xE8,0x1C,0xC2,0xFF,0xFF},{0xE8,0xAF,0xA0,0xFF,0xFF},{0xE8,0xA3,0xFC,0xFF,0xFF},{0xE8,0x32,0x16,0x03,0x00},{0x6A,0xFF,0x68,0xE8,0x87,0x1C,0x01},{0x6A,0xFF,0x68,0x88,0xC0,0x1C,0x01},
        {0xE8,0xAF,0x18,0x9E,0xFF},{0xE8,0x45,0xA4,0x69,0x00},{0xE8,0x28,0xA4,0x69,0x00},{0xE8,0x11,0xA4,0x69,0x00},
        {0xE8,0x71,0xCD,0x55,0x00},{0xE8,0x93,0xCC,0x55,0x00},{0xE8,0xB5,0xCB,0x55,0x00},{0xE8,0xA7,0xBE,0x22,0x00},
        {0x30,0x9A,0xDC,0x00},{0x40,0xB2,0xDC,0x00},{0xE8,0x1C,0xE5,0xFF,0xFF},
        {0xE8,0x3E,0xD1,0x17,0x00},{0xE8,0xE4,0xD1,0x17,0x00},{0xFF,0x52,0x04,0x8B,0x16},{0xFF,0x52,0x04,0x8B,0x16},
        {0xE8,0x21,0xE6,0xFF,0xFF},{0xE8,0xA0,0x9B,0x58,0x00},
        {0x30,0xC9,0xE1,0x00},{0xE8,0xE0,0xF1,0xFF,0xFF},
        {0xE8,0x86,0xF3,0xA7,0x00},{0xE8,0x35,0xF4,0xA7,0x00},
        {0xFF,0x92,0xB0,0x01,0x00,0x00},
        {0xE8,0x3F,0xCB,0xFF,0xFF},{0xE8,0xC9,0xC0,0x78,0xFF},{0xE8,0xB7,0xC0,0x78,0xFF},
        {0xE8,0x0E,0x43,0xDA,0xFF},{0xE8,0xE8,0x42,0xDA,0xFF},
        {0x66,0x8B,0x15,0x14,0xEE,0xB1,0x01}};
    static const byte selector_prefix[8]={0x83,0xEC,8,0x53,0x55,0x56,0x8B,0xD9};
    static const byte selector_tail[10]={0x5F,0x5E,0x5D,0x5B,0x83,0xC4,8,0xC2,4,0};
    void *targets[56];
    DWORD protections[56], ignored;
    byte *image = (byte *)GetModuleHandleW(NULL), *code, patch[7];
    IMAGE_DOS_HEADER *dos;
    IMAGE_NT_HEADERS32 *nt;
    fm08_uefa_runtime_config config;
    int i, delta;
    if (installed) return installed;
    // Owner checks SHA256. These additional local guards prevent accidentally
    // treating another executable or already-patched module as the pinned FM.
    if (image != (byte *)0x00400000 || *(unsigned short *)image != IMAGE_DOS_SIGNATURE) return installed = -1;
    dos = (IMAGE_DOS_HEADER *)image;
    if (dos->e_lfanew < 0x40 || dos->e_lfanew > 0x1000) return installed = -1;
    nt = (IMAGE_NT_HEADERS32 *)(image + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386
        || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC || nt->OptionalHeader.SizeOfImage != 0x01804000
        || *(void **)(0x015F6D4C) != (void *)0x00D80960) return installed = -1;
    if(*(const void *const *)(0x015F6D4C+0x158)!=(const void *)0x00D7CE90
        ||memcmp((const void *)0x00D7CE90,selector_prefix,sizeof selector_prefix)
        ||memcmp((const void *)0x00D7CFA0,selector_tail,sizeof selector_tail))return installed=-2;
    for (i = 0; i < 56; ++i)
        if (memcmp((const void *)sites[i], original[i], (size_t)sizes[i])) return installed = -2;
#ifdef FM08_PRIVATE_RANKINFO
    if(!fm08_reputation_rankinfo_preflight(image,0x1804000u))return installed=-71;
#endif
    code = (byte *)VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!code) return installed = -3;
    if (!fm08_uefa_private_seed_config(seed, bytes, code, &config)) return installed = -4;
    for (i = 0; i < 3; ++i) {
        memcpy(code + offsets[i], original[i], (size_t)sizes[i]);
        jump(code + offsets[i] + sizes[i], (const byte *)sites[i] + sizes[i]);
    }
    // Same verified setup-tail wrapper as UefaCompetitionPatch.BuildSetupTail:
    // pushfd/pushad/cld/pushEBP/call setup; cleanup; restore; native epilogue.
    memcpy(code + 96, "\x9C\x60\xFC\x55\xE8", 5);
    delta = (int)((const byte *)private_setup - (code + 105)); memcpy(code + 101, &delta, 4);
    memcpy(code + 105, "\x83\xC4\x04\x61\x9D", 5); memcpy(code + 110, original[3], 5);
    // Three compiler-inlined copies of the same legacy CL subgroup filter:
    // immediate predicate86FC40 and match queue paths870BE0/871040. All were
    // identified in the pinned complete code, not guessed from the second crash.
    for (i = 0; i < 3; ++i)
        if (!fm08_uefa_private_match_guard(code + 128 + i * 40, 35,
            (const void *)fm08_uefa_runtime_single_table_match,
            (const void *)single_table[i], (const void *)(sites[4+i] + 5))) return installed = -5;
    memcpy(code+256,original[7],7);jump(code+263,(const byte *)sites[7]+7);
    if(!fm08_uefa_private_stage_guard(code+288,35,(const void *)stage_allowed,code+256))return installed=-5;
    memcpy(code+336,original[8],7);jump(code+343,(const byte *)sites[8]+7);
#ifdef FM08_PRIVATE_RANKINFO
    if(fm08_reputation_rankinfo_native_prepare((fm08_rep_call_year)(code+336),rankinfo_native_hold)!=1)return installed=-72;
    if(!fm08_uefa_private_annual_guard(code+352,46,(const void *)fm08_uefa_private_annual_entry,
        (const void *)fm08_reputation_rankinfo_year))return installed=-5;
#else
    if(!fm08_uefa_private_annual_guard(code+352,46,(const void *)fm08_uefa_private_annual_entry,code+336))return installed=-5;
#endif
    if(!fm08_uefa_coefficient_roll_build_trampoline(code+416,12,(unsigned int)(code+416),original[9],sites[9])
        ||!fm08_uefa_coefficient_roll_build_entry(code+448,35,(unsigned int)(code+448),coefficient_roll_entry,code+416))return installed=-5;
    native_coefficient_roll=(fm08_uefa_coefficient_roll_original)(code+416);
    memcpy(code+512,original[10],7);jump(code+519,(const byte *)sites[10]+7);
    native_seed_initialize=(void (__fastcall *)(void *,void *))(code+512);
    memcpy(code+544,original[11],6);jump(code+550,(const byte *)sites[11]+6);
    native_seed_access_update=(void (__fastcall *)(void *,void *,unsigned int))(code+544);
    memcpy(code+640,original[13],7);jump(code+647,(const byte *)sites[13]+7);
    native_seed_unloaded=(void (__fastcall *)(void *,void *))(code+640);
    if(!fm08_uefa_private_stage_fallback_guard(code+576,30,(const void *)qualifier_stage_fallback,(const void *)(sites[12]+6)))return installed=-5;
    memcpy(code+672,original[26],7);jump(code+679,(const byte *)sites[26]+7);
    native_xml_league_award=(fm08_uefa_xml_award_original)(code+672);
    memcpy(code+704,original[27],7);jump(code+711,(const byte *)sites[27]+7);
    native_xml_cup_award=(fm08_uefa_xml_award_original)(code+704);
    if(!fm08_uefa_preloaded_date_tail(code+768,26,(unsigned int)(code+768),
        private_preloaded_date_ready,original[55],(const void *)(sites[55]+7)))return installed=-5;
    if (!VirtualProtect(code, 4096, PAGE_EXECUTE_READ, &ignored)
        || !FlushInstructionCache(GetCurrentProcess(), code, 794)) return installed = -5;
    if (!fm08_uefa_runtime_configure(&config)) return installed = -6;
    if (!fm08_uefa_picker_native_configure()) return installed = -10;
    if (!fm08_uefa_allocation_native_configure()) return installed = -11;
    if (!fm08_uefa_phase_display_native_configure()) return installed = -12;
    if (!fm08_uefa_summary_native_configure()) return installed = -13;
    if (!fm08_uefa_domestic_rules_native_configure()) return installed = -14;
    if (!fm08_uefa_menu_native_configure()) return installed = -15;
    if (!fm08_uefa_history_native_configure()) return installed = -16;
    if (!fm08_uefa_supercup_native_configure()) return installed = -17;
    if (!fm08_uefa_club_info_native_configure()) return installed = -18;
    targets[0] = (void *)fm08_uefa_private_collect; targets[1] = (void *)stage_completed;
    targets[2] = (void *)fm08_uefa_private_result; targets[3] = code + 96;
    for (i = 0; i < 3; ++i) targets[4+i] = code + 128 + i * 40;
    targets[7]=code+288;
    targets[8]=code+352;
    targets[9]=code+448;
    targets[10]=(void *)private_seed_initialize;
    targets[11]=(void *)private_seed_access_update;
    targets[12]=code+576;
    targets[13]=(void *)private_seed_unloaded;
    targets[14]=(void *)fm08_uefa_picker_transport_info;
    targets[15]=(void *)fm08_uefa_picker_transport_stream;
    targets[16]=(void *)fm08_uefa_picker_transport_one;
    targets[17]=(void *)fm08_uefa_picker_transport_stage;
    targets[18]=(void *)fm08_uefa_picker_transport_label;
    targets[19]=(void *)fm08_uefa_picker_transport_name;
    targets[20]=(void *)fm08_uefa_picker_transport_echo;
    targets[21]=(void *)fm08_uefa_picker_transport_rules;
    targets[22]=(void *)private_seed_fairplay_notice;
    targets[23]=(void *)private_seed_fairplay_draw;
    targets[24]=(void *)private_retention_files;
    targets[25]=(void *)private_keep_empty_marked;
    targets[26]=(void *)private_xml_league_award;
    targets[27]=(void *)private_xml_cup_award;
    targets[28]=(void *)fm08_uefa_allocation_stream;
    targets[29]=(void *)fm08_uefa_allocation_cl;
    targets[30]=(void *)fm08_uefa_allocation_el;
    targets[31]=(void *)fm08_uefa_allocation_cf;
    targets[32]=(void *)fm08_uefa_allocation_header;
    targets[33]=(void *)fm08_uefa_allocation_header;
    targets[34]=(void *)fm08_uefa_allocation_header;
    targets[35]=(void *)fm08_uefa_allocation_hint_comp;
    targets[36]=(void *)fm08_uefa_phase_display_table;
    targets[37]=(void *)fm08_uefa_phase_display_rules;
    targets[38]=(void *)fm08_uefa_phase_display_settings;
    targets[39]=(void *)fm08_uefa_phase_display_zone;
    targets[40]=(void *)fm08_uefa_phase_display_flags;
    targets[41]=(void *)fm08_uefa_phase_display_style;
    targets[42]=(void *)fm08_uefa_phase_display_style;
    targets[43]=(void *)fm08_uefa_summary_transport_render;
    targets[44]=(void *)fm08_uefa_summary_transport_text;
    targets[45]=(void *)fm08_uefa_domestic_seed_rules;
    targets[46]=(void *)fm08_uefa_domestic_rule_text;
    targets[47]=(void *)fm08_uefa_menu_single;
    targets[48]=(void *)fm08_uefa_menu_grouped;
    targets[49]=(void *)fm08_uefa_history_winners;
    targets[50]=(void *)fm08_uefa_supercup_build;
    targets[51]=(void *)fm08_uefa_supercup_add_europe;
    targets[52]=(void *)fm08_uefa_supercup_add_champions;
    targets[53]=(void *)fm08_uefa_club_info_current;
    targets[54]=(void *)fm08_uefa_club_info_current;
    targets[55]=code+768;
    // Acquire all write permissions before changing the first instruction.
    for (i = 0; i < 56; ++i) if (!VirtualProtect((void *)sites[i], (SIZE_T)sizes[i], PAGE_EXECUTE_READWRITE, &protections[i])) {
        int j;
        for (j = 0; j < i; ++j) VirtualProtect((void *)sites[j], (SIZE_T)sizes[j], protections[j], &ignored);
        return installed = -7;
    }
    for (i = 0; i < 56; ++i) {
        memset(patch, 0x90, sizeof patch); patch[0] = (i<14||(i>=26&&i<28)||i==55)?0xE9:0xE8;
        delta = (int)((const byte *)targets[i] - ((const byte *)sites[i] + 5)); memcpy(patch + 1, &delta, 4);
        /* Two data-vtable cells preserve original thiscall methods for stock;
         * the remaining three additions replace exact serializer CALLs. */
        if(i==36||i==37||i==45)memcpy((void *)sites[i],&targets[i],4);
        else memcpy((void *)sites[i], patch, (size_t)sizes[i]);
        if (!FlushInstructionCache(GetCurrentProcess(), (void *)sites[i], (SIZE_T)sizes[i])) return installed = -8;
    }
    for (i = 0; i < 56; ++i)
        if (!VirtualProtect((void *)sites[i], (SIZE_T)sizes[i], protections[i], &ignored)) return installed = -9;
#ifdef FM08_PRIVATE_NEWGEN_OBSERVATION
    /* Private diagnostic only; no attributes are changed. Failure keeps the
     * existing owner at its startup barrier, before FM entry is released. */
    if(fm08_newgen_factory_observer_install_before_entry()!=1)return installed=-19;
#endif
#if defined(FM08_PRIVATE_AI_OBSERVATION) && !defined(FM08_PRIVATE_DOMESTIC_PERMIT_ONLY)
    /* Diagnostic failure withdraws only AI observation. Original native
     * decisions are still forwarded; no verdict or gameplay wait is added. */
    {
        int observed=fm08_ai_diagnostic_install_before_entry(1,1);
        if(observed!=1){
            fm08_ai_diagnostic_disable();
            InterlockedExchange(&fm08_ai_control.installed,observed);
        }
    }
#endif
#ifdef FM08_PRIVATE_DOMESTIC_PERMIT
    /* The private actual-decision experiment shares only the loader's
     * readiness/lease primitive. No public UEFA dependency is proposed for
     * the eventual independent feature. All unresolved deals stay native. */
    fm08_private_domestic_permit_install_result=fm08_domestic_permit_install_before_entry(1,1,
        (const unsigned int *)&fm08_ai_control.generation,(const unsigned char *)&fm08_ai_control.gate,
        permit_trial_acquire,fm08_ai_observation_release);
#endif
#ifdef FM08_PRIVATE_RANKINFO
    if(fm08_reputation_rankinfo_install_commit()!=1)return installed=-73;
#endif
    return installed = 1;
}
