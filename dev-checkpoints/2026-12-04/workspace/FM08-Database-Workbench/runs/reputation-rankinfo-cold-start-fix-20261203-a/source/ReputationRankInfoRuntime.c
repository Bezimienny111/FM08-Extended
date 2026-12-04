#include "ReputationRankInfoRuntime.h"
#include <windows.h>
#include <stddef.h>
#include <limits.h>
#include <string.h>

typedef char rank_control_header[offsetof(fm08_reputation_rankinfo_control_state,image)==64?1:-1];
fm08_reputation_rankinfo_control_state fm08_reputation_rankinfo_control={1,sizeof(fm08_reputation_rankinfo_control_state),0};
static fm08_reputation_rankinfo_owner *owner;
static unsigned char plan_before[64];static int plan_active;
int __cdecl fm08_reputation_rankinfo_runtime_configure(void)
{
    /* Called once by the fresh startup installer, before game threads run. */
    if(owner)return 1;owner=fm08_reputation_rankinfo_owner_create();return owner?1:0;
}
fm08_reputation_rankinfo_owner *__cdecl fm08_reputation_rankinfo_runtime_owner(void){return owner;}
static int fail(int reason)
{
    fm08_reputation_rankinfo_control.result=reason;
    InterlockedExchange(&fm08_reputation_rankinfo_control.phase,reason);return 0;
}
int __cdecl fm08_reputation_rankinfo_load_begin(unsigned int epoch,unsigned int generation,void (__cdecl *yield)(void))
{
    fm08_reputation_rankinfo_control_state *s=&fm08_reputation_rankinfo_control;unsigned int polls=0;int result;
    if(!owner||!epoch||!generation||!yield||s->abi!=1||s->bytes!=sizeof *s)return fail(-1);
    do{
        result=fm08_reputation_rankinfo_owner_begin_world(owner,epoch);
        if(result==FM08_REP_RANK_DRAINING&&polls++<3000)yield();else break;
    }while(1);
    if(result!=FM08_REP_RANK_READY)return fail(-2);
    InterlockedExchange(&s->writing,1);InterlockedExchange(&s->phase,0);
    s->result=0;s->decision=0;s->epoch=epoch;s->generation=generation;s->token=s->kind=s->image_bytes=0;
    s->thread=GetCurrentThreadId();s->years=s->first=s->last=0;
    InterlockedExchange(&s->writing,0);return 1;
}
int __cdecl fm08_reputation_rankinfo_load_prepare(unsigned int epoch,unsigned int token,unsigned int generation)
{
    fm08_reputation_rankinfo_control_state *s=&fm08_reputation_rankinfo_control;
    if(!owner||s->writing||s->phase||s->epoch!=epoch||!token||s->generation!=generation
        ||s->thread!=GetCurrentThreadId()||s->serial==UINT_MAX)return fail(-3);
    InterlockedExchange(&s->writing,1);s->token=token;s->kind=1;s->image_bytes=0;s->decision=0;
    ++s->serial;InterlockedExchange(&s->phase,1);InterlockedExchange(&s->writing,0);return 1;
}
int __cdecl fm08_reputation_rankinfo_load_complete(unsigned int epoch,unsigned int token,unsigned int generation)
{
    fm08_reputation_rankinfo_control_state *s=&fm08_reputation_rankinfo_control;
    if(!owner||s->writing||s->phase!=1||s->decision!=1||s->kind!=1||s->epoch!=epoch||s->token!=token
        ||s->generation!=generation||s->thread!=GetCurrentThreadId()||s->image_bytes<32||s->image_bytes>FM08_REP_BOOK_MAX_BYTES)return fail(-4);
    if(fm08_reputation_rankinfo_book_publish(owner,epoch,token,s->image,s->image_bytes)!=1)return fail(-5);
    s->years=((const unsigned int *)s->image)[5];s->first=((const unsigned int *)s->image)[6];s->last=((const unsigned int *)s->image)[7];
    s->result=1;InterlockedExchange(&s->phase,2);return 1;
}
int __cdecl fm08_reputation_rankinfo_load_classic(unsigned int epoch,unsigned int generation)
{
    fm08_reputation_rankinfo_control_state *s=&fm08_reputation_rankinfo_control;
    if(!owner||s->writing||s->phase||s->epoch!=epoch||s->generation!=generation||s->thread!=GetCurrentThreadId()
        ||fm08_reputation_rankinfo_owner_finish_classic(owner,epoch)!=1)return fail(-6);
    s->result=1;InterlockedExchange(&s->phase,3);return 1;
}
int __cdecl fm08_reputation_rankinfo_plan_begin(unsigned int epoch,unsigned int token,unsigned int generation,int initial,void (__cdecl *yield)(void))
{
    fm08_reputation_rankinfo_control_state *s=&fm08_reputation_rankinfo_control;unsigned int polls=0;int result;
    if(!owner||!epoch||!token||!generation||!yield||plan_active||(initial!=0&&initial!=1)
        ||s->abi!=1||s->bytes!=sizeof *s||s->writing||s->phase<0
        ||(!initial&&(s->phase!=2||s->result!=1||s->epoch!=epoch||s->token!=token)))return fail(-7);
    memcpy(plan_before,s,sizeof plan_before);
    do{
        result=initial?fm08_reputation_rankinfo_owner_begin_world(owner,epoch):
            fm08_reputation_rankinfo_owner_begin_annual(owner,epoch,token);
        if(result==FM08_REP_RANK_DRAINING&&polls++<3000)yield();else break;
    }while(1);
    if(result!=FM08_REP_RANK_READY)return fail(-8);
    plan_active=1;InterlockedExchange(&s->writing,1);InterlockedExchange(&s->phase,0);
    s->result=0;s->decision=0;s->epoch=epoch;s->token=token;s->generation=generation;s->kind=initial?2:3;
    s->image_bytes=0;s->thread=GetCurrentThreadId();s->years=s->first=s->last=0;
    InterlockedExchange(&s->writing,0);return 1;
}
int __cdecl fm08_reputation_rankinfo_plan_prepare(unsigned int epoch,unsigned int token,unsigned int generation,int initial)
{
    fm08_reputation_rankinfo_control_state *s=&fm08_reputation_rankinfo_control;
    if(!plan_active||s->writing||s->phase||s->result||s->decision||s->epoch!=epoch||s->token!=token||s->generation!=generation
        ||(initial!=0&&initial!=1)||s->kind!=(unsigned int)(initial?2:3)||s->thread!=GetCurrentThreadId()||s->serial==UINT_MAX
        ||fm08_reputation_rankinfo_owner_mutation_ready(owner,epoch,token,initial?0:1)!=1)return fail(-9);
    ++s->serial;InterlockedExchange(&s->phase,1);return 1;
}
int __cdecl fm08_reputation_rankinfo_plan_complete(unsigned int epoch,unsigned int token,unsigned int generation,int initial)
{
    fm08_reputation_rankinfo_control_state *s=&fm08_reputation_rankinfo_control;
    if(!plan_active||s->writing||s->phase!=1||s->result||s->decision!=1||s->epoch!=epoch||s->token!=token||s->generation!=generation
        ||(initial!=0&&initial!=1)||s->kind!=(unsigned int)(initial?2:3)||s->thread!=GetCurrentThreadId()
        ||s->image_bytes<32||s->image_bytes>FM08_REP_BOOK_MAX_BYTES)return fail(-10);
    if(fm08_reputation_rankinfo_book_publish(owner,epoch,token,s->image,s->image_bytes)!=1)return fail(-11);
    s->years=((const unsigned int *)s->image)[5];s->first=((const unsigned int *)s->image)[6];s->last=((const unsigned int *)s->image)[7];
    s->result=1;plan_active=0;InterlockedExchange(&s->phase,2);return 1;
}
int __cdecl fm08_reputation_rankinfo_plan_cancel(unsigned int epoch,unsigned int token,unsigned int generation)
{
    fm08_reputation_rankinfo_control_state *s=&fm08_reputation_rankinfo_control;
    if(!plan_active||s->writing||s->phase||s->result||s->decision||s->epoch!=epoch||s->token!=token||s->generation!=generation
        ||s->kind!=3||s->thread!=GetCurrentThreadId()||fm08_reputation_rankinfo_owner_resume_annual(owner,epoch,token)!=1)return fail(-12);
    /* No request was exposed and the staged image was never touched. */
    InterlockedExchange(&s->writing,1);memcpy(s,plan_before,60);plan_active=0;
    InterlockedExchange(&s->writing,0);return 1;
}
