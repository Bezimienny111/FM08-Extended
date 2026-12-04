#include "Fm08UefaPrivateLoad.h"
#include <windows.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#ifdef FM08_PRIVATE_RANKINFO
#include "../ClubReputationObserver/AnnualRankInfo/ReputationRankInfoRuntime.h"
#endif
#ifdef FM08_PRIVATE_AI_OBSERVATION
#include "../AiDecisionDiagnostics/DecisionInstall.h"
#endif

typedef char modern_load_size[sizeof(fm08_uefa_private_modern_load_state)==FM08_UEFA_MODERN_LOAD_BYTES?1:-1];
typedef char modern_load_restore[offsetof(fm08_uefa_private_modern_load_state,restore)==2112?1:-1];
typedef char modern_load_metadata[offsetof(fm08_uefa_private_modern_load_state,qualifying_metadata)==8229652?1:-1];
typedef char modern_load_log[offsetof(fm08_uefa_private_modern_load_state,log_writing)==8246052?1:-1];
fm08_uefa_private_modern_load_state fm08_uefa_private_modern_load_control={FM08_UEFA_MODERN_LOAD_ABI,FM08_UEFA_MODERN_LOAD_BYTES,0};
void __cdecl fm08_uefa_private_modern_log_message(const char *message)
{
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;
    if(!message)return;InterlockedExchange(&s->log_writing,1);
    strncpy(s->log_messages[s->log_serial%64],message,255);s->log_messages[s->log_serial%64][255]=0;
    ++s->log_serial;InterlockedExchange(&s->log_writing,0);OutputDebugStringA(message);
}
__declspec(thread) static unsigned char modes[64];
__declspec(thread) static unsigned int depth;
static fm08_uefa_private_load_api active_api;
static fm08_uefa_private_modern_load_owner active_owner;
static int prepared,finish_deferred;

#ifdef FM08_PRIVATE_AI_OBSERVATION
static int fail(int reason)
{
    fm08_ai_diagnostic_disable();
    fm08_uefa_private_modern_load_control.result=reason;InterlockedExchange(&fm08_uefa_private_modern_load_control.phase,reason);return reason;
}
#else
static int fail(int reason)
{fm08_uefa_private_modern_load_control.result=reason;InterlockedExchange(&fm08_uefa_private_modern_load_control.phase,reason);return reason;}
#endif
static int answer(volatile long *value,const fm08_uefa_private_load_api *api)
{unsigned int polls=0;while(!*value&&polls++<3000)api->yield();return (int)*value;}
static int header_valid(void)
{return fm08_uefa_private_modern_load_control.abi==5&&fm08_uefa_private_modern_load_control.bytes==FM08_UEFA_MODERN_LOAD_BYTES;}
int __cdecl fm08_uefa_private_modern_load_ready(unsigned int epoch)
{
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;
    return header_valid()&&s->active==1&&s->thread==GetCurrentThreadId()&&s->epoch==epoch
        &&(s->phase==3||s->phase==4||s->phase==5||s->phase==7);
}
int __cdecl fm08_uefa_private_modern_prepare_raw(const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch,int initial)
{
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;int ok;
    if(!fm08_uefa_private_modern_load_ready(epoch)||s->phase!=3||s->prestate_decision!=1)return 0;
    if(initial)ok=fm08_uefa_runtime_prepare_restore_initial(p,bytes,epoch,&s->qualifying_metadata,
        active_api.random,active_api.random_context,active_api.log);
    else ok=active_api.qualifying_draw?fm08_uefa_runtime_prepare_restore_full(p,bytes,epoch,
        active_api.qualifying_draw,active_api.qualifying_context):
        fm08_uefa_runtime_prepare_restore_seeded(p,bytes,epoch,&s->qualifying_metadata,
            active_api.random,active_api.random_context,active_api.log);
    if(ok)prepared=1;return ok;
}
int __cdecl fm08_uefa_private_modern_finish_raw(unsigned int epoch,unsigned int events)
{
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;
    if(!fm08_uefa_private_modern_load_ready(epoch))return 0;
    if(s->phase==3&&prepared){finish_deferred=1;return 0;}
    if(s->phase!=5||s->finish_decision!=1)return 0;
    return fm08_uefa_runtime_finish_load(epoch,events);
}
int fm08_uefa_modern_load_begin_with_api(unsigned int mode,const fm08_uefa_private_load_api *api,
    const fm08_uefa_private_modern_load_owner *owner)
{
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;fm08_uefa_runtime_status runtime;
    if(!header_valid()||mode>1||depth==64)return fail(-201);
    modes[depth++]=(unsigned char)mode;if(mode==1)return 1;
    if(!api||!api->database||!api->yield||!api->token||!api->date||!api->coefficient_load
       ||!owner||!owner->begin||!owner->restore||!owner->retry_finish||!owner->retain)return fail(-202);
    if(InterlockedCompareExchange(&s->active,1,0))return fail(-203);
    fm08_uefa_runtime_read_status(&runtime);
    if(!runtime.configured||runtime.world_epoch==UINT_MAX||s->generation==UINT_MAX)return fail(-204);
    // Withdraw the previous terminal phase before exposing a new generation.
    // The large restore memset below must never look like a pending old phase7.
    InterlockedExchange(&s->phase,0);
    ++s->generation;s->thread=GetCurrentThreadId();s->epoch=runtime.world_epoch+1;
#ifdef FM08_PRIVATE_AI_OBSERVATION
    /* Close admission before any native archive/deserialization. A late AI
     * diagnostic result is discarded; the game is never made to wait for it. */
    if(FM08_PRIVATE_LEASE_ENABLED())(void)fm08_ai_generation_begin(s->generation);
#endif
    s->token=s->date=s->path_chars=0;s->result=0;s->expected_events=s->has_companion=0;
    s->begin_decision=s->prestate_decision=s->finish_decision=0;s->path[0]=0;
    memset(&s->restore,0,sizeof s->restore);memset(&s->qualifying_metadata,0,sizeof s->qualifying_metadata);
    active_api=*api;active_owner=*owner;prepared=finish_deferred=0;
    InterlockedExchange(&s->phase,1);
    if(answer(&s->begin_decision,api)!=1)return fail(-205);
#ifdef FM08_PRIVATE_DOMESTIC_PERMIT
    /* The game has acknowledged the load and the old gate is closed. Do not
     * deserialize while an already-admitted permit decision reads old pointers. */
    if(fm08_private_domestic_permit_install_result==1){
        unsigned int polls=0;
        while(fm08_ai_control.in_flight && polls++<3000)api->yield();
        if(fm08_ai_control.in_flight)return fail(-206);
    }
#endif
#ifdef FM08_PRIVATE_RANKINFO
    if(!fm08_reputation_rankinfo_load_begin(s->epoch,s->generation,api->yield))return fail(-230);
#endif
    if(!active_owner.begin(active_owner.context,s->epoch)||!fm08_uefa_runtime_begin_world(api->database,s->epoch))return fail(-206);
    InterlockedExchange(&s->phase,2);return 1;
}
int fm08_uefa_modern_load_open_with_api(const wchar_t *path,const wchar_t *mode,void *file,const fm08_uefa_private_load_api *api)
{
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;size_t n=0;int response,result;
    if(!s->active||s->thread!=GetCurrentThreadId()||!depth||modes[depth-1]!=0)return 1;
    if(!header_valid())return fail(-209);
    if(!path||!mode||(mode[0]!=L'r'&&mode[0]!=L'R'))return 1;
    while(n<1024&&path[n])++n;if(n==1024)return fail(-210);
    if(n<3||_wcsicmp(path+n-3,L".fm")||!file)return 1;
    if(s->phase==4)return !_wcsicmp(path,s->path)?1:fail(-212);
    if(s->phase!=2||!api||!api->yield)return fail(-213);
    memcpy(s->path,path,(n+1)*sizeof(wchar_t));s->path_chars=(unsigned int)n;
    InterlockedExchange(&s->phase,3);response=answer(&s->prestate_decision,api);
    if(response==1){
        if(!fm08_uefa_world4_validate(&s->restore,s->epoch))return fail(-214);
        prepared=finish_deferred=0;
        result=active_owner.restore(active_owner.context,&s->restore,sizeof s->restore,s->epoch);
        // Complete Finance2 archive committed, but Runtime finish MUST remain
        // deferred until actual native archive token/date + managed ACK.
        if(result||!prepared||!finish_deferred)return fail(-214);
        s->expected_events=s->restore.whole_event_sequence;s->has_companion=1;
    }else if(response!=2)return fail(-215);
    InterlockedExchange(&s->phase,4);return 1;
}
int fm08_uefa_modern_load_end_with_api(const fm08_uefa_private_load_api *api)
{
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;
    fm08_uefa_runtime_status runtime;unsigned int mode,polls=0;
    if(!depth)return fail(-220);mode=modes[--depth];if(mode==1)return 1;
    if(!header_valid()||!s->active||s->thread!=GetCurrentThreadId()||s->phase!=4||!api||!api->yield||!api->coefficient_load)return fail(-221);
    fm08_uefa_runtime_read_status(&runtime);
    if(runtime.world_epoch!=s->epoch||(runtime.world_mode!=1&&runtime.world_mode!=2))return fail(-222);
    if(runtime.world_mode==1){
        if(s->has_companion||!fm08_uefa_runtime_finish_load(s->epoch,0))return fail(-223);
#ifdef FM08_PRIVATE_RANKINFO
        if(!fm08_reputation_rankinfo_load_classic(s->epoch,s->generation))return fail(-233);
#endif
        s->result=1;InterlockedExchange(&s->phase,6);
        if(answer(&s->finish_decision,api)!=2)return fail(-227);
        InterlockedExchange(&s->active,0);return 1;
    }
    if(!s->has_companion)return fail(-224);
    s->token=api->token();s->date=api->date();
#ifdef FM08_PRIVATE_RANKINFO
    if(!fm08_reputation_rankinfo_load_prepare(s->epoch,s->token,s->generation))return fail(-231);
#endif
    InterlockedExchange(&s->phase,5);
    if(answer(&s->finish_decision,api)!=1)return fail(-225);
#ifdef FM08_PRIVATE_RANKINFO
    if(!fm08_reputation_rankinfo_load_complete(s->epoch,s->token,s->generation))return fail(-232);
#endif
    if(!active_owner.retry_finish(active_owner.context,s->epoch))return fail(-226);
    s->result=1;s->finish_decision=0;InterlockedExchange(&s->phase,7);
    while(!s->finish_decision&&polls++<3000){
        // The managed ACK may arrive after the loop condition but before the
        // ordinary service attests finish_decision==0. In that interleaving
        // service(0) correctly refuses its obsolete frame. Only ACK2 may move
        // on to the mandatory FINAL service(1) proof below; it does not itself
        // approve the cache, bypass a failure, or retain/release the load.
        if(api->coefficient_load(0)<0&&s->finish_decision!=2)return fail(-229);
        api->yield();
    }
    if(s->finish_decision!=2)return fail(-227);
    if(api->coefficient_load(1)!=1)return fail(-229);
    if(!active_owner.retain(active_owner.context,&s->restore,sizeof s->restore,s->epoch,s->expected_events))return fail(-228);
#ifdef FM08_PRIVATE_AI_OBSERVATION
    InterlockedExchange(&s->active,0);
    /* Diagnostic admission is allowed only after the authenticated native and
     * managed restore, coefficient cache and retained archive are complete.
     * If a prior observer lease is still in flight, remain disabled; no loop. */
    if(FM08_PRIVATE_LEASE_ENABLED())(void)fm08_ai_generation_ready(s->generation,s->token,1);
    return 1;
#else
    InterlockedExchange(&s->active,0);return 1;
#endif
}
