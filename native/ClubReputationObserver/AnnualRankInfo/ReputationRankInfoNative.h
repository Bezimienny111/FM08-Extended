#pragma once
#include "ReputationRankInfoRuntime.h"
#include "ReputationRankInfoDispatch.h"
#include "Fm08UefaPrivateLoad.h"

/* Fixed startup bindings in production; explicit owned storage in checks.
 * snapshot is called ONLY by Binding under its already acquired owner lease. */
typedef struct {
    fm08_reputation_rankinfo_owner *owner;
    const fm08_reputation_rankinfo_control_state *control;
    const fm08_uefa_private_modern_load_state *load;
    const unsigned int *token;
    const unsigned char *const *root;
    void *database;
    void *(__fastcall *lookup)(void *,void *,int);
    int (__cdecl *world_mode)(void);
} fm08_reputation_rankinfo_native_context;
int __cdecl fm08_reputation_rankinfo_native_frame(void *,fm08_reputation_rankinfo_gate_frame *);
int __cdecl fm08_reputation_rankinfo_native_snapshot(void *,int,fm08_uefa_picker_binding_snapshot *);
/* Caller supplies the existing native hold transport and original YEAR
 * trampoline, before any startup branches have been installed. */
int __cdecl fm08_reputation_rankinfo_native_prepare(fm08_rep_call_year,void (__cdecl *)(int,int));
