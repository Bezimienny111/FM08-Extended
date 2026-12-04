#ifndef FM08_WORKBENCH_SUPERLEAGUE_REGISTRATION_H
#define FM08_WORKBENCH_SUPERLEAGUE_REGISTRATION_H
#include <stdint.h>

enum { SG_REGISTRATION_REFUSE=-1, SG_REGISTRATION_ORIGINAL=0, SG_REGISTRATION_SUPPRESSED=1 };
typedef struct sg_registration_policy {
    uint32_t schema,enabled,generation,count;
    const void *registration_key,*host_rule_group;
    const void *const *groups;
} sg_registration_policy;

/* Caller supplies an immutable, current-world group map; no native pointer is dereferenced here.
   This filters registration only. It is not a competition creation/reset/load suppression owner. */
int sg_registration_filter(const sg_registration_policy *policy,uint32_t current_generation,
    const void *group,const void *key,void *native_callback,void **selected_callback);
#endif
