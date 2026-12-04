#ifndef FM08_DOMESTIC_PERMIT_RESOLVER_H
#define FM08_DOMESTIC_PERMIT_RESOLVER_H
#include "DomesticPermitPolicy.h"
#include <windows.h>

typedef const void *(__fastcall *fm08_permit_lookup)(void *,void *,int);
typedef struct fm08_domestic_permit_binding {
    void *database;
    fm08_permit_lookup person_by_index,team_by_uid,club_by_uid,nation_by_uid;
    const uint32_t *packed_date,*generation;
    const unsigned char *world_ready;
    const void *transfer_manager;
    int (__cdecl *enter)(void);
    void (__cdecl *leave)(void);
} fm08_domestic_permit_binding;

/* entry_stack is the ORIGINAL D58470 entry ESP, before wrapper pushes.
 * pending_esi and rules_ecx are the ORIGINAL incoming ESI/ECX.
 * This resolves only the exact902340 callsite and never installs a hook.
 * Return0: unresolved/native fallback; return1: typed view, then call policy.
 * Does not grant permits, mutate game data, allocate or invoke virtual methods.
 * Lookup callbacks must be pinned read-only canonical registry lookups. */
int fm08_domestic_permit_resolve(const fm08_domestic_permit_binding *binding,
    const void *pending_esi,const void *entry_stack,const void *rules_ecx,
    fm08_domestic_permit_view *out);
#endif
