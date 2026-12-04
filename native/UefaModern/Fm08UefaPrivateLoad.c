#include "Fm08UefaPrivateLoad.h"
#include "Fm08UefaSuperCupBinding.h"
#include "Fm08UefaPrivateTransport.h"
#include "Fm08UefaPrivateModernOwner.h"
#include <windows.h>
#include <limits.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

fm08_uefa_private_load_state fm08_uefa_private_load_control={3,sizeof(fm08_uefa_private_load_state),0};
__declspec(thread) static unsigned char modes[64];
__declspec(thread) static int depth;

static int failure(int reason)
{
    fm08_uefa_private_load_control.result=reason;
    InterlockedExchange(&fm08_uefa_private_load_control.phase,reason);
    return reason;
}
static int decision(volatile long *value,const fm08_uefa_private_load_api *api)
{
    unsigned int polls=0;
    while(!*value && polls++<3000)api->yield();
    return (int)*value;
}
int fm08_uefa_load_begin_with_api(unsigned int mode,const fm08_uefa_private_load_api *api)
{
    fm08_uefa_private_load_state *s=&fm08_uefa_private_load_control;
    fm08_uefa_runtime_status runtime;
    if(mode>1 || depth==64)return failure(-1);
    modes[depth++]=(unsigned char)mode;
    if(mode==1)return 1; // header preview, including one nested in a full load
    if(!api||!api->database||!api->yield||!api->token||!api->date)return failure(-2);
    if(InterlockedCompareExchange(&s->active,1,0))return failure(-3);
    fm08_uefa_runtime_read_status(&runtime);
    if(!runtime.configured||runtime.world_epoch==UINT_MAX||s->generation==UINT_MAX)return failure(-4);
    InterlockedExchange(&s->phase,0); // stage fields before publishing new phase1
    ++s->generation;s->thread=GetCurrentThreadId();s->epoch=runtime.world_epoch+1;
    s->token=s->date=s->path_chars=0;s->result=0;s->expected_events=s->has_companion=0;
    s->begin_decision=s->prestate_decision=s->finish_decision=0;s->path[0]=0;
    memset(&s->restore,0,sizeof s->restore);
    memset(&s->qualifying_metadata,0,sizeof s->qualifying_metadata);
    InterlockedExchange(&s->phase,1); // owner drains/commits old close receipts
    if(decision(&s->begin_decision,api)!=1)return failure(-5);
    if(!fm08_uefa_runtime_begin_world(api->database,s->epoch))return failure(-6);
    InterlockedExchange(&s->phase,2);return 1;
}
int fm08_uefa_load_open_with_api(const wchar_t *path,const wchar_t *mode,void *file,const fm08_uefa_private_load_api *api)
{
    fm08_uefa_private_load_state *s=&fm08_uefa_private_load_control;
    size_t n=0;
    int answer;
    if(!s->active||s->thread!=GetCurrentThreadId()||!depth||modes[depth-1]!=0)return 1;
    if(!path||!mode||(mode[0]!=L'r'&&mode[0]!=L'R'))return 1;
    while(n<1024&&path[n])++n;
    if(n==1024)return failure(-10);
    if(n<3||_wcsicmp(path+n-3,L".fm"))return 1;
    if(!file)return 1; // let the native loader retry/fall back before binding a source
    if(s->phase==4)return !_wcsicmp(path,s->path)?1:failure(-12);
    if(s->phase!=2||!api||!api->yield)return failure(-13);
    memcpy(s->path,path,(n+1)*sizeof(wchar_t));s->path_chars=(unsigned int)n;
    InterlockedExchange(&s->phase,3); // wfopen returned; archive read has not begun
    answer=decision(&s->prestate_decision,api);
    if(answer==1){
        int prepared=api->qualifying_draw?fm08_uefa_runtime_prepare_restore_full(&s->restore,sizeof s->restore,s->epoch,
            api->qualifying_draw,api->qualifying_context):fm08_uefa_runtime_prepare_restore_seeded(&s->restore,
            sizeof s->restore,s->epoch,&s->qualifying_metadata,api->random,api->random_context,api->log);
        if(!prepared)return failure(-14);
        s->expected_events=s->restore.event_sequence;s->has_companion=1;
    }else if(answer!=2)return failure(-15); // absent state is classified at end
    InterlockedExchange(&s->phase,4);return 1;
}
int fm08_uefa_load_end_with_api(const fm08_uefa_private_load_api *api)
{
    fm08_uefa_private_load_state *s=&fm08_uefa_private_load_control;
    fm08_uefa_runtime_status runtime;
    unsigned int mode;
    if(!depth)return failure(-20);
    mode=modes[--depth];if(mode==1)return 1;
    if(!s->active||s->thread!=GetCurrentThreadId()||s->phase!=4||!api||!api->yield)return failure(-21);
    fm08_uefa_runtime_read_status(&runtime);
    if(runtime.world_epoch!=s->epoch||(runtime.world_mode!=1&&runtime.world_mode!=2))return failure(-22);
    if(runtime.world_mode==1){
        if(s->has_companion||!fm08_uefa_runtime_finish_load(s->epoch,0))return failure(-23);
        s->result=1;InterlockedExchange(&s->phase,6);
        if(decision(&s->finish_decision,api)!=2)return failure(-27);
        InterlockedExchange(&s->active,0);return 1;
    }
    if(!s->has_companion)return failure(-24);
    s->token=api->token();s->date=api->date();
    InterlockedExchange(&s->phase,5); // verify actual native token/date, not AL
    if(decision(&s->finish_decision,api)!=1)return failure(-25);
    if(!fm08_uefa_runtime_finish_load(s->epoch,s->expected_events))return failure(-26);
    s->result=1;s->finish_decision=0;InterlockedExchange(&s->phase,7);
    if(decision(&s->finish_decision,api)!=2)return failure(-27);
    InterlockedExchange(&s->active,0);return 1;
}

static unsigned int __cdecl native_token(void){return *(const unsigned int *)0x01911160;}
static unsigned int __cdecl native_date(void){return *(const unsigned int *)0x01B1EE14;}
static void __cdecl native_yield(void){Sleep(10);}
void __cdecl fm08_uefa_private_log(const char *format,...)
{
    fm08_uefa_private_load_state *s=&fm08_uefa_private_load_control;va_list args;
    char *message;
    if(fm08_uefa_private_world_mode()==2){
        char modern_message[256];va_start(args,format);vsnprintf(modern_message,256,format,args);va_end(args);
        modern_message[255]=0;fm08_uefa_private_modern_log_message(modern_message);return;
    }
    if(fm08_uefa_private_world_mode()==1){
        fm08_uefa_private_world_load_state *w=&fm08_uefa_private_world_load_control;
        message=w->log_messages[w->log_serial%64];InterlockedExchange(&w->log_writing,1);va_start(args,format);
        vsnprintf(message,256,format,args);va_end(args);++w->log_serial;InterlockedExchange(&w->log_writing,0);OutputDebugStringA(message);return;
    }
    message=s->log_messages[s->log_serial%64];
    InterlockedExchange(&s->log_writing,1);va_start(args,format);
    vsnprintf(message,256,format,args);va_end(args);
    ++s->log_serial;InterlockedExchange(&s->log_writing,0);
    OutputDebugStringA(message);
}
// Fresh source candidate only: annual restore now binds the frozen metadata
// adapter and the pinned FM08 RNG. No RNG is consumed during archive restore.
int __cdecl fm08_uefa_private_coefficient_load_service(unsigned int action);
static const fm08_uefa_private_load_api native_api={(void *)0x01B1ECD0,native_token,native_date,native_yield,
    NULL,NULL,fm08_uefa_game_rng,(void *)0x01B212B8,fm08_uefa_private_log,fm08_uefa_private_coefficient_load_service};
static void hold_failure(int result)
{
    // There is no verified early-return failure ABI for GAME::load. Do not
    // invent one, resume a partial archive, or terminate the game automatically.
    if(result<0)for(;;)Sleep(100);
}
void __cdecl fm08_uefa_private_load_begin(unsigned int mode)
{int selected=fm08_uefa_private_world_mode();hold_failure(selected<0?-100:selected==2?
    fm08_uefa_modern_load_begin_with_api(mode,&native_api,fm08_uefa_private_modern_load_bind()):selected?
    fm08_uefa_world_load_begin_with_api(mode,&native_api):fm08_uefa_load_begin_with_api(mode,&native_api));}
void __cdecl fm08_uefa_private_load_open(const wchar_t *path,const wchar_t *mode,void *file)
{int selected=fm08_uefa_private_world_mode();hold_failure(selected<0?-100:selected==2?
    fm08_uefa_modern_load_open_with_api(path,mode,file,&native_api):selected?
    fm08_uefa_world_load_open_with_api(path,mode,file,&native_api):fm08_uefa_load_open_with_api(path,mode,file,&native_api));}
void __cdecl fm08_uefa_private_load_end(void)
{int selected=fm08_uefa_private_world_mode();hold_failure(selected<0?-100:selected==2?
    fm08_uefa_modern_load_end_with_api(&native_api):selected?fm08_uefa_world_load_end_with_api(&native_api):fm08_uefa_load_end_with_api(&native_api));
 if(selected==2)hold_failure(fm08_uefa_supercup_native_sync());}
#include "Fm08UefaPrivateTransport.h"
#include <stddef.h>
typedef char world_load_bytes1099848[sizeof(fm08_uefa_private_world_load_state)==1099848?1:-1];
typedef char world_load_restore2112[offsetof(fm08_uefa_private_world_load_state,restore)==2112?1:-1];
typedef char world_load_metadata1067056[offsetof(fm08_uefa_private_world_load_state,qualifying_metadata)==1067056?1:-1];
typedef char world_load_log1083456[offsetof(fm08_uefa_private_world_load_state,log_writing)==1083456?1:-1];
fm08_uefa_private_world_load_state fm08_uefa_private_world_load_control={4,1099848,0};
__declspec(thread) static unsigned char world_modes[64];
__declspec(thread) static int world_depth;
static fm08_uefa_private_load_api world_active_api;
static int world_prepared,world_finish_deferred;
static int world_failure(int reason)
{fm08_uefa_private_world_load_control.result=reason;InterlockedExchange(&fm08_uefa_private_world_load_control.phase,reason);return reason;}
int __cdecl fm08_uefa_private_world_load_ready(unsigned int epoch)
{
    fm08_uefa_private_world_load_state *s=&fm08_uefa_private_world_load_control;
    return s->active==1&&s->thread==GetCurrentThreadId()&&s->epoch==epoch
        &&(s->phase==3||s->phase==4||s->phase==5||s->phase==7);
}
int __cdecl fm08_uefa_private_world_prepare_raw(const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch,int initial)
{
    fm08_uefa_private_world_load_state *s=&fm08_uefa_private_world_load_control;int ok;
    if(!fm08_uefa_private_world_load_ready(epoch)||s->phase!=3||s->prestate_decision!=1)return 0;
    if(initial)ok=fm08_uefa_runtime_prepare_restore_initial(p,bytes,epoch,&s->qualifying_metadata,
        world_active_api.random,world_active_api.random_context,world_active_api.log);
    else ok=world_active_api.qualifying_draw?fm08_uefa_runtime_prepare_restore_full(p,bytes,epoch,
        world_active_api.qualifying_draw,world_active_api.qualifying_context):
        fm08_uefa_runtime_prepare_restore_seeded(p,bytes,epoch,&s->qualifying_metadata,
            world_active_api.random,world_active_api.random_context,world_active_api.log);
    if(ok)world_prepared=1;return ok;
}
int __cdecl fm08_uefa_private_world_finish_raw(unsigned int epoch,unsigned int watermark)
{
    fm08_uefa_private_world_load_state *s=&fm08_uefa_private_world_load_control;
    if(!fm08_uefa_private_world_load_ready(epoch))return 0;
    if(s->phase==3&&world_prepared){world_finish_deferred=1;return 0;}
    if(s->phase!=5||s->finish_decision!=1)return 0;
    return fm08_uefa_runtime_finish_load(epoch,watermark);
}
int fm08_uefa_world_load_begin_with_api(unsigned int mode,const fm08_uefa_private_load_api *api)
{
    fm08_uefa_private_world_load_state *s=&fm08_uefa_private_world_load_control;fm08_uefa_runtime_status runtime;
    if(mode>1||world_depth==64)return world_failure(-101);
    world_modes[world_depth++]=(unsigned char)mode;if(mode==1)return 1;
    if(!api||!api->database||!api->yield||!api->token||!api->date)return world_failure(-102);
    if(InterlockedCompareExchange(&s->active,1,0))return world_failure(-103);
    fm08_uefa_runtime_read_status(&runtime);
    if(!runtime.configured||runtime.world_epoch==UINT_MAX||s->generation==UINT_MAX)return world_failure(-104);
    InterlockedExchange(&s->phase,0); // do not expose new generation as old phase7
    ++s->generation;s->thread=GetCurrentThreadId();s->epoch=runtime.world_epoch+1;
    s->token=s->date=s->path_chars=0;s->result=0;s->expected_events=s->has_companion=0;
    s->begin_decision=s->prestate_decision=s->finish_decision=0;s->path[0]=0;
    memset(&s->restore,0,sizeof s->restore);memset(&s->qualifying_metadata,0,sizeof s->qualifying_metadata);
    world_active_api=*api;world_prepared=world_finish_deferred=0;
    InterlockedExchange(&s->phase,1);
    if(decision(&s->begin_decision,api)!=1)return world_failure(-105);
    if(!fm08_uefa_private_world_begin_load(s->epoch)||!fm08_uefa_runtime_begin_world(api->database,s->epoch))return world_failure(-106);
    InterlockedExchange(&s->phase,2);return 1;
}
int fm08_uefa_world_load_open_with_api(const wchar_t *path,const wchar_t *mode,void *file,const fm08_uefa_private_load_api *api)
{
    fm08_uefa_private_world_load_state *s=&fm08_uefa_private_world_load_control;size_t n=0;int answer,result;
    if(!s->active||s->thread!=GetCurrentThreadId()||!world_depth||world_modes[world_depth-1]!=0)return 1;
    if(!path||!mode||(mode[0]!=L'r'&&mode[0]!=L'R'))return 1;
    while(n<1024&&path[n])++n;if(n==1024)return world_failure(-110);
    if(n<3||_wcsicmp(path+n-3,L".fm")||!file)return 1;
    if(s->phase==4)return !_wcsicmp(path,s->path)?1:world_failure(-112);
    if(s->phase!=2||!api||!api->yield)return world_failure(-113);
    memcpy(s->path,path,(n+1)*sizeof(wchar_t));s->path_chars=(unsigned int)n;
    InterlockedExchange(&s->phase,3);answer=decision(&s->prestate_decision,api);
    if(answer==1){
        fm08_uefa_financial_world *owner=fm08_uefa_private_financial_world_owner();
        world_prepared=world_finish_deferred=0;
        result=owner?fm08_uefa_financial_world_restore(owner,&s->restore,sizeof s->restore,s->epoch):0;
        // Expected phase3 result is pending, AFTER complete archive commit.
        // Finish is deliberately deferred until actual native archive/date ACK.
        if(result||!world_prepared||!world_finish_deferred)return world_failure(-114);
        s->expected_events=s->restore.whole_event_sequence;s->has_companion=1;
    }else if(answer!=2)return world_failure(-115);
    InterlockedExchange(&s->phase,4);return 1;
}
int fm08_uefa_world_load_end_with_api(const fm08_uefa_private_load_api *api)
{
    fm08_uefa_private_world_load_state *s=&fm08_uefa_private_world_load_control;fm08_uefa_runtime_status runtime;
    unsigned int mode;
    if(!world_depth)return world_failure(-120);mode=world_modes[--world_depth];if(mode==1)return 1;
    if(!s->active||s->thread!=GetCurrentThreadId()||s->phase!=4||!api||!api->yield)return world_failure(-121);
    fm08_uefa_runtime_read_status(&runtime);
    if(runtime.world_epoch!=s->epoch||(runtime.world_mode!=1&&runtime.world_mode!=2))return world_failure(-122);
    if(runtime.world_mode==1){
        if(s->has_companion||!fm08_uefa_runtime_finish_load(s->epoch,0))return world_failure(-123);
        s->result=1;InterlockedExchange(&s->phase,6);
        if(decision(&s->finish_decision,api)!=2)return world_failure(-127);
        InterlockedExchange(&s->active,0);return 1;
    }
    if(!s->has_companion)return world_failure(-124);
    s->token=api->token();s->date=api->date();InterlockedExchange(&s->phase,5);
    if(decision(&s->finish_decision,api)!=1)return world_failure(-125);
    if(!fm08_uefa_financial_world_retry_finish_load(fm08_uefa_private_financial_world_owner(),s->epoch))return world_failure(-126);
    s->result=1;s->finish_decision=0;InterlockedExchange(&s->phase,7);
    {
        unsigned int polls=0;
        while(!s->finish_decision&&polls++<3000){
            if(api->coefficient_load&&api->coefficient_load(0)<0)return world_failure(-129);
            api->yield();
        }
        if(s->finish_decision!=2)return world_failure(-127);
        if(api->coefficient_load&&api->coefficient_load(1)!=1)return world_failure(-129);
    }
    // Managed verified pair + adopted publisher receipt now retains this exact
    // rebased World. No unpaired sidecar is written merely for annual progress.
    if(!fm08_uefa_private_world_retain_full(&s->restore.full,sizeof s->restore.full,s->epoch,s->expected_events))return world_failure(-128);
    InterlockedExchange(&s->active,0);return 1;
}
