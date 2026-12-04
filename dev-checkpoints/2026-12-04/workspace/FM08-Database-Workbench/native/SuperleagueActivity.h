#ifndef FM08_WORKBENCH_SUPERLEAGUE_ACTIVITY_H
#define FM08_WORKBENCH_SUPERLEAGUE_ACTIVITY_H
#include "SuperleagueRegistrationOwner.h"

/* Bind once to a reviewed source COMP and current world. Never serialize pointers. */
typedef struct sg_activity_policy {
    sg_registration_owner *owner;
    uint32_t generation,competition_uid;
    unsigned char world[32];
} sg_activity_policy;

typedef struct sg_group_creation_state {
    int32_t count;
    uint32_t active,sole_competition_uid;
} sg_group_creation_state;

typedef struct sg_activity_access {
    void *context;
    int (*read_creation)(void *context,const void *group,sg_group_creation_state *state);
    int (*set_inactive)(void *context,const void *group);
    int (*initialize)(void *context,const void *group,void *output,uint32_t *native_result);
    int (*seed)(void *context,void *native_owner,const void *group);
} sg_activity_access;

int sg_activity_bind(sg_activity_policy *policy,sg_registration_owner *owner,
    uint32_t generation,const unsigned char world[32],uint32_t reviewed_competition_uid);

/* NEW empty-group initialization only, not archive restore or annual reset.
   Accessors must be compiled/pinned native adapters; no untrusted callback wire format.
   REFUSE requires the outer native hold/abort transport. No rollback/deletion is invented. */
int sg_activity_initialize(const sg_activity_policy *policy,const void *group,void *output,
    const sg_activity_access *access,uint32_t *native_result);
int sg_activity_seed(const sg_activity_policy *policy,void *native_owner,const void *group,
    const sg_activity_access *access);
#endif
