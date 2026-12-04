#pragma once

#define FM08_UEFA_PROJECTION_MAX_CLUBS 8192
#define FM08_UEFA_PROJECTION_MAX_NATIONS 64
// Typed transient inputs, NOT a native save ABI. All scalar values are exact bits.
enum {UEFA_PROJECTION_INITIAL_CACHE20=1,UEFA_PROJECTION_CLOSURE_EXACT=2};
enum {UEFA_PROJECTION_REFUSED=0,UEFA_PROJECTION_APPLIED=1,UEFA_PROJECTION_ALREADY_AFTER=2,
    UEFA_PROJECTION_ROLLED_BACK=-1,UEFA_PROJECTION_TERMINAL_HOLD=-2};
typedef void *(__fastcall *fm08_uefa_projection_lookup)(void *,void *,int);
typedef int (__cdecl *fm08_uefa_projection_held)(void *,unsigned int,unsigned int,int);
// Optional fault-injection/trusted storage callback. It may write ONLY [dst,dst+bytes),
// including on failure. Must not rebind/free native objects or mutate other memory.
// NULL means direct memcpy. rollback=1 requests the exact original bytes.
typedef int (__cdecl *fm08_uefa_projection_write)(void *,void *,const void *,unsigned int,int);
// Optional trusted sorter: pointers refer ONLY to owned zero-filled0x2C shadow
// rows, with target FLOAT bits at+10. May permute these pointers only, never mutate
// row bytes or access native objects.1 exact success; anything else refuses.
// Production supplies PINNED original qsort+E1B9A0 binding; NULL retains NO_SORT
// component/test behavior and cannot claim a production ranking projection.
typedef int (__cdecl *fm08_uefa_projection_sort_shadow)(void *,void **,int);
typedef struct {
    unsigned int abi;void *database,*euro_seed,*context;
    fm08_uefa_projection_lookup team_lookup,club_lookup,nation_lookup;
    fm08_uefa_projection_held held;
    fm08_uefa_projection_write write;
    fm08_uefa_projection_sort_shadow sort_shadow;
} fm08_uefa_projection_api;
typedef struct {
    unsigned int cache_float_bits;int cache_native_int;
    unsigned char current_bytes[2],reserved[2];
    int recent_milli[5]; // newest first; logical mapping uses the EXISTING ring head
} fm08_uefa_projection_club_value;
typedef struct {
    int team_uid,club_uid,association_uid,raw_nation_uid,expected_head;
    fm08_uefa_projection_club_value before,after;
} fm08_uefa_projection_club;
typedef struct {
    unsigned int history_float_bits[6],eur_current_float_bits,eur_previous_float_bits;
} fm08_uefa_projection_nation_value;
typedef struct {int uid;fm08_uefa_projection_nation_value before,after;} fm08_uefa_projection_nation;
typedef struct {
    unsigned int abi,mode,epoch,owner_token,operation_id_low,operation_id_high;
    int season,club_count,nation_count;
    const fm08_uefa_projection_club *clubs;
    // With sort_shadow, request order is the authenticated ORIGINAL native row
    // BEFORE order, retained on retry. Sort runs on shadow pointers in that same
    // original order every time; exact native AFTER order joins the journal.
    const fm08_uefa_projection_nation *nations;
} fm08_uefa_projection_plan;
// Receipt is emitted only after whole-cohort readback. Caller MUST retain it with
// its exact typed targets and authenticate same seed/current afterimages on use.
// It does not prove closure coverage, lifecycle safety, E20 suppression or durability.
typedef struct {
    unsigned int abi,bytes,mode,epoch,owner_token,operation_id_low,operation_id_high;
    int season,club_count,nation_count;
} fm08_uefa_projection_receipt;
typedef struct {int stage,failed_uid,writes,rollbacks,terminal_hold;} fm08_uefa_projection_progress;
// Trusted held owner must prevent ALL other native readers/writers/reset/free for
// the ENTIRE call, including lookup/write callbacks. This module's busy guard only
// prevents recursive/concurrent calls to THIS projector. No native mutating
// helper/game allocation/vector resize; own heap journal only. Trusted canonical
// lookup and owned-shadow sorting callbacks are supplied/bound separately.
// INITIAL changes club cache FLOAT/INT + both EUR cache fields only; caller supplies
// approved SUM+20% floor values independently. CLOSURE uses exact supplied histories.
// Initial/current EUR half-points+club-count and all vector metadata remain unchanged.
// Every seed row must occur exactly once in nations. club_count is caller-authenticated
// complete eligible cohort, 1..8192 explicit projection-cohort refusal bound (separate from selected initialization).
// Receipt output is unchanged on refusal/rollback. Progress is emitted only after
// complete output/native alias preflight; earlier refusal leaves it unchanged. A failed rollback permanently holds this
// projector instance/process: no reset API. Heap journal allocation is internal only.
int __cdecl fm08_uefa_coefficient_project(const fm08_uefa_projection_api *api,
    const fm08_uefa_projection_plan *plan,fm08_uefa_projection_receipt *output,
    unsigned int output_bytes,fm08_uefa_projection_progress *progress);

// Read-only whole-after verification:1 exact receipt identity AND every native
// target afterimage/metadata/held owner,0 refusal/before/mixed,-2 terminal hold.
// Never calls api.write or enters rollback. Does not authenticate receipt storage.
int __cdecl fm08_uefa_coefficient_projection_after(const fm08_uefa_projection_api *api,
    const fm08_uefa_projection_plan *plan,const fm08_uefa_projection_receipt *receipt,
    fm08_uefa_projection_progress *progress);
// Separate KNOWN_NATIVE_LIFECYCLE_EQUIVALENT proof, NOT byte-exact original
// AFTER. Only EURprevious=exactAfterPrevious OR exactAfterCurrent and sorted
// equal-FLOAT permutations of the same canonical row pointers are permitted.
// All histories, current caches/bytes and expected ring head remain exact.
// Readonly: no write/sort callback, rollback or history push.
int __cdecl fm08_uefa_coefficient_projection_after_lifecycle(const fm08_uefa_projection_api *,
    const fm08_uefa_projection_plan *,const fm08_uefa_projection_receipt *,fm08_uefa_projection_progress *);
int __cdecl fm08_uefa_coefficient_projection_terminal(void); //process lifetime, no reset
