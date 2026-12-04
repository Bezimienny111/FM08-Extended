#include "Fm08UefaCoefficientOwner.h"
#include <windows.h>
#include <stdlib.h>
#include <string.h>
typedef char owner_request_size[(sizeof(fm08_uefa_coefficient_owner_request)==692528)?1:-1];
typedef char owner_control_size[(sizeof(fm08_uefa_coefficient_owner_state)==692632)?1:-1];
typedef char owner_club_size[(sizeof(fm08_uefa_projection_club)==84)?1:-1];
typedef char owner_nation_size[(sizeof(fm08_uefa_projection_nation)==68)?1:-1];
typedef struct {
    fm08_uefa_coefficient_owner_request request;
    fm08_uefa_runtime_full_snapshot source;
    fm08_uefa_projection_receipt receipt;
    const void *seed;
    fm08_uefa_coefficient_owner_request *saved_request;
    fm08_uefa_projection_receipt saved_receipt;
    int load_origin;
} retained_operation;
fm08_uefa_coefficient_owner_state fm08_uefa_coefficient_owner_control={1,sizeof(fm08_uefa_coefficient_owner_state)};
static retained_operation *retained[2];
static volatile LONG busy,sticky;
static unsigned int bound_epoch,bound_token,last_generation,last_serial;
static fm08_uefa_runtime_full_snapshot *matched_source;
static unsigned int matched_generation,matched_epoch,matched_token,matched_date,matched_thread,load_serial;
static int matched_next_year;
static const void *matched_seed;
static void release_operation(retained_operation *r){if(r){free(r->saved_request);free(r);}}
static int zero(const void *p,size_t bytes){const unsigned char *v=p;while(bytes--)if(*v++)return 0;return 1;}
static int valid_api(const fm08_uefa_coefficient_owner_api *a)
{
    return a&&a->abi==1&&a->canonical_seed&&a->token&&a->export_full&&a->held&&a->log&&a->hold
        &&a->projection.abi==1&&a->projection.database&&a->projection.euro_seed&&a->projection.team_lookup
        &&a->projection.club_lookup&&a->projection.nation_lookup&&a->projection.held;
}
static int fail(const fm08_uefa_coefficient_owner_api *a,int reason,int detail)
{
    fm08_uefa_coefficient_owner_state *s=&fm08_uefa_coefficient_owner_control;
    InterlockedExchange(&sticky,1);s->reason=reason;s->result=reason;s->phase=-1;s->active=1;
    if(a&&a->log)a->log(a->context,reason,detail);
    if(a&&a->hold)a->hold(a->context,reason,detail);
    return reason;
}
static void plan_for(const retained_operation *r,fm08_uefa_projection_plan *p)
{
    const fm08_uefa_coefficient_owner_request *q=&r->request;memset(p,0,sizeof *p);
    p->abi=1;p->mode=q->mode;p->epoch=q->epoch;p->owner_token=q->owner_token;
    p->operation_id_low=q->operation_id_low;p->operation_id_high=q->operation_id_high;p->season=q->season;
    p->club_count=q->club_count;p->nation_count=q->nation_count;p->clubs=q->clubs;p->nations=q->nations;
}
static int request_valid(const fm08_uefa_coefficient_owner_request *q,unsigned int generation)
{
    return q->abi==1&&q->bytes==sizeof *q&&(q->mode==1||q->mode==2)&&q->season>=1900&&q->season<=2200
        &&q->epoch&&q->owner_token&&(q->operation_id_low||q->operation_id_high)&&q->generation==generation
        &&generation&&q->command_serial&&q->club_count>=1&&q->club_count<=8192&&q->nation_count>=1&&q->nation_count<=64
        &&zero(q->clubs+q->club_count,(8192u-(unsigned int)q->club_count)*sizeof q->clubs[0])
        &&zero(q->nations+q->nation_count,(64u-(unsigned int)q->nation_count)*sizeof q->nations[0]);
}
static int source_valid(const retained_operation *r)
{
    const fm08_uefa_runtime_full_snapshot *s=&r->source;const fm08_uefa_coefficient_owner_request *q=&r->request;int c;
    if(s->abi!=2||s->bytes!=sizeof *s||s->phase_season!=q->season||s->phase.abi!=1||s->phase.bytes!=sizeof s->phase
        ||s->phase.status.world_epoch!=q->epoch||!s->phase.status.configured||s->phase.status.world_mode!=2
        ||s->phase.status.setup_status<1)return 0;
    if(q->mode==1&&s->annual_flags==4)return !s->annual.abi&&!s->event_sequence&&!s->retired_events
        &&!s->phase.status.event_sequence&&zero(s->phase.status.completed_stages,sizeof s->phase.status.completed_stages)
        &&zero(&s->annual,sizeof s->annual)&&zero(&s->proposal,sizeof s->proposal)&&zero(s->plans,sizeof s->plans)
        &&zero(s->phase.cards,sizeof s->phase.cards)&&zero(s->phase.knockout,sizeof s->phase.knockout);
    if((s->annual_flags!=3&&s->annual_flags!=7)||s->annual.season!=q->season||s->annual.completed!=0x7FFFFu)return 0;
    for(c=0;c<3;++c)if(s->phase.status.completed_stages[c]!=63u||s->phase.knockout[c].completed!=23)return 0;
    return 1;
}
static int current_source(const retained_operation *r,const fm08_uefa_coefficient_owner_api *a,
    fm08_uefa_runtime_full_snapshot *current,int exact)
{
    const fm08_uefa_coefficient_owner_request *q=&r->request;
    return a->canonical_seed(a->context)==r->seed&&r->seed==a->projection.euro_seed
        &&a->token(a->context)==q->owner_token&&a->export_full(a->context,current,sizeof *current)==1
        &&current->abi==2&&current->bytes==sizeof *current&&current->phase_season==q->season
        &&current->phase.abi==1&&current->phase.bytes==sizeof current->phase&&current->phase.status.configured
        &&current->phase.status.world_mode==2&&current->phase.status.setup_status>=1
        &&current->phase.status.world_epoch==q->epoch&&(!exact||!memcmp(current,&r->source,sizeof *current));
}
static int coherent(const retained_operation *r,const fm08_uefa_coefficient_owner_api *a,
    fm08_uefa_runtime_full_snapshot *current)
{
    const fm08_uefa_coefficient_owner_state *s=&fm08_uefa_coefficient_owner_control;
    return (s->abi==1||s->abi==2)&&s->bytes==sizeof *s&&s->enabled==1&&s->active==1&&s->phase==1
        &&s->generation==r->request.generation&&!s->result&&!s->reason&&zero(s->reserved,sizeof s->reserved)
        &&!memcmp(&s->request,&r->request,sizeof s->request)
        &&a->held(a->context,&r->source,r->request.generation,r->request.command_serial)==1&&current_source(r,a,current,1);
}
int __cdecl fm08_uefa_coefficient_owner_process(const fm08_uefa_runtime_full_snapshot *source,unsigned int generation,
    const fm08_uefa_coefficient_owner_api *a)
{
    fm08_uefa_coefficient_owner_state *s=&fm08_uefa_coefficient_owner_control;
    retained_operation *r=NULL,*old;fm08_uefa_runtime_full_snapshot *current=NULL;
    fm08_uefa_projection_plan p;fm08_uefa_projection_progress progress;int result=0,index=0,i,reason=0,detail=0;
    if(sticky)return s->result<0?s->result:UEFA_COEFFICIENT_OWNER_STALE;
    if(!s->enabled)return UEFA_COEFFICIENT_OWNER_DISABLED;
    if(InterlockedCompareExchange(&busy,1,0))return UEFA_COEFFICIENT_OWNER_BUSY;
    memset(&progress,0,sizeof progress);
    __try {
        if(!valid_api(a)){reason=UEFA_COEFFICIENT_OWNER_BAD_API;goto done;}
        if(!source||(s->abi!=1&&s->abi!=2)||s->bytes!=sizeof *s||s->enabled!=1||s->active||s->phase<0
            ||(s->phase!=0&&s->phase!=2)||!zero(s->reserved,sizeof s->reserved)){reason=UEFA_COEFFICIENT_OWNER_BAD_CONTROL;goto done;}
        r=calloc(1,sizeof *r);current=malloc(sizeof *current);if(!r||!current){reason=UEFA_COEFFICIENT_OWNER_MEMORY;goto done;}
        memcpy(&r->request,&s->request,sizeof r->request);memcpy(&r->source,source,sizeof r->source);
        r->seed=a->canonical_seed(a->context);
        if(!request_valid(&r->request,generation)||!source_valid(r)){reason=UEFA_COEFFICIENT_OWNER_BAD_REQUEST;goto done;}
        if(bound_epoch&&(bound_epoch!=r->request.epoch||bound_token!=r->request.owner_token)){reason=UEFA_COEFFICIENT_OWNER_STALE;goto done;}
        if(a->held(a->context,&r->source,generation,r->request.command_serial)!=1||!current_source(r,a,current,1)){
            reason=UEFA_COEFFICIENT_OWNER_STALE;goto done;}
        index=(int)r->request.mode-1;old=retained[index];
        if(old&&!old->load_origin&&old->request.generation==generation&&old->request.command_serial==r->request.command_serial){
            if(memcmp(&old->request,&r->request,sizeof r->request)||memcmp(&old->source,&r->source,sizeof r->source)||old->seed!=r->seed){
                reason=UEFA_COEFFICIENT_OWNER_CHANGED;goto done;}
            s->active=1;s->phase=1;s->generation=generation;s->result=0;s->reason=0;
            if(!coherent(r,a,current)){reason=UEFA_COEFFICIENT_OWNER_STALE;goto done;}
            plan_for(old,&p);if(fm08_uefa_coefficient_projection_after(&a->projection,&p,&old->receipt,&progress)!=1
                ||!coherent(r,a,current)){
                reason=UEFA_COEFFICIENT_OWNER_READBACK;goto done;}
            memcpy(&s->receipt,&old->receipt,sizeof s->receipt);s->result=UEFA_COEFFICIENT_OWNER_CACHED;
            s->phase=2;s->active=0;result=UEFA_COEFFICIENT_OWNER_CACHED;goto done;
        }
        for(i=0;i<2;++i)if(retained[i]&&retained[i]->request.operation_id_low==r->request.operation_id_low
            &&retained[i]->request.operation_id_high==r->request.operation_id_high){reason=UEFA_COEFFICIENT_OWNER_CHANGED;goto done;}
        if(generation<last_generation||r->request.command_serial<=last_serial){reason=UEFA_COEFFICIENT_OWNER_CHANGED;goto done;}
        s->active=1;s->phase=1;s->generation=generation;s->result=0;s->reason=0;
        s->failed_uid=s->writes=s->rollbacks=0;memset(&s->receipt,0,sizeof s->receipt);
        if(!coherent(r,a,current)){reason=UEFA_COEFFICIENT_OWNER_STALE;goto done;}
        plan_for(r,&p);detail=fm08_uefa_coefficient_project(&a->projection,&p,&r->receipt,sizeof r->receipt,&progress);
        s->failed_uid=progress.failed_uid;s->writes=progress.writes;s->rollbacks=progress.rollbacks;
        if(detail!=1&&detail!=2){reason=UEFA_COEFFICIENT_OWNER_PROJECT_REFUSED;goto done;}
        if(!coherent(r,a,current)||fm08_uefa_coefficient_projection_after(&a->projection,&p,&r->receipt,&progress)!=1
            ||!coherent(r,a,current)){reason=UEFA_COEFFICIENT_OWNER_READBACK;goto done;}
        bound_epoch=r->request.epoch;bound_token=r->request.owner_token;last_generation=generation;last_serial=r->request.command_serial;
        release_operation(old);retained[index]=r;r=NULL;memcpy(&s->receipt,&retained[index]->receipt,sizeof s->receipt);
        s->result=1;s->phase=2;s->active=0;result=1;
done: ;
    }__except(EXCEPTION_EXECUTE_HANDLER){reason=UEFA_COEFFICIENT_OWNER_STALE;}
    free(current);release_operation(r);InterlockedExchange(&busy,0);
    return reason?fail(a,reason,detail):result;
}
static int lifecycle_source(const retained_operation *r,unsigned int mode,const fm08_uefa_coefficient_owner_api *a,
    fm08_uefa_runtime_full_snapshot *current)
{
    int next;
    if(a->canonical_seed(a->context)!=r->seed||r->seed!=a->projection.euro_seed||a->token(a->context)!=r->request.owner_token
        ||a->export_full(a->context,current,sizeof *current)!=1||current->abi!=2||current->bytes!=sizeof *current
        ||current->phase.abi!=1||current->phase.bytes!=sizeof current->phase||current->phase.status.world_epoch!=r->request.epoch
        ||current->phase.status.world_mode!=2||!current->phase.status.configured||current->phase.status.setup_status<1)return 0;
    if(mode==1)return current->phase_season==r->request.season;
    if(!a->next_rollover_year)return 0;next=a->next_rollover_year(a->context);
    return next>=1901&&next<=2201&&next-1==r->request.season;
}
int __cdecl fm08_uefa_coefficient_owner_get_retained_lifecycle(unsigned int mode,const fm08_uefa_coefficient_owner_api *a,
    fm08_uefa_projection_receipt *output,unsigned int bytes)
{
    retained_operation *r;fm08_uefa_projection_plan p;fm08_uefa_projection_progress progress;
    fm08_uefa_runtime_full_snapshot *current;int result=0;
    if(sticky||fm08_uefa_coefficient_projection_terminal())return -1;
    if(mode<1||mode>2||!valid_api(a)||!output||bytes!=sizeof *output)return -1;
    if(InterlockedCompareExchange(&busy,1,0))return 0;
    current=malloc(sizeof *current);r=retained[mode-1];
    __try {if(current&&r&&lifecycle_source(r,mode,a,current)){
            plan_for(r,&p);memset(&progress,0,sizeof progress);
            if(fm08_uefa_coefficient_projection_after_lifecycle(&a->projection,&p,&r->receipt,&progress)==1
                &&lifecycle_source(r,mode,a,current)){
                memcpy(output,&r->receipt,sizeof *output);result=1;}
    }}__except(EXCEPTION_EXECUTE_HANDLER){result=0;}
    free(current);InterlockedExchange(&busy,0);return result;
}
static int loaded_source(const fm08_uefa_runtime_full_snapshot *p,unsigned int epoch)
{
    return p&&p->abi==2&&p->bytes==sizeof *p&&p->phase.abi==1&&p->phase.bytes==sizeof p->phase
        &&p->phase.status.configured&&p->phase.status.world_mode==2&&p->phase.status.setup_status>0
        &&p->phase.status.world_epoch==epoch&&p->phase_season>=1900&&p->phase_season<=2200
        &&(p->annual_flags==0||p->annual_flags==2||p->annual_flags==3||p->annual_flags==4||p->annual_flags==6||p->annual_flags==7);
}
static int valid_load_api(const fm08_uefa_coefficient_load_api *a)
{
    return a&&a->abi==1&&a->load_generation&&a->epoch&&a->owner_token&&a->date
        &&a->next_rollover_year>=1901&&a->next_rollover_year<=2201&&a->source&&a->canonical_seed&&a->export_full
        &&a->attest&&a->log&&a->hold&&a->projection.abi==1&&a->projection.database&&a->projection.euro_seed
        &&a->projection.team_lookup&&a->projection.club_lookup&&a->projection.nation_lookup;
}
static int load_frame(const fm08_uefa_coefficient_load_api *a,const fm08_uefa_runtime_full_snapshot *reference,
    fm08_uefa_runtime_full_snapshot *scratch)
{
    return valid_load_api(a)&&loaded_source(reference,a->epoch)&&!memcmp(a->source,reference,sizeof *reference)
        &&a->attest(a->context,a)==1&&a->canonical_seed(a->context)==a->projection.euro_seed
        &&a->export_full(a->context,scratch,sizeof *scratch)==1&&fm08_uefa_loaded_state_equal(scratch,reference)
        &&a->attest(a->context,a)==1;
}
static int matched(const fm08_uefa_coefficient_load_api *a,fm08_uefa_runtime_full_snapshot *scratch)
{
    return matched_source&&a->load_generation==matched_generation&&a->epoch==matched_epoch&&a->owner_token==matched_token
        &&a->date==matched_date&&a->next_rollover_year==matched_next_year&&GetCurrentThreadId()==matched_thread
        &&a->projection.euro_seed==matched_seed&&load_frame(a,matched_source,scratch);
}
static int load_failure(const fm08_uefa_coefficient_load_api *a,int reason,int detail)
{
    fm08_uefa_coefficient_owner_state *s=&fm08_uefa_coefficient_owner_control;
    InterlockedExchange(&sticky,1);s->result=s->reason=reason;s->phase=-1;s->active=1;
    if(a&&a->log)a->log(a->context,reason,detail);if(a&&a->hold)a->hold(a->context,reason,detail);return reason;
}
int __cdecl fm08_uefa_coefficient_owner_begin_matched_load(const fm08_uefa_coefficient_load_api *a)
{
    fm08_uefa_coefficient_owner_state *s=&fm08_uefa_coefficient_owner_control;
    fm08_uefa_runtime_full_snapshot *copy=NULL,*scratch=NULL;int result=0,reason=0,i;
    if(fm08_uefa_coefficient_projection_terminal())return UEFA_COEFFICIENT_OWNER_PROJECT_REFUSED;
    if(InterlockedCompareExchange(&busy,1,0))return UEFA_COEFFICIENT_OWNER_BUSY;
    __try {
        if(!valid_load_api(a)||s->abi!=2||s->bytes!=sizeof *s||s->enabled!=1||!zero(s->reserved,sizeof s->reserved)){
            reason=UEFA_COEFFICIENT_OWNER_BAD_API;goto begin_done;}
        copy=malloc(sizeof *copy);scratch=malloc(sizeof *scratch);if(!copy||!scratch){reason=UEFA_COEFFICIENT_OWNER_MEMORY;goto begin_done;}
        memcpy(copy,a->source,sizeof *copy);if(!load_frame(a,copy,scratch)){reason=UEFA_COEFFICIENT_OWNER_STALE;goto begin_done;}
        if(matched_generation==a->load_generation){
            if(sticky||!matched(a,scratch)){reason=UEFA_COEFFICIENT_OWNER_CHANGED;goto begin_done;}result=2;goto begin_done;}
        if(a->load_generation<matched_generation||(bound_epoch&&a->epoch==bound_epoch)){
            reason=UEFA_COEFFICIENT_OWNER_STALE;goto begin_done;}
        for(i=0;i<2;++i){release_operation(retained[i]);retained[i]=NULL;}free(matched_source);matched_source=copy;copy=NULL;
        matched_generation=a->load_generation;matched_epoch=a->epoch;matched_token=a->owner_token;matched_date=a->date;
        matched_next_year=a->next_rollover_year;matched_seed=a->projection.euro_seed;matched_thread=GetCurrentThreadId();
        bound_epoch=a->epoch;bound_token=a->owner_token;last_generation=last_serial=load_serial=0;
        InterlockedExchange(&sticky,0);memset(&s->request,0,sizeof s->request);memset(&s->receipt,0,sizeof s->receipt);
        s->generation=a->load_generation;s->result=s->reason=s->failed_uid=s->writes=s->rollbacks=0;s->phase=0;s->active=0;result=1;
begin_done: ;
    }__except(EXCEPTION_EXECUTE_HANDLER){reason=UEFA_COEFFICIENT_OWNER_STALE;}
    free(scratch);free(copy);InterlockedExchange(&busy,0);return reason?load_failure(a,reason,0):result;
}
typedef struct {const fm08_uefa_coefficient_load_api *api;fm08_uefa_runtime_full_snapshot *scratch;} load_context;
static int __cdecl load_held(void *raw,unsigned int epoch,unsigned int token,int season)
{
    load_context *c=raw;return epoch==matched_epoch&&token==matched_token&&season>=1900&&season<=2200&&matched(c->api,c->scratch);
}
static int __cdecl load_write(void *raw,void *dst,const void *src,unsigned int n,int rollback)
{load_context *c=raw;return c->api->projection.write(c->api->projection.context,dst,src,n,rollback);}
static int __cdecl load_sort(void *raw,void **rows,int count)
{load_context *c=raw;return c->api->projection.sort_shadow(c->api->projection.context,rows,count);}
static int load_coherent(const fm08_uefa_coefficient_load_api *a,const fm08_uefa_coefficient_owner_request *wire,
    const fm08_uefa_projection_receipt *input,fm08_uefa_runtime_full_snapshot *scratch)
{
    const fm08_uefa_coefficient_owner_state *s=&fm08_uefa_coefficient_owner_control;
    return s->abi==2&&s->bytes==sizeof *s&&s->enabled==1&&s->active==1&&s->phase==1&&!s->result&&!s->reason
        &&s->generation==a->load_generation&&zero(s->reserved,sizeof s->reserved)&&!memcmp(&s->request,wire,sizeof *wire)
        &&(!input||!memcmp(&s->receipt,input,sizeof *input))&&matched(a,scratch);
}
int __cdecl fm08_uefa_coefficient_owner_process_matched_load(const fm08_uefa_coefficient_load_api *a)
{
    fm08_uefa_coefficient_owner_state *s=&fm08_uefa_coefficient_owner_control;
    retained_operation *r=NULL,*old;fm08_uefa_coefficient_owner_request *wire=NULL;
    fm08_uefa_projection_receipt input,original;fm08_uefa_projection_plan p;fm08_uefa_projection_api projection;
    fm08_uefa_projection_progress progress;load_context ctx;int reason=0,detail=0,result=0,index=0;
    if(sticky||fm08_uefa_coefficient_projection_terminal())return UEFA_COEFFICIENT_OWNER_PROJECT_REFUSED;
    if(InterlockedCompareExchange(&busy,1,0))return UEFA_COEFFICIENT_OWNER_BUSY;
    memset(&ctx,0,sizeof ctx);memset(&progress,0,sizeof progress);ctx.api=a;
    __try {
        if(!valid_load_api(a)||s->abi!=2||s->bytes!=sizeof *s||s->enabled!=1||s->active||s->phase!=1){
            reason=UEFA_COEFFICIENT_OWNER_BAD_CONTROL;goto load_done;}
        r=calloc(1,sizeof *r);wire=malloc(sizeof *wire);ctx.scratch=malloc(sizeof *ctx.scratch);
        if(!r||!wire||!ctx.scratch){reason=UEFA_COEFFICIENT_OWNER_MEMORY;goto load_done;}
        if(!matched(a,ctx.scratch)){reason=UEFA_COEFFICIENT_OWNER_STALE;goto load_done;}
        memcpy(wire,&s->request,sizeof *wire);memcpy(&input,&s->receipt,sizeof input);
        if(!request_valid(wire,wire->generation)||wire->owner_token!=a->owner_token){reason=UEFA_COEFFICIENT_OWNER_BAD_REQUEST;goto load_done;}
        if(wire->mode==1&&(wire->generation!=a->load_generation||wire->epoch!=a->epoch||wire->season!=matched_source->phase_season)){
            reason=UEFA_COEFFICIENT_OWNER_BAD_REQUEST;goto load_done;}
        if(wire->mode==2&&wire->season!=a->next_rollover_year-1){reason=UEFA_COEFFICIENT_OWNER_BAD_REQUEST;goto load_done;}
        index=(int)wire->mode-1;old=retained[index];
        projection=a->projection;projection.context=&ctx;projection.held=load_held;
        projection.write=a->projection.write?load_write:NULL;projection.sort_shadow=a->projection.sort_shadow?load_sort:NULL;
        if(old&&old->load_origin){const fm08_uefa_coefficient_owner_request *saved=index?old->saved_request:&old->request;
            if(!saved||memcmp(saved,wire,sizeof *wire)||(index&&memcmp(&input,&old->saved_receipt,sizeof input)&&memcmp(&input,&old->receipt,sizeof input))){
                reason=UEFA_COEFFICIENT_OWNER_CHANGED;goto load_done;}
            s->active=1;s->phase=1;s->result=s->reason=0;s->generation=a->load_generation;
            if(!load_coherent(a,wire,index?&input:NULL,ctx.scratch)){reason=UEFA_COEFFICIENT_OWNER_STALE;goto load_done;}
            plan_for(old,&p);detail=index?fm08_uefa_coefficient_projection_after_lifecycle(&projection,&p,&old->receipt,&progress)
                :fm08_uefa_coefficient_projection_after(&projection,&p,&old->receipt,&progress);
            if(detail!=1||!load_coherent(a,wire,index?&input:NULL,ctx.scratch)){reason=UEFA_COEFFICIENT_OWNER_READBACK;goto load_done;}
            memcpy(&s->receipt,&old->receipt,sizeof s->receipt);s->result=2;s->phase=2;s->active=0;result=2;goto load_done;
        }
        if(!index&&wire->command_serial<=load_serial){reason=UEFA_COEFFICIENT_OWNER_CHANGED;goto load_done;}
        memcpy(&r->request,wire,sizeof *wire);memcpy(&r->source,matched_source,sizeof r->source);r->seed=matched_seed;r->load_origin=1;
        r->request.epoch=a->epoch;
        s->active=1;s->phase=1;s->generation=a->load_generation;s->result=s->reason=0;s->writes=s->rollbacks=s->failed_uid=0;
        if(!load_coherent(a,wire,index?&input:NULL,ctx.scratch)){reason=UEFA_COEFFICIENT_OWNER_STALE;goto load_done;}
        plan_for(r,&p);
        if(index){
            original.abi=1;original.bytes=sizeof original;original.mode=2;original.epoch=wire->epoch;original.owner_token=wire->owner_token;
            original.operation_id_low=wire->operation_id_low;original.operation_id_high=wire->operation_id_high;
            original.season=wire->season;original.club_count=wire->club_count;original.nation_count=wire->nation_count;
            if(memcmp(&original,&input,sizeof input)){reason=UEFA_COEFFICIENT_OWNER_BAD_REQUEST;goto load_done;}
            r->saved_request=malloc(sizeof *wire);if(!r->saved_request){reason=UEFA_COEFFICIENT_OWNER_MEMORY;goto load_done;}
            memcpy(r->saved_request,wire,sizeof *wire);r->saved_receipt=input;r->receipt=input;r->receipt.epoch=a->epoch;
            detail=fm08_uefa_coefficient_projection_after_lifecycle(&projection,&p,&r->receipt,&progress);
            if(detail!=1){reason=UEFA_COEFFICIENT_OWNER_READBACK;goto load_done;}
        }else{
            detail=fm08_uefa_coefficient_project(&projection,&p,&r->receipt,sizeof r->receipt,&progress);
            s->writes=progress.writes;s->rollbacks=progress.rollbacks;s->failed_uid=progress.failed_uid;
            if((detail!=1&&detail!=2)||fm08_uefa_coefficient_projection_after(&projection,&p,&r->receipt,&progress)!=1){
                reason=UEFA_COEFFICIENT_OWNER_PROJECT_REFUSED;goto load_done;}
        }
        if(!load_coherent(a,wire,index?&input:NULL,ctx.scratch)){reason=UEFA_COEFFICIENT_OWNER_STALE;goto load_done;}
        release_operation(old);retained[index]=r;r=NULL;if(!index)load_serial=wire->command_serial;
        memcpy(&s->receipt,&retained[index]->receipt,sizeof s->receipt);s->result=1;s->phase=2;s->active=0;result=1;
load_done: ;
    }__except(EXCEPTION_EXECUTE_HANDLER){reason=UEFA_COEFFICIENT_OWNER_STALE;}
    free(ctx.scratch);free(wire);release_operation(r);InterlockedExchange(&busy,0);
    return reason?load_failure(a,reason,detail):result;
}
int __cdecl fm08_uefa_coefficient_owner_get_retained(unsigned int mode,const fm08_uefa_coefficient_owner_api *a,
    fm08_uefa_projection_receipt *output,unsigned int bytes)
{
    retained_operation *r;fm08_uefa_projection_plan p;fm08_uefa_projection_progress progress;
    fm08_uefa_runtime_full_snapshot *current;int result=0;
    if(sticky)return -1;
    if(mode<1||mode>2||!valid_api(a)||!output||bytes!=sizeof *output)return -1;
    if(InterlockedCompareExchange(&busy,1,0))return 0;
    current=malloc(sizeof *current);r=retained[mode-1];
    __try {if(current&&r&&current_source(r,a,current,0)){
        plan_for(r,&p);memset(&progress,0,sizeof progress);
        if(fm08_uefa_coefficient_projection_after(&a->projection,&p,&r->receipt,&progress)==1&&current_source(r,a,current,0)){
            memcpy(output,&r->receipt,sizeof *output);result=1;}
    }}__except(EXCEPTION_EXECUTE_HANDLER){result=0;}
    free(current);InterlockedExchange(&busy,0);return result;
}
