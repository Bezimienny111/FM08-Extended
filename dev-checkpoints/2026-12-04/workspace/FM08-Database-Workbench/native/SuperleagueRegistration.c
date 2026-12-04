#include "SuperleagueRegistration.h"

int sg_registration_filter(const sg_registration_policy *p,uint32_t generation,
    const void *group,const void *key,void *native_callback,void **selected)
{
    uint32_t i,j,host=0,found=0;
    if(!p||!selected||p->schema!=1||p->enabled>1)return SG_REGISTRATION_REFUSE;
    if(!p->enabled){*selected=native_callback;return SG_REGISTRATION_ORIGINAL;}
    if(!p->registration_key)return SG_REGISTRATION_REFUSE;
    if(key!=p->registration_key){*selected=native_callback;return SG_REGISTRATION_ORIGINAL;}
    if(!generation||p->generation!=generation||!group||!p->host_rule_group||!p->groups||!p->count||p->count>512)
        return SG_REGISTRATION_REFUSE;
    for(i=0;i<p->count;++i){
        if(!p->groups[i])return SG_REGISTRATION_REFUSE;
        for(j=0;j<i;++j)if(p->groups[i]==p->groups[j])return SG_REGISTRATION_REFUSE;
        host+=(p->groups[i]==p->host_rule_group);
        found+=(p->groups[i]==group);
    }
    if(host!=1||found!=1)return SG_REGISTRATION_REFUSE;
    *selected=group==p->host_rule_group?native_callback:0;
    return group==p->host_rule_group?SG_REGISTRATION_ORIGINAL:SG_REGISTRATION_SUPPRESSED;
}
