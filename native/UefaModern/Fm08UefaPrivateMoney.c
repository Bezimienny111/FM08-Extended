#include "Fm08UefaPrivateMoney.h"
#include <windows.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef char money_size[sizeof(fm08_uefa_private_money_control)==FM08_UEFA_MONEY_BYTES?1:-1];
typedef char money_source176[offsetof(fm08_uefa_private_money_control,source)==176?1:-1];
typedef char money_rows64548[offsetof(fm08_uefa_private_money_control,rows)==64548?1:-1];
typedef char money_scores80932[offsetof(fm08_uefa_private_money_control,scores)==80932?1:-1];
fm08_uefa_private_money_control fm08_uefa_private_money={1,FM08_UEFA_MONEY_BYTES,0};
typedef struct {
    const fm08_uefa_private_money_api *api;
    unsigned int epoch,token,date,generation,serial,events,financial_events,credits,thread;
    int season,kind,cup,count,result,committing;
    unsigned char policy[32],facts[32];
    fm08_uefa_runtime_full_snapshot source;
    fm08_uefa_award2 converted[512];
} held_money;
static held_money *held;
static int nonzero(const unsigned char *p){int i;for(i=0;i<32;++i)if(p[i])return 1;return 0;}
static int valid(held_money *h)
{
    const fm08_uefa_private_money_control *s=&fm08_uefa_private_money;
    return h&&held==h&&s->abi==1&&s->bytes==FM08_UEFA_MONEY_BYTES&&s->enabled==1&&s->active==1
        &&s->generation==h->generation&&s->epoch==h->epoch&&s->world_token==h->token&&s->date==h->date
        &&s->events==h->events&&s->season==h->season&&s->reserved==0&&s->command_serial==h->serial
        &&s->financial_events==h->financial_events&&s->credits==h->credits&&s->result==h->result
        &&!memcmp(s->policy,h->policy,32)&&!memcmp(&s->source,&h->source,sizeof h->source)
        &&h->thread==GetCurrentThreadId()&&h->api->ready(h->api->context,h->epoch,h->token,h->date);
}
static int fail(int reason)
{fm08_uefa_private_money.result=reason;InterlockedExchange(&fm08_uefa_private_money.phase,reason);return 0;}
static int wait(held_money *h,int phase)
{
    unsigned int polls=0;
    while(!fm08_uefa_private_money.decision&&polls++<3000){
        if(!valid(h)||fm08_uefa_private_money.phase!=phase)return 0;h->api->yield(h->api->context);
    }
    return valid(h)&&fm08_uefa_private_money.phase==phase?fm08_uefa_private_money.decision:0;
}
static int capture(held_money *h,int phase,const fm08_uefa_financial_delta *delta,int result)
{
    fm08_uefa_private_money_control *s=&fm08_uefa_private_money;
    if(!h->api->capture(h->api->context,h->epoch,&h->source,sizeof h->source)
       ||!fm08_uefa_full_envelope_validate(&h->source,h->epoch))return 0;
    h->events=h->source.event_sequence;h->season=h->source.phase_season;
    h->financial_events=delta?(unsigned int)delta->events:0;h->credits=delta?(unsigned int)delta->credits:0;h->result=result;
    s->events=h->events;s->season=h->season;s->financial_events=h->financial_events;s->credits=h->credits;s->result=result;
    memcpy(&s->source,&h->source,sizeof h->source);InterlockedExchange(&s->decision,0);InterlockedExchange(&s->phase,phase);return 1;
}
static int next_command(held_money *h)
{
    fm08_uefa_private_money_control *s=&fm08_uefa_private_money;
    if(h->serial==UINT_MAX)return 0;++h->serial;s->command_serial=h->serial;
    s->kind=s->cup=s->count=0;memset(s->facts,0,32);memset(s->retention_ack,0,32);memset(s->rows,0,sizeof s->rows);
    InterlockedExchange(&s->decision,0);InterlockedExchange(&s->phase,1);return 1;
}
int __cdecl fm08_uefa_private_money_facts_retained(void *context,unsigned int epoch,int season,int kind,int cup,
    const unsigned char policy[32],const unsigned char facts[32],const fm08_uefa_award2 *rows,int count)
{
    held_money *h=held;const fm08_uefa_private_money_control *s=&fm08_uefa_private_money;(void)context;
    return h&&h->committing&&valid(h)&&s->phase==2&&s->decision==3&&epoch==h->epoch&&season==h->season
        &&kind==h->kind&&cup==h->cup&&count==h->count&&rows&&nonzero(s->retention_ack)
        &&s->kind==kind&&s->cup==cup&&s->count==count&&!memcmp(policy,h->policy,32)&&!memcmp(facts,h->facts,32)
        &&!memcmp(s->facts,h->facts,32)&&!memcmp(rows,h->converted,(size_t)count*sizeof *rows)
        &&!memcmp(s->rows,h->converted,(size_t)count*sizeof *rows);
}
int fm08_uefa_private_money_run_with_api(unsigned int epoch,unsigned int token,unsigned int date,
    const unsigned char policy[32],const fm08_uefa_private_money_api *api)
{
    fm08_uefa_private_money_control *s=&fm08_uefa_private_money;held_money *h;fm08_uefa_financial_delta delta;
    fm08_uefa_score_archive_progress progress;fm08_uefa_award2 *eur=NULL;int command,answer,result=0;
    if(!api||!api->ready||!api->begin||!api->capture||!api->propose||!api->commit||!api->cancel
       ||!api->pay||!api->retain||!api->scores||!api->yield||!policy||!nonzero(policy)||!epoch
       ||s->abi!=1||s->bytes!=FM08_UEFA_MONEY_BYTES||s->enabled!=1||s->generation==UINT_MAX||held)return 0;
    if(!api->ready(api->context,epoch,token,date)||InterlockedCompareExchange(&s->active,1,0))return 0;
    h=calloc(1,sizeof *h);eur=malloc(sizeof s->rows);
    if(!h||!eur){free(h);free(eur);return fail(-301);}
    held=h;h->api=api;h->epoch=epoch;h->token=token;h->date=date;h->generation=++s->generation;
    h->thread=GetCurrentThreadId();memcpy(h->policy,policy,32);
    s->epoch=epoch;s->world_token=token;s->date=date;s->reserved=0;s->command_serial=h->serial=1;
    memcpy(s->policy,policy,32);s->kind=s->cup=s->count=0;memset(s->facts,0,32);memset(s->retention_ack,0,32);
    memset(s->rows,0,sizeof s->rows);memset(&s->scores,0,sizeof s->scores);
    if(!api->begin(api->context,epoch,&delta)||!capture(h,1,&delta,1)){fail(-302);goto done;}
    for(;;){
        command=wait(h,1);
        if(command==1){
            if(!api->retain(api->context,epoch)){fail(-303);goto done;}
            InterlockedExchange(&s->decision,0);InterlockedExchange(&s->phase,5);InterlockedExchange(&s->active,0);result=1;goto done;
        }
        if(command==6){
            h->kind=s->kind;h->cup=s->cup;h->count=s->count;
            if(h->kind!=3||h->cup<0||h->cup>2||h->count!=0){fail(-304);goto done;}
            memset(&progress,0,sizeof progress);
            if(api->scores(api->context,&h->source,h->cup,&s->scores,sizeof s->scores,&progress)!=1
               ||s->scores.abi!=1||s->scores.bytes!=sizeof s->scores||s->scores.season!=h->season
               ||s->scores.count<0||s->scores.count>FM08_UEFA_SCORE_ARCHIVE_MAX){fail(-304);goto done;}
            InterlockedExchange(&s->decision,0);InterlockedExchange(&s->phase,4);
            if(wait(h,4)!=7||!next_command(h)){fail(-305);goto done;}continue;
        }
        if(command!=2&&command!=5){fail(-306);goto done;}
        h->kind=s->kind;h->cup=s->cup;h->count=s->count;
        if((h->kind==4?h->cup!=-1:h->kind<1||h->kind>3||h->cup<0||h->cup>2)){fail(-307);goto done;}
        if(command==2){
            if(h->count<1||h->count>512||!nonzero(s->facts)){fail(-308);goto done;}
            memcpy(h->facts,s->facts,32);memcpy(eur,s->rows,(size_t)h->count*sizeof *eur);
            if(!api->propose(api->context,epoch,h->kind,h->cup,h->facts,eur,h->count,h->converted,512)){fail(-309);goto done;}
            memcpy(s->rows,h->converted,(size_t)h->count*sizeof *eur);memset(s->retention_ack,0,32);
            InterlockedExchange(&s->decision,0);InterlockedExchange(&s->phase,2);answer=wait(h,2);
            if(answer!=3){api->cancel(api->context,epoch,h->facts);fail(-310);goto done;}
            // The actual owner invokes facts_retained while committing. Copy
            // guards ensure host changes cannot substitute another quote group.
            h->committing=1;answer=api->commit(api->context,epoch,h->kind,h->cup,h->facts,h->converted,h->count,&delta);h->committing=0;
            if(!answer){api->cancel(api->context,epoch,h->facts);fail(-311);goto done;}
            answer=1;
        }else{
            if(h->count!=0){fail(-312);goto done;}
            answer=api->pay(api->context,epoch,h->kind,h->cup,&delta);
        }
        // Even failed partial native payment MUST publish its returned credits
        // before holding. No retry of already-paid rows and no hidden rollback.
        if(!capture(h,3,&delta,answer)){fail(-313);goto done;}
        if(wait(h,3)!=4||!api->retain(api->context,epoch)){fail(-314);goto done;}
        if(!answer){fail(-315);goto done;}
        if(!next_command(h)){fail(-316);goto done;}
    }
done:
    held=NULL;free(eur);free(h);return result;
}
