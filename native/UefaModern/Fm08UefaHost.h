#pragma once

// The verified FM08 constructor/Add ABI already used by the Polish R8 pilot.
// Function pointers allow an owned x86 runner to test the actual call sequence
// without loading FM. Production bindings must be verified against the pinned
// executable before these entry points are called. No hooks install themselves.
typedef void *(__cdecl *uefa_pool_alloc)(int size);
typedef void (__cdecl *uefa_pool_free)(void *object, int size);
typedef void *(__fastcall *uefa_comp_ctor)(void *object, void *unused, int uid, int kind, int level);
typedef void *(__fastcall *uefa_team_lookup)(void *database, void *unused, int uid);
typedef void (__fastcall *uefa_array_add)(void *array, void *unused, void *element_address);
typedef void (__fastcall *uefa_object_destroy)(void *object, void *unused, int flags);

typedef struct {
    unsigned int abi;
    uefa_pool_alloc allocate;
    uefa_pool_free release_unconstructed;
    uefa_comp_ctor construct;
    void **base_vtable;
} fm08_uefa_factory_api;

typedef struct {
    int status, before_count, after_count;
    void *objects[4]; // CL, EL, inert Intertoto, Conference
} fm08_uefa_factory_result;

enum {
    UEFA_FACTORY_OK = 1, UEFA_FACTORY_ALREADY_GENERIC = 2,
    UEFA_FACTORY_BAD_INPUT = -1, UEFA_FACTORY_BAD_GROUP = -2,
    UEFA_FACTORY_ALLOCATION_FAILED = -3, UEFA_FACTORY_CONSTRUCTION_FAILED = -4,
    UEFA_FACTORY_APPEND_REFUSED = -5, UEFA_FACTORY_APPEND_INCONSISTENT = -6
};

// New-career/setup boundary ONLY: refuses stock objects which already have
// stages. No existing-career conversion. Super Cup and extra setup entries stay.
int __cdecl fm08_uefa_upgrade_group(void *group, const fm08_uefa_factory_api *api,
    fm08_uefa_factory_result *result);

// Fills an empty native TEAM_STEP_ARRAY in the already-drawn slot order.
// Resolve and verify all identities before appending the first team. A failure
// never falls back to domestic/division selection for an enhanced UEFA phase.
int __cdecl fm08_uefa_select_entrants(void *array, void *database,
    uefa_team_lookup lookup, const int *slot_uids, int count);
// Same resolve-before-publication rule for a knockout round's 2..16 teams.
int __cdecl fm08_uefa_select_knockout(void *array, void *database,
    uefa_team_lookup lookup, const int *home_away_uids, int count);
// Annual qualifier host only: a complete, already-resolved round field in
// verified slot order. This is not a draw or a source of association places.
// The caller must authenticate the enhanced world and target round first.
// Unlike the final league phase, qualifier counts vary; all must be even.
#define UEFA_QUALIFIER_MAX_TEAMS 128
int __cdecl fm08_uefa_select_qualifier(void *array, void *database,
    uefa_team_lookup lookup, const int *slot_uids, int count);

// Register a resolved stage field in the competition's native COMP_STATS
// before the native stage constructor/match consumers. D7BC00 is thiscall
// (COMP,TEAM_STEP_ARRAY,short,int,short), RET16; pass -1 for all3 options.
// The callback runs only for missing TEAMs; existing complete fields are no-op.
typedef void (__fastcall *uefa_register_stats)(void *,void *,void *,int,int,int);
int __cdecl fm08_uefa_register_entrant_stats(void *comp,void *array,void *database,
    uefa_team_lookup lookup,uefa_register_stats register_stats);
