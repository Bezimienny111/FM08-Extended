#include "DecisionCollector.h"
#include <string.h>
#include <limits.h>

void fm08_ai_initialize(fm08_ai_collector *s, uint32_t generation)
{
    memset(s,0,sizeof(*s));s->abi=FM08_AI_ABI;s->bytes=sizeof(*s);
    s->generation=generation;s->enabled=1;
}
static int valid(fm08_ai_collector *s,uint32_t kind,const fm08_ai_context *c)
{
    return s && c && s->abi==FM08_AI_ABI && s->bytes==sizeof(*s) && s->enabled
        && (kind==FM08_AI_SCREEN || kind==FM08_AI_PENDING)
        && c->generation==s->generation && c->generation && c->thread
        && c->verified_uids==1 && c->person_uid && c->club_uid
        && c->person_uid<=INT_MAX && c->club_uid<=INT_MAX
        && c->person_pointer && c->context_pointer;
}
static void append(fm08_ai_collector *s,uint32_t id,uint32_t kind,
    uint32_t stage,const fm08_ai_context *c,uint32_t result)
{
    fm08_ai_event *e=&s->events[s->count%FM08_AI_EVENTS];
    e->sequence=s->count+1;e->attempt=id;e->kind=kind;e->stage=stage;
    e->raw_result=result;e->context=*c;
    if(s->count>=FM08_AI_EVENTS)InterlockedIncrement(&s->overwritten);
    ++s->count;
}
uint32_t fm08_ai_begin(fm08_ai_collector *s,uint32_t kind,const fm08_ai_context *c)
{
    uint32_t n,id=0;
    if(!valid(s,kind,c)){if(s)InterlockedIncrement(&s->invalid);return 0;}
    if(InterlockedCompareExchange(&s->lock,1,0)){InterlockedIncrement(&s->busy_drops);return 0;}
    if(s->next_attempt==UINT_MAX || s->count==UINT_MAX){InterlockedIncrement(&s->exhausted);goto done;}
    for(n=0;n<FM08_AI_ATTEMPTS;++n)if(!s->active[n].id)break;
    if(n==FM08_AI_ATTEMPTS){InterlockedIncrement(&s->exhausted);goto done;}
    id=++s->next_attempt;s->active[n].id=id;s->active[n].kind=kind;s->active[n].context=*c;
    append(s,id,kind,FM08_AI_BEGIN,c,0);
done:InterlockedExchange(&s->lock,0);return id;
}
int fm08_ai_return(fm08_ai_collector *s,uint32_t id,uint32_t kind,
    const fm08_ai_context *c,uint32_t result)
{
    uint32_t n;int accepted=0;
    if(!id || !valid(s,kind,c)){if(s)InterlockedIncrement(&s->invalid);return 0;}
    if(InterlockedCompareExchange(&s->lock,1,0)){InterlockedIncrement(&s->busy_drops);return 0;}
    for(n=0;n<FM08_AI_ATTEMPTS;++n)if(s->active[n].id==id)break;
    if(n==FM08_AI_ATTEMPTS || s->active[n].kind!=kind
        || memcmp(&s->active[n].context,c,sizeof(*c))){InterlockedIncrement(&s->invalid);goto done;}
    if(s->count==UINT_MAX){InterlockedIncrement(&s->exhausted);goto done;}
    append(s,id,kind,FM08_AI_RETURN,c,result);s->active[n].id=0;accepted=1;
done:InterlockedExchange(&s->lock,0);return accepted;
}
