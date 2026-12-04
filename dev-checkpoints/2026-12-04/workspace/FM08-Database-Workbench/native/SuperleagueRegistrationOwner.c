#include "SuperleagueRegistrationOwner.h"
#include <limits.h>
#include <string.h>

static int world_valid(const unsigned char *world)
{
    unsigned i,value=0;
    if(!world)return 0;
    for(i=0;i<32;++i)value|=world[i];
    return value!=0;
}

int sg_owner_initialize(sg_registration_owner *o,uint32_t enabled,const void *key)
{
    if(!o||o->schema||enabled>1||(enabled&&!key))return SG_OWNER_REFUSE;
    if(!InitializeCriticalSectionAndSpinCount(&o->lock,0))return SG_OWNER_REFUSE;
    o->enabled=enabled;o->registration_key=key;
    o->phase=enabled?SG_OWNER_HELD:SG_OWNER_OFF;o->schema=1;
    return SG_OWNER_READY;
}

int sg_owner_begin_world(sg_registration_owner *o,const unsigned char world[32],uint32_t *generation)
{
    int result=SG_OWNER_REFUSE;uint32_t i;
    if(!o||o->schema!=1||!generation||!world_valid(world))return result;
    EnterCriticalSection(&o->lock);
    if(o->phase==SG_OWNER_RETIRING){
        if(memcmp(o->pending_world,world,32))goto done;
    }else{
        memcpy(o->pending_world,world,32);o->phase=SG_OWNER_RETIRING;
    }
    if(o->leases){result=SG_OWNER_DRAINING;goto done;}
    if(o->generation==UINT_MAX){o->phase=SG_OWNER_HELD;goto done;}
    ++o->generation;memcpy(o->world,o->pending_world,32);
    memset(o->pending_world,0,32);for(i=0;i<SG_OWNER_GROUPS;++i)o->groups[i]=0;
    memset(o->tickets,0,sizeof(o->tickets));o->count=0;o->serial=0;o->host_rule_group=0;
    o->phase=o->enabled?SG_OWNER_PREPARING:SG_OWNER_OFF;
    *generation=o->generation;result=SG_OWNER_READY;
done:
    LeaveCriticalSection(&o->lock);return result;
}

int sg_owner_publish(sg_registration_owner *o,uint32_t generation,const unsigned char world[32],
    const void *const *groups,uint32_t count,const void *host)
{
    uint32_t i,j,host_count=0;int result=SG_OWNER_REFUSE;const void *captured[SG_OWNER_GROUPS];
    if(!o||o->schema!=1||!world_valid(world))return result;
    EnterCriticalSection(&o->lock);
    if(!o->enabled||o->phase!=SG_OWNER_PREPARING||!generation||generation!=o->generation||
       memcmp(o->world,world,32)||o->leases)goto done;
    if(!groups||!count||count>SG_OWNER_GROUPS||!host)goto held;
    for(i=0;i<count;++i)captured[i]=groups[i];
    for(i=0;i<count;++i){
        if(!captured[i])goto held;
        for(j=0;j<i;++j)if(captured[i]==captured[j])goto held;
        host_count+=(captured[i]==host);
    }
    if(host_count!=1)goto held;
    for(i=0;i<count;++i)o->groups[i]=captured[i];
    o->count=count;o->host_rule_group=host;
    o->phase=SG_OWNER_ACTIVE;result=SG_OWNER_READY;goto done;
held:
    o->phase=SG_OWNER_HELD;
done:
    LeaveCriticalSection(&o->lock);return result;
}

/* Called only while the owner lock is held. */
static int lease_ticket(sg_registration_owner *o,sg_registration_ticket *value)
{
    uint32_t slot;
    if(o->serial==UINT_MAX)return SG_OWNER_REFUSE;
    for(slot=0;slot<SG_OWNER_LEASES&&o->tickets[slot];++slot){}
    if(slot==SG_OWNER_LEASES)return SG_OWNER_REFUSE;
    o->tickets[slot]=++o->serial;++o->leases;
    value->owner=o;value->generation=o->generation;value->slot=slot;value->serial=o->serial;
    return SG_OWNER_READY;
}

int sg_owner_acquire(sg_registration_owner *o,uint32_t generation,const void *group,
    const void *key,void *original,sg_registration_ticket *ticket)
{
    int result=SG_REGISTRATION_REFUSE;void *selected=0;
    sg_registration_policy policy;sg_registration_ticket value={0};
    if(!o||o->schema!=1||!ticket)return result;
    EnterCriticalSection(&o->lock);
    /* This owner scopes registration only; unrelated setup/transfer keys stay native. */
    if(!o->enabled||key!=o->registration_key){value.callback=original;*ticket=value;result=SG_REGISTRATION_ORIGINAL;goto done;}
    if(o->phase!=SG_OWNER_ACTIVE)goto done;
    policy.schema=1;policy.enabled=1;policy.generation=o->generation;policy.count=o->count;
    policy.registration_key=o->registration_key;policy.host_rule_group=o->host_rule_group;policy.groups=o->groups;
    result=sg_registration_filter(&policy,generation,group,key,original,&selected);
    if(result==SG_REGISTRATION_REFUSE)goto done;
    if(result==SG_REGISTRATION_ORIGINAL&&selected){
        if(lease_ticket(o,&value)!=SG_OWNER_READY){result=SG_REGISTRATION_REFUSE;goto done;}
    }
    value.callback=selected;*ticket=value;
done:
    LeaveCriticalSection(&o->lock);return result;
}

int sg_owner_enter_group(sg_registration_owner *o,uint32_t generation,const void *group,
    sg_registration_ticket *ticket)
{
    uint32_t i;int result=SG_OWNER_REFUSE;sg_registration_ticket value={0};
    if(!o||o->schema!=1||!ticket)return result;
    EnterCriticalSection(&o->lock);
    if(!o->enabled){*ticket=value;result=SG_GROUP_OFF;goto done;}
    if(o->phase!=SG_OWNER_ACTIVE||!generation||generation!=o->generation||!group)goto done;
    for(i=0;i<o->count;++i)if(o->groups[i]==group)break;
    if(i==o->count)goto done;
    if(lease_ticket(o,&value)!=SG_OWNER_READY)goto done;
    *ticket=value;result=group==o->host_rule_group?SG_GROUP_HOST:SG_GROUP_OTHER;
done:
    LeaveCriticalSection(&o->lock);return result;
}

int sg_owner_release(sg_registration_owner *o,const sg_registration_ticket *ticket)
{
    int result=SG_OWNER_REFUSE;
    if(!o||o->schema!=1||!ticket)return result;
    EnterCriticalSection(&o->lock);
    if(ticket->owner!=o||ticket->generation!=o->generation||ticket->slot>=SG_OWNER_LEASES||!ticket->serial||
       o->tickets[ticket->slot]!=ticket->serial||!o->leases)goto done;
    o->tickets[ticket->slot]=0;--o->leases;result=SG_OWNER_READY;
done:
    LeaveCriticalSection(&o->lock);return result;
}

void sg_owner_hold(sg_registration_owner *o)
{
    if(!o||o->schema!=1)return;
    EnterCriticalSection(&o->lock);o->phase=SG_OWNER_HELD;LeaveCriticalSection(&o->lock);
}
