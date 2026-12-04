#pragma once
#include "Fm08UefaRuntime.h"
#include "Fm08UefaCoefficientProjection.h"
enum {FM08_UEFA_COEFFICIENT_OWNER_ABI=1,FM08_UEFA_COEFFICIENT_OWNER_REQUEST_BYTES=692528,
    FM08_UEFA_COEFFICIENT_OWNER_CONTROL_BYTES=692632,
    UEFA_COEFFICIENT_OWNER_DISABLED=0,UEFA_COEFFICIENT_OWNER_APPLIED=1,UEFA_COEFFICIENT_OWNER_CACHED=2,
    UEFA_COEFFICIENT_OWNER_BAD_API=-1,UEFA_COEFFICIENT_OWNER_BAD_CONTROL=-2,
    UEFA_COEFFICIENT_OWNER_BAD_REQUEST=-3,UEFA_COEFFICIENT_OWNER_STALE=-4,
    UEFA_COEFFICIENT_OWNER_CHANGED=-5,UEFA_COEFFICIENT_OWNER_PROJECT_REFUSED=-6,
    UEFA_COEFFICIENT_OWNER_READBACK=-7,UEFA_COEFFICIENT_OWNER_BUSY=-8,
    UEFA_COEFFICIENT_OWNER_MEMORY=-9};
typedef struct {
    unsigned int abi,bytes,mode;int season;
    unsigned int epoch,owner_token,operation_id_low,operation_id_high,generation,command_serial;
    int club_count,nation_count;
    fm08_uefa_projection_club clubs[8192];
    fm08_uefa_projection_nation nations[64];
} fm08_uefa_coefficient_owner_request;
typedef struct {
    unsigned int abi,bytes;volatile long enabled,active,phase;
    unsigned int generation;int result,reason,failed_uid,writes,rollbacks;unsigned int reserved[5];
    fm08_uefa_coefficient_owner_request request;
    fm08_uefa_projection_receipt receipt;
} fm08_uefa_coefficient_owner_state;
typedef struct {
    unsigned int abi;void *context;
    fm08_uefa_projection_api projection; // trusted DB/TEAM/CLUB/NATION lookups, no guessed bindings
    const void *(__cdecl *canonical_seed)(void *);
    unsigned int (__cdecl *token)(void *);
    int (__cdecl *export_full)(void *,fm08_uefa_runtime_full_snapshot *,unsigned int);
    // Must exclude ALL source readers/writers/reset/free for the complete call.
    // This callback attests the actual annual owner gate, not a saved boolean.
    int (__cdecl *held)(void *,const fm08_uefa_runtime_full_snapshot *,unsigned int,unsigned int);
    void (__cdecl *log)(void *,int,int);
    void (__cdecl *hold)(void *,int,int); //production nonreturning, owned mocks may return
    int (__cdecl *next_rollover_year)(void *); //required by lifecycle mode2 readiness
} fm08_uefa_coefficient_owner_api;
extern fm08_uefa_coefficient_owner_state fm08_uefa_coefficient_owner_control;
// Native server at held annual decision6 only. Caller publishes whole request
// before invoking. Source Full is exact immutable annual capture throughout.
// Command serial strictly increases; exact retained same-command retry is cached.
// Failures sticky; new epoch/token/adoption is explicitly unsupported, no reset API.
int __cdecl fm08_uefa_coefficient_owner_process(const fm08_uefa_runtime_full_snapshot *,unsigned int,
    const fm08_uefa_coefficient_owner_api *);
// Readonly native AFTER proof plus CURRENT epoch/token/phase season/canonicalseed.
// No permanent whole-event equality: sporting/financial progress may follow.
// mode is projection1(initial)/2(closed), not native E20's1/0. Output untouched
// unless1; returns0 absent/unready,-1 invalid/sticky. Never applies projection.
int __cdecl fm08_uefa_coefficient_owner_get_retained(unsigned int,const fm08_uefa_coefficient_owner_api *,
    fm08_uefa_projection_receipt *,unsigned int);
// Explicit KNOWN_NATIVE_LIFECYCLE_EQUIVALENT, not byte-exact original AFTER.
// Mode2 eligible ONLY for saved season==trusted next_rollover_year-1.
int __cdecl fm08_uefa_coefficient_owner_get_retained_lifecycle(unsigned int,const fm08_uefa_coefficient_owner_api *,
    fm08_uefa_projection_receipt *,unsigned int);
typedef struct fm08_uefa_coefficient_load_api {
    unsigned int abi,load_generation,epoch,owner_token,date;
    int next_rollover_year;
    const fm08_uefa_runtime_full_snapshot *source;void *context;
    fm08_uefa_projection_api projection;
    const void *(__cdecl *canonical_seed)(void *);
    int (__cdecl *export_full)(void *,fm08_uefa_runtime_full_snapshot *,unsigned int);
    // Root MUST attest actual WorldLoad ABI4 phase7/active1/load thread,
    // matched hash-paired companion/frozen policy, generation/epoch/token/date,
    // complete current Full and actual next rollover year. Not a base boolean.
    int (__cdecl *attest)(void *,const struct fm08_uefa_coefficient_load_api *);
    void (__cdecl *log)(void *,int,int),(__cdecl *hold)(void *,int,int);
} fm08_uefa_coefficient_load_api;
// Owner control ABI2 REQUIRED, SAME692632 bytes, explicit enabled1. May clear
// nonterminal old-world state ONLY under matched-load attestation. No terminal reset.
int __cdecl fm08_uefa_coefficient_owner_begin_matched_load(const fm08_uefa_coefficient_load_api *);
// Phase7 service, never annual decision6. mode1: typed cache20 apply with valid
// loaded partial Full flags0/2/3/4/6/7. mode2: request+40 are immutable SAVED input;
// readonly lifecycle adoption, operational epoch-only clone; output40 is rebound.
// Key(load_generation,mode,operationID), exact repeats cached; output echo may
// remain in receipt slot on a known repeat. Native never pushes history here.
// Managed publishes phase1/active0 LAST after whole request/input40; native
// publishes phase2/result1or2/active0 last. begin publishes phase0 ready.
int __cdecl fm08_uefa_coefficient_owner_process_matched_load(const fm08_uefa_coefficient_load_api *);
