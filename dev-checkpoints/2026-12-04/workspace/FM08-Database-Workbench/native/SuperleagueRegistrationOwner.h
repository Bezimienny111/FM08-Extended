#ifndef FM08_WORKBENCH_SUPERLEAGUE_REGISTRATION_OWNER_H
#define FM08_WORKBENCH_SUPERLEAGUE_REGISTRATION_OWNER_H
#include <windows.h>
#include "SuperleagueRegistration.h"

enum { SG_OWNER_REFUSE=-1,SG_OWNER_READY=0,SG_OWNER_DRAINING=1 };
enum { SG_OWNER_HELD=0,SG_OWNER_PREPARING=1,SG_OWNER_ACTIVE=2,SG_OWNER_OFF=3,SG_OWNER_RETIRING=4 };
enum { SG_GROUP_OFF=0,SG_GROUP_HOST=1,SG_GROUP_OTHER=2 };
#define SG_OWNER_GROUPS 127
#define SG_OWNER_LEASES 64

typedef struct sg_registration_ticket {
    const void *owner;
    uint32_t generation,slot,serial;
    void *callback;
} sg_registration_ticket;

typedef struct sg_registration_owner {
    CRITICAL_SECTION lock;
    uint32_t schema,enabled,phase,generation,count,leases,serial;
    unsigned char world[32],pending_world[32];
    const void *registration_key,*host_rule_group,*groups[SG_OWNER_GROUPS];
    uint32_t tickets[SG_OWNER_LEASES];
} sg_registration_owner;

/* Initialize once on zeroed caller-owned storage, before publishing it to threads.
   No FM memory is read. The caller must honor DRAINING before destroying its world. */
int sg_owner_initialize(sg_registration_owner *owner,uint32_t enabled,const void *registration_key);
int sg_owner_begin_world(sg_registration_owner *owner,const unsigned char world[32],uint32_t *generation);
int sg_owner_publish(sg_registration_owner *owner,uint32_t generation,const unsigned char world[32],
    const void *const *groups,uint32_t count,const void *host_rule_group);
int sg_owner_acquire(sg_registration_owner *owner,uint32_t generation,const void *group,
    const void *key,void *original_callback,sg_registration_ticket *ticket);
/* A scoped initializer/seeding adapter holds this lease through its entire call.
   This only classifies lifetime/identity; it never changes native group fields. */
int sg_owner_enter_group(sg_registration_owner *owner,uint32_t generation,const void *group,
    sg_registration_ticket *ticket);
int sg_owner_release(sg_registration_owner *owner,const sg_registration_ticket *ticket);
void sg_owner_hold(sg_registration_owner *owner);
#endif
