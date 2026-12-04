#include "Fm08UefaAnnualBoundary.h"
#include <windows.h>
#include <stddef.h>
#include <limits.h>
#include <string.h>

typedef char annual_header_must_be_64[(offsetof(fm08_uefa_annual_boundary_state,captured)==64)?1:-1];
typedef char annual_transport_must_be_140964[(sizeof(fm08_uefa_annual_boundary_state)==140964)?1:-1];
typedef char annual_holder_offset60[(offsetof(fm08_uefa_annual_boundary_state,initial_cl_holder_uid)==60)?1:-1];
typedef char coefficient_request_bytes12304[(sizeof(fm08_uefa_boundary_coefficient_request)==12304)?1:-1];
typedef char coefficient_response_fits[(sizeof(fm08_uefa_coefficient_receipt)<=2*sizeof(fm08_uefa_qualifying_state))?1:-1];
fm08_uefa_annual_boundary_state fm08_uefa_annual_boundary_control={1,sizeof(fm08_uefa_annual_boundary_state),0};
static fm08_uefa_boundary_coefficient_request coefficient_request_cache;
static fm08_uefa_coefficient_receipt coefficient_response_cache;
static fm08_uefa_score_archive score_response_cache;
typedef char score_response_fits[(sizeof(fm08_uefa_score_archive)<=2*sizeof(fm08_uefa_qualifying_state))?1:-1];

static int fail(int reason)
{
    InterlockedExchange(&fm08_uefa_annual_boundary_control.active,1);
    fm08_uefa_annual_boundary_control.result=reason;
    InterlockedExchange(&fm08_uefa_annual_boundary_control.phase,reason);
    return reason;
}
static int zero(const void *data,unsigned int bytes)
{
    const unsigned char *p=data;unsigned int i;
    for(i=0;i<bytes;++i)if(p[i])return 0;
    return 1;
}
static int fresh(const fm08_uefa_qualifying_state *p,int year)
{
    return p->season==year&&!p->drawn&&!p->completed&&!p->revision
        &&fm08_uefa_qualifying_validate(p);
}
static int closed(const fm08_uefa_runtime_full_snapshot *p)
{
    int c;
    if(p->abi!=2||p->bytes!=sizeof *p||p->phase.abi!=1||p->phase.bytes!=sizeof p->phase
        ||!p->phase.status.configured||p->phase.status.world_mode!=2||p->phase.status.setup_status<1
        ||!p->phase.status.world_epoch||p->phase_season<1900||p->phase_season>=65535)return 0;
    for(c=0;c<3;++c)if(p->phase.status.completed_stages[c]!=63||p->phase.knockout[c].completed!=23)return 0;
    return 1;
}
static int initial_source(const fm08_uefa_runtime_full_snapshot *p)
{
    return p->abi==2&&p->bytes==sizeof *p&&p->phase.abi==1&&p->phase.bytes==sizeof p->phase
        &&p->phase.status.configured&&p->phase.status.world_mode==2&&p->phase.status.setup_status>0
        &&p->phase.status.world_epoch&&p->phase_season>=1900&&p->phase_season<=2200&&p->annual_flags==4
        &&!p->retired_events&&!p->phase.status.event_sequence
        &&zero(p->phase.status.completed_stages,sizeof p->phase.status.completed_stages)
        &&zero(p->phase.knockout,sizeof p->phase.knockout)&&zero(p->phase.cards,sizeof p->phase.cards);
}
static int acknowledged_annual_progress(const fm08_uefa_annual_boundary_state *s,
    const fm08_uefa_runtime_full_snapshot *p,unsigned int token,unsigned int date,int year)
{
    unsigned __int64 retired,events;unsigned int old;
    if(s->phase!=2||(s->result!=1&&s->result!=2)||s->decision!=3||!s->generation
        ||s->epoch!=p->phase.status.world_epoch||s->world_token!=token||s->date!=date
        ||s->source_year!=p->phase_season||s->target_year!=year||s->initial_cl_holder_uid
        ||!closed(&s->captured)||!fresh(&s->plan,year)||p->annual_flags
        ||p->annual.completed||fm08_uefa_qualifying_failed_node(&p->annual)>=0
        ||!fm08_uefa_qualifying_validate(&p->annual)
        ||memcmp(&p->annual,&s->plan,offsetof(fm08_uefa_qualifying_state,extra_count))
        ||memcmp(p->annual.direct,s->plan.direct,sizeof p->annual.direct)
        ||p->phase.status.event_sequence!=s->captured.phase.status.event_sequence
        ||memcmp(p->phase.slot_uids,s->captured.phase.slot_uids,
            sizeof p->phase - offsetof(fm08_uefa_runtime_snapshot,slot_uids)))return 0;
    old=s->captured.annual.abi?1u+fm08_uefa_qualifying_revision(&s->captured.annual)
        +((s->captured.annual_flags&2u)?1u:0u)+((s->captured.annual_flags&1u)?1u:0u):0u;
    retired=(unsigned __int64)s->captured.retired_events+old;
    events=retired+p->phase.status.event_sequence+1u+fm08_uefa_qualifying_revision(&p->annual);
    return retired<=UINT_MAX&&events<=UINT_MAX&&p->retired_events==(unsigned int)retired
        &&p->event_sequence==(unsigned int)events;
}
static int coherent(const fm08_uefa_annual_boundary_state *s,const fm08_uefa_runtime_full_snapshot *captured,
    unsigned int generation,unsigned int token,unsigned int date,int uid,const fm08_uefa_annual_boundary_api *api,
    unsigned int abi,int initial,int submitted)
{
    fm08_uefa_runtime_full_snapshot current;
    return s->abi==abi&&s->bytes==sizeof *s&&s->enabled==1&&s->active==1&&s->phase==1
        &&s->generation==generation&&s->epoch==captured->phase.status.world_epoch&&s->events==captured->event_sequence
        &&s->source_year==captured->phase_season&&s->target_year==captured->phase_season+(initial?0:1)
        &&s->world_token==token&&s->date==date&&s->receiver_uid==uid&&!s->result
        &&((initial&&submitted)?s->initial_cl_holder_uid>0:!s->initial_cl_holder_uid)
        &&!memcmp(&s->captured,captured,sizeof *captured)&&api->ready()&&api->token()==token&&api->date()==date
        &&api->export_full(&current,sizeof current)&&!memcmp(captured,&current,sizeof current);
}
static int begin_boundary(int uid,const fm08_uefa_runtime_full_snapshot *source,
    const fm08_uefa_annual_boundary_api *api,int initial)
{
    fm08_uefa_annual_boundary_state *s=&fm08_uefa_annual_boundary_control;
    fm08_uefa_runtime_full_snapshot captured,current;
    fm08_uefa_qualifying_state plan,history;
    fm08_uefa_qualifier_metadata metadata;
    unsigned int generation,token,date,abi,polls=0;int year,has_history,sample_count=0,i,holder=0,coefficient_cached=0,score_cached=0;
    unsigned char samples[8192];long answer;
    if(!source||!api||!api->token||!api->date||!api->yield||!api->export_full
        ||(!initial&&(!api->acknowledge||!api->prepare))||(initial&&!api->prepare_initial)
        ||!api->random||!api->log||!api->ready
        ||(s->abi!=1&&s->abi!=2)||(initial&&s->abi!=2)||s->bytes!=sizeof *s||s->enabled!=1
        ||(!initial&&s->initial_cl_holder_uid&&!(s->abi==2&&!s->active&&s->phase==2&&s->decision==3&&s->result==1))
        ||(uid!=1301394&&uid!=1301396&&uid!=99000001))return FM08_UEFA_ANNUAL_BAD_ARGUMENT;
    if(InterlockedCompareExchange(&s->active,1,0))return FM08_UEFA_ANNUAL_BUSY;
    // Private copies prevent external writes from changing a validated request.
    memcpy(&captured,source,sizeof captured);
    abi=s->abi;token=api->token();date=api->date();
    if(!token||!date||!api->ready()||(initial?!initial_source(&captured):!closed(&captured))
        ||!api->export_full(&current,sizeof current)
        ||memcmp(&captured,&current,sizeof current))return fail(FM08_UEFA_ANNUAL_BAD_SOURCE);
    year=captured.phase_season+(initial?0:1);
    if(captured.annual.abi&&captured.annual_flags==(initial?4u:0u)
        &&(fresh(&captured.annual,year)||(!initial&&acknowledged_annual_progress(s,&captured,token,date,year)))){
        if(initial){
            fm08_uefa_phase_reseed minimal;fm08_uefa_qualifying_node node;int found=0;
            memset(&minimal,0,sizeof minimal);minimal.abi=1;minimal.season=year;
            minimal.teams[0][0].uid=captured.proposal.teams[0][0].uid;
            if(captured.event_sequence!=1||minimal.teams[0][0].uid<=0
                ||!fm08_uefa_qualifying_node_info(&captured.annual,19,&node))return fail(FM08_UEFA_ANNUAL_BAD_SOURCE);
            for(i=0;i<node.direct;++i)if(captured.annual.direct[19][i]==minimal.teams[0][0].uid)found=1;
            if(!found||memcmp(&minimal,&captured.proposal,sizeof minimal)||!zero(captured.plans,sizeof captured.plans))
                return fail(FM08_UEFA_ANNUAL_BAD_SOURCE);
            if(s->initial_cl_holder_uid&&s->initial_cl_holder_uid!=minimal.teams[0][0].uid)
                return fail(FM08_UEFA_ANNUAL_BAD_SOURCE);
        }
        // The other two cup reset callbacks share this same prepared annual.
        // No owner request, ACK, prepare call or RNG is repeated.
        s->result=FM08_UEFA_ANNUAL_ALREADY_PREPARED;
        InterlockedExchange(&s->phase,2);InterlockedExchange(&s->active,0);return s->result;
    }
    has_history=!initial&&captured.annual.abi!=0;
    if(initial&&s->initial_cl_holder_uid&&!(s->phase==2&&s->decision==3&&s->result==1))
        return fail(FM08_UEFA_ANNUAL_BAD_SOURCE);
    if((initial&&(captured.event_sequence||captured.annual.abi||!zero(&captured.annual,sizeof captured.annual)
        ||!zero(&captured.proposal,sizeof captured.proposal)||!zero(captured.plans,sizeof captured.plans)))
        ||(has_history&&((captured.annual_flags!=3&&(abi!=2||captured.annual_flags!=7))||captured.annual.season!=captured.phase_season
        ||captured.annual.completed!=0x7FFFFu||!fm08_uefa_qualifying_validate(&captured.annual)))
        ||(!initial&&!has_history&&(captured.annual_flags||!zero(&captured.annual,sizeof captured.annual)))
        ||s->generation==UINT_MAX)return fail(FM08_UEFA_ANNUAL_BAD_SOURCE);
    generation=++s->generation;s->epoch=captured.phase.status.world_epoch;s->events=captured.event_sequence;
    s->source_year=captured.phase_season;s->target_year=year;s->world_token=token;s->date=date;s->receiver_uid=uid;
    s->decision=0;s->result=0;s->initial_cl_holder_uid=0;
    s->sample_count=s->sample_serial=0;memset(s->samples,0,sizeof s->samples);
    memset(&coefficient_request_cache,0,sizeof coefficient_request_cache);
    memset(&coefficient_response_cache,0,sizeof coefficient_response_cache);
    memset(&score_response_cache,0,sizeof score_response_cache);
    memcpy(&s->captured,&captured,sizeof captured);
    memset(&s->history,0,sizeof s->history);memset(&s->plan,0,sizeof s->plan);memset(&s->metadata,0,sizeof s->metadata);
    InterlockedExchange(&s->phase,1);
    for(;;){
        answer=InterlockedCompareExchange(&s->decision,0,0);
        if(answer==1)break;
        if(answer==2){
            int wanted=(int)s->sample_count;
            if(!coherent(s,&captured,generation,token,date,uid,api,abi,initial,0))return fail(FM08_UEFA_ANNUAL_STALE);
            if(wanted<1||wanted>8192||(sample_count&&wanted!=sample_count)
                ||s->sample_serial!=(sample_count?(long)generation:0))return fail(FM08_UEFA_ANNUAL_BAD_SAMPLE_REQUEST);
            if(!sample_count){
                for(i=0;i<wanted;++i){
                    int value=api->random(api->random_context,31);
                    if(value<0||value>30)return fail(FM08_UEFA_ANNUAL_BAD_RANDOM);
                    samples[i]=s->samples[i]=(unsigned char)value;
                }
                sample_count=wanted;
                if(s->sample_count!=wanted)return fail(FM08_UEFA_ANNUAL_BAD_SAMPLE_REQUEST);
                InterlockedExchange(&s->sample_serial,(long)generation);
            }else if(memcmp(samples,s->samples,(unsigned int)sample_count))return fail(FM08_UEFA_ANNUAL_BAD_SAMPLE_REQUEST);
            InterlockedExchange(&s->decision,0);
        }else if(answer==4){
            fm08_uefa_boundary_coefficient_request request;int j;
            if(abi!=2||!api->initialize_selected)return fail(FM08_UEFA_ANNUAL_COEFFICIENT_REFUSED);
            if(!coherent(s,&captured,generation,token,date,uid,api,abi,initial,0))return fail(FM08_UEFA_ANNUAL_STALE);
            memcpy(&request,&s->history,sizeof request);
            if(request.abi!=1||request.count<1||request.count>FM08_UEFA_COEFFICIENT_MAX_CLUBS
                ||request.bytes!=16u+(unsigned int)request.count*12u||request.season!=year)
                return fail(FM08_UEFA_ANNUAL_BAD_COEFFICIENT_REQUEST);
            for(i=0;i<request.count;++i){
                if(request.rows[i].uid<=0||request.rows[i].nation<=0
                    ||(request.rows[i].missing_at_allocation!=0&&request.rows[i].missing_at_allocation!=1))
                    return fail(FM08_UEFA_ANNUAL_BAD_COEFFICIENT_REQUEST);
                for(j=0;j<i;++j)if(request.rows[i].uid==request.rows[j].uid)
                    return fail(FM08_UEFA_ANNUAL_BAD_COEFFICIENT_REQUEST);
            }
            if(coefficient_cached){
                if(request.bytes!=coefficient_request_cache.bytes||memcmp(&request,&coefficient_request_cache,request.bytes))
                    return fail(FM08_UEFA_ANNUAL_BAD_COEFFICIENT_REQUEST);
            }else {
                if(api->initialize_selected(request.rows,request.count,year,&coefficient_response_cache,sizeof coefficient_response_cache)!=1)
                    return fail(FM08_UEFA_ANNUAL_COEFFICIENT_REFUSED);
                if(coefficient_response_cache.abi!=1||coefficient_response_cache.bytes!=sizeof coefficient_response_cache
                    ||coefficient_response_cache.season!=year||coefficient_response_cache.count!=request.count)
                    return fail(FM08_UEFA_ANNUAL_COEFFICIENT_REFUSED);
                for(i=0;i<request.count;++i)if(coefficient_response_cache.rows[i].uid!=request.rows[i].uid
                    ||coefficient_response_cache.rows[i].nation!=request.rows[i].nation)
                    return fail(FM08_UEFA_ANNUAL_COEFFICIENT_REFUSED);
                memcpy(&coefficient_request_cache,&request,request.bytes);coefficient_cached=1;
            }
            if(!coherent(s,&captured,generation,token,date,uid,api,abi,initial,0)||s->decision!=4
                ||memcmp(&request,&s->history,request.bytes))return fail(FM08_UEFA_ANNUAL_STALE);
            memcpy(&s->history,&coefficient_response_cache,sizeof coefficient_response_cache);
            s->result=0;InterlockedExchange(&s->decision,0); // complete response published LAST
        }else if(answer==5){
            fm08_uefa_score_archive_progress progress;int result;
            if(abi!=2||initial||!has_history||!api->collect_scores)return fail(FM08_UEFA_ANNUAL_BAD_SCORE_REQUEST);
            if(!coherent(s,&captured,generation,token,date,uid,api,abi,initial,0))return fail(FM08_UEFA_ANNUAL_STALE);
            if(!score_cached){
                memset(&progress,0,sizeof progress);
                result=api->collect_scores(&captured,&score_response_cache,sizeof score_response_cache,&progress);
                if(result!=1){api->log("UEFA score archive HELD: season%d result%d reason%d missingYear%d expected%d found%d index%d; no invented results\n",
                    captured.phase_season,result,progress.reason,progress.missing_year,progress.expected,progress.found,progress.missing_index);
                    return fail(FM08_UEFA_ANNUAL_SCORE_UNAVAILABLE);}
                if(score_response_cache.abi!=FM08_UEFA_SCORE_ARCHIVE_ABI||score_response_cache.bytes!=sizeof score_response_cache
                    ||score_response_cache.season!=captured.phase_season||score_response_cache.count<1
                    ||score_response_cache.count>FM08_UEFA_SCORE_ARCHIVE_MAX)return fail(FM08_UEFA_ANNUAL_SCORE_UNAVAILABLE);
                score_cached=1;
            }
            if(!coherent(s,&captured,generation,token,date,uid,api,abi,initial,0)||s->decision!=5)
                return fail(FM08_UEFA_ANNUAL_STALE);
            memcpy(&s->history,&score_response_cache,sizeof score_response_cache);
            InterlockedExchange(&s->decision,0);
        }else if(answer==6){
            int result;
            if(abi!=2||!api->apply_projection)return fail(FM08_UEFA_ANNUAL_BAD_PROJECTION_REQUEST);
            if(!coherent(s,&captured,generation,token,date,uid,api,abi,initial,0))return fail(FM08_UEFA_ANNUAL_STALE);
            result=api->apply_projection(&captured,generation);
            if(result!=1&&result!=2)return fail(FM08_UEFA_ANNUAL_PROJECTION_REFUSED);
            if(!coherent(s,&captured,generation,token,date,uid,api,abi,initial,0)||s->decision!=6)
                return fail(FM08_UEFA_ANNUAL_STALE);
            InterlockedExchange(&s->decision,0); // separate owner receipt complete BEFORE release
        }else if(answer)return fail(FM08_UEFA_ANNUAL_DENIED);
        if(polls++>=3000)return fail(FM08_UEFA_ANNUAL_TIMEOUT);
        api->yield();
    }
    memcpy(&plan,&s->plan,sizeof plan);memcpy(&history,&s->history,sizeof history);memcpy(&metadata,&s->metadata,sizeof metadata);
    holder=s->initial_cl_holder_uid;
    if(!coherent(s,&captured,generation,token,date,uid,api,abi,initial,1)||s->decision!=1)
        return fail(FM08_UEFA_ANNUAL_STALE);
    if(s->sample_count!=sample_count||s->sample_serial!=(sample_count?(long)generation:0)
        ||(sample_count&&memcmp(samples,s->samples,(unsigned int)sample_count)))return fail(FM08_UEFA_ANNUAL_BAD_SAMPLE_REQUEST);
    // Every detached input is validated BEFORE even the lifecycle-local ACK.
    if(!fresh(&plan,year)||!fm08_uefa_qualifier_metadata_valid(&plan,&metadata))return fail(FM08_UEFA_ANNUAL_BAD_PLAN);
    if(has_history?memcmp(&history,&captured.annual,sizeof history):!zero(&history,sizeof history))
        return fail(FM08_UEFA_ANNUAL_BAD_HISTORY);
    if(initial){
        fm08_uefa_qualifying_node node;int found=0,known=0;
        if(!fm08_uefa_qualifying_node_info(&plan,19,&node))return fail(FM08_UEFA_ANNUAL_BAD_PLAN);
        for(i=0;i<node.direct;++i)if(plan.direct[19][i]==holder)found=1;
        for(i=0;i<metadata.count;++i)if(metadata.clubs[i].uid==holder)known=1;
        if(!found||!known||s->initial_cl_holder_uid!=holder)return fail(FM08_UEFA_ANNUAL_BAD_PLAN);
    }
    if(has_history&&!api->acknowledge(&history,sizeof history,s->epoch,s->events))return fail(FM08_UEFA_ANNUAL_ACK_REFUSED);
    if(initial?!api->prepare_initial(&plan,&metadata,holder,api->random,api->random_context,api->log)
        :!api->prepare(&plan,&metadata,api->random,api->random_context,api->log))return fail(FM08_UEFA_ANNUAL_PREPARE_REFUSED);
    s->result=FM08_UEFA_ANNUAL_PREPARED;InterlockedExchange(&s->phase,2);
    InterlockedExchange(&s->active,0);return FM08_UEFA_ANNUAL_PREPARED;
}
int fm08_uefa_annual_boundary_begin_with_api(int uid,const fm08_uefa_runtime_full_snapshot *source,
    const fm08_uefa_annual_boundary_api *api)
{return begin_boundary(uid,source,api,0);}
int fm08_uefa_annual_boundary_begin_initial_with_api(int uid,const fm08_uefa_runtime_full_snapshot *source,
    const fm08_uefa_annual_boundary_api *api)
{return begin_boundary(uid,source,api,1);}
