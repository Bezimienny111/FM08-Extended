#include "SuperleagueActivity.h"
#include <limits.h>
#include <string.h>

static int policy_valid(const sg_activity_policy *p)
{
    int ok;sg_registration_owner *o;
    if(!p||!p->owner||!p->generation||!p->competition_uid||p->competition_uid>INT_MAX)return 0;
    o=p->owner;if(o->schema!=1)return 0;
    EnterCriticalSection(&o->lock);
    ok=o->generation==p->generation&&!memcmp(o->world,p->world,32)&&
        (o->phase==SG_OWNER_ACTIVE||(!o->enabled&&o->phase==SG_OWNER_OFF));
    LeaveCriticalSection(&o->lock);return ok;
}

int sg_activity_bind(sg_activity_policy *p,sg_registration_owner *o,
    uint32_t generation,const unsigned char world[32],uint32_t competition_uid)
{
    sg_activity_policy candidate;
    if(!p||!world)return SG_OWNER_REFUSE;
    candidate.owner=o;candidate.generation=generation;candidate.competition_uid=competition_uid;
    memcpy(candidate.world,world,32);
    if(!policy_valid(&candidate))return SG_OWNER_REFUSE;
    *p=candidate;return SG_OWNER_READY;
}

static int initializer_body(const sg_activity_policy *p,int role,const void *group,void *output,
    const sg_activity_access *a,uint32_t *native_result)
{
    sg_group_creation_state before,after;uint32_t value=0;
    if(role!=SG_GROUP_OFF){
        if(!a->read_creation||!a->set_inactive||!a->read_creation(a->context,group,&before))return SG_OWNER_REFUSE;
        if(before.count!=0||before.active>1||before.sole_competition_uid)return SG_OWNER_REFUSE;
        if(role==SG_GROUP_HOST&&before.active!=1)return SG_OWNER_REFUSE;
        if(role==SG_GROUP_OTHER&&!a->set_inactive(a->context,group))return SG_OWNER_REFUSE;
    }
    if(!a->initialize(a->context,group,output,&value))return SG_OWNER_REFUSE;
    if(role!=SG_GROUP_OFF){
        /* Original D68CB0 returns a boolean only in AL. */
        if(!(value&255)||!a->read_creation(a->context,group,&after))return SG_OWNER_REFUSE;
        if(role==SG_GROUP_HOST){
            if(after.count!=1||after.active!=1||after.sole_competition_uid!=p->competition_uid)return SG_OWNER_REFUSE;
        }else if(after.count!=0||after.active||after.sole_competition_uid)return SG_OWNER_REFUSE;
    }
    *native_result=value;return SG_OWNER_READY;
}

static void release_scope(sg_registration_owner *o,const sg_registration_ticket *ticket,int *status,int abnormal)
{
    if(o->enabled&&(abnormal||*status!=SG_OWNER_READY))sg_owner_hold(o);
    if(ticket->serial&&sg_owner_release(o,ticket)!=SG_OWNER_READY){
        sg_owner_hold(o);*status=SG_OWNER_REFUSE;
    }
}

int sg_activity_initialize(const sg_activity_policy *policy,const void *group,void *output,
    const sg_activity_access *access,uint32_t *native_result)
{
    sg_activity_policy p;sg_activity_access a;sg_registration_ticket ticket={0};
    int role,status=SG_OWNER_REFUSE;uint32_t value=0;
    if(!policy||!access||!native_result||!access->initialize)return status;
    p=*policy;a=*access;
    if(!policy_valid(&p))return status;
    role=sg_owner_enter_group(p.owner,p.generation,group,&ticket);
    if(role==SG_OWNER_REFUSE){sg_owner_hold(p.owner);return status;}
    __try {status=initializer_body(&p,role,group,output,&a,&value);}
    __finally {release_scope(p.owner,&ticket,&status,AbnormalTermination());}
    if(status==SG_OWNER_READY)*native_result=value;
    return status;
}

int sg_activity_seed(const sg_activity_policy *policy,void *native_owner,const void *group,
    const sg_activity_access *access)
{
    sg_activity_policy p;sg_activity_access a;sg_registration_ticket ticket={0};
    int role,status=SG_OWNER_REFUSE;
    if(!policy||!access||!access->seed)return status;
    p=*policy;a=*access;
    if(!policy_valid(&p))return status;
    role=sg_owner_enter_group(p.owner,p.generation,group,&ticket);
    if(role==SG_OWNER_REFUSE){sg_owner_hold(p.owner);return status;}
    __try {
        /* No continental allocation is allowed even for the superleague host. */
        status=role==SG_GROUP_OFF&&!a.seed(a.context,native_owner,group)?SG_OWNER_REFUSE:SG_OWNER_READY;
    } __finally {release_scope(p.owner,&ticket,&status,AbnormalTermination());}
    return status;
}
