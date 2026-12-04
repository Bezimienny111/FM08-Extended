#pragma once
#include "ReputationRankInfoOwner.h"
#include "Fm08UefaPickerBinding.h"

typedef struct {
    unsigned int abi;void *context;
    fm08_reputation_rankinfo_owner *owner;
    /* No receiver access: 1 modern,0 stock,-1 held/invalid modern world. */
    int (__cdecl *mode)(void *);
    /* Same canonical current/already-loaded archive snapshot as PickerNative.
     * Called only under an owner read lease; must not materialize an archive. */
    int (__cdecl *snapshot)(void *,int,fm08_uefa_picker_binding_snapshot *);
} fm08_reputation_rankinfo_binding;

int __cdecl fm08_reputation_rankinfo_binding_acquire(void *,const void *,fm08_reputation_rankinfo_lease *);
int __cdecl fm08_reputation_rankinfo_binding_check(void *,const fm08_reputation_rankinfo_lease *);
void __cdecl fm08_reputation_rankinfo_binding_release(void *,unsigned __int64);
