#pragma once

enum { UEFA_COEF_ROLL_DELEGATE=1,UEFA_COEF_ROLL_INITIAL=2,UEFA_COEF_ROLL_CLOSED=3,
    UEFA_COEF_ROLL_BAD_API=-1,UEFA_COEF_ROLL_BAD_SELECTION=-2,UEFA_COEF_ROLL_BAD_SEED=-3,
    UEFA_COEF_ROLL_BAD_MODE=-4,UEFA_COEF_ROLL_MISSING_INITIAL=-5,UEFA_COEF_ROLL_MISSING_CLOSED=-6,
    UEFA_COEF_ROLL_ENTRY_BYTES=35,UEFA_COEF_ROLL_TRAMPOLINE_BYTES=12 };
typedef void (__fastcall *fm08_uefa_coefficient_roll_original)(void *,void *,unsigned int);
typedef int (__fastcall *fm08_uefa_coefficient_roll_predicate)(void *,void *,unsigned int);
typedef struct {
    unsigned int abi;
    void *context;
    int (__cdecl *is_selected)(void *); // exactly0 classic,1 explicit modern
    int (__cdecl *canonical_seed)(void *,const void *); //0 foreign,1 exact current seed
    // Readonly current-world checks, exactly1 only on a matching retained native
    // projection receipt. Include epoch/world/season/identity/readback, not date
    // alone. Never apply a projection from inside these checks.
    int (__cdecl *initial_or_load_projection_ready)(void *,const void *);
    int (__cdecl *closed_projection_receipt)(void *,const void *);
    void (__cdecl *log)(void *,int,const void *,unsigned int);
    void (__cdecl *hold)(void *,int,const void *,unsigned int); //production must not return
    fm08_uefa_coefficient_roll_original original;
} fm08_uefa_coefficient_roll_api;
// Only injected trusted callbacks; no implicit binding, native IO/RNG or global
// enabling. Missing modern proof logs+holds; an owned returning hold gets a
// negative result. A suppression is explicitly2/3, never a fake stock commit.
int __cdecl fm08_uefa_coefficient_roll_decide(void *,unsigned int,const fm08_uefa_coefficient_roll_api *);
int __cdecl fm08_uefa_coefficient_roll_execute(void *,unsigned int,const fm08_uefa_coefficient_roll_api *);
// Isolated x86 code builders; output unchanged on invalid input. Caller owns
// executable allocation/protection/installation. This module installs nothing.
int __cdecl fm08_uefa_coefficient_roll_build_entry(unsigned char *,unsigned int,unsigned int,
    fm08_uefa_coefficient_roll_predicate,const void *);
int __cdecl fm08_uefa_coefficient_roll_build_trampoline(unsigned char *,unsigned int,unsigned int,
    const unsigned char *,unsigned int);

// The pinned engine's first mode0 at15June2007 rotates PRELOADED history;
// it explicitly skips current-season commit and club-history mutation.
// These pure validators do not authorize a native call on date alone.
typedef struct {
    int nation_uid;
    unsigned int history_bits[6],current_bits,previous_bits;
} fm08_uefa_preloaded_history_row;
int __cdecl fm08_uefa_preloaded_2007_before(const fm08_uefa_preloaded_history_row *,int,int,unsigned int,int);
int __cdecl fm08_uefa_preloaded_2007_after(const fm08_uefa_preloaded_history_row *,
    const fm08_uefa_preloaded_history_row *,int);
// Sort only the53 pointer slots, using the already-bound native comparator on
// a private shadow. No history rotation/cache recomputation or quota selection.
// Invalid callback output leaves the original order unchanged.
int __cdecl fm08_uefa_preloaded_sort_rows(void **,int,
    int (__cdecl *)(void *,void **,int),void *);
// E25F30 after native next-rollover date assignment, ESI=EUR_SEEDING.
// Preserves flags/GPRs, calls observer(ESI), replays the exact7-byte MOV DX,
// then resumes native E2615E. Caller supplies executable storage/installation.
int __cdecl fm08_uefa_preloaded_date_tail(unsigned char *,unsigned int,unsigned int,
    void (__cdecl *)(void *),const unsigned char *,const void *);
