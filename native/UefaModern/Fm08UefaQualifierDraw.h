#pragma once
#include "Fm08UefaDraw.h"
#include "Fm08UefaQualifying.h"

#define FM08_UEFA_QDRAW_MAX_SIDES 128
#define FM08_UEFA_QDRAW_MAX_NATIONS 16
// A stable caller-owned seat token can name a club or an unresolved source
// tie. It is NOT a process pointer or permission to treat a placeholder as a
// TEAM UID. Representative/coefficient_order come from frozen UEFA ordering.
typedef struct {
    int token,representative_uid,coefficient_milli,coefficient_order;
    int nation_count,nations[FM08_UEFA_QDRAW_MAX_NATIONS];
} fm08_uefa_qualifier_side;
typedef struct {
    int pairs[FM08_UEFA_QDRAW_MAX_SIDES]; // alternating first-leg home/away tokens
    int extra_ties[16],extra_count;
    int association_fallback,steps;
} fm08_uefa_qualifier_draw_result;

// Frozen annual metadata, detached from current native club pointers. Order
// is the caller's complete D.8 history/association/UID ordering, not UID sort.
#define FM08_UEFA_QDRAW_MAX_CLUBS 1024
typedef struct { int uid,nation,coefficient_milli,order; } fm08_uefa_qualifier_club;
typedef struct {
    unsigned int abi,bytes;
    int season,count;
    fm08_uefa_qualifier_club clubs[FM08_UEFA_QDRAW_MAX_CLUBS];
} fm08_uefa_qualifier_metadata;
int __cdecl fm08_uefa_qualifier_metadata_valid(const fm08_uefa_qualifying_state *state,
    const fm08_uefa_qualifier_metadata *metadata);
int __cdecl fm08_uefa_qualifier_field_sides(const fm08_uefa_qualifying_state *state,
    const fm08_uefa_qualifier_metadata *metadata,int node,fm08_uefa_qualifier_side *output,int capacity);

// Unresolved winner uses higher-ranked representative, loser lower-ranked;
// both retain every possible association. No output on invalid/overflow input.
int __cdecl fm08_uefa_qualifier_side_merge(int token,const fm08_uefa_qualifier_side *a,
    const fm08_uefa_qualifier_side *b,int loser,fm08_uefa_qualifier_side *output);
// Pinned OpenFM qualifying draw policy: seeded top half, seeded order shuffle,
// compatible unseeded backtracking, first-leg home coin. CL's source policy
// does not enforce associations; EL/Conference do. Country fallback is an
// explicit caller policy; no default removal of that rule is hidden here.
// RNG/output belong to the caller. A failed spent attempt must be persisted
// before this is connected to runtime retry paths; this kernel never rerolls.
int __cdecl fm08_uefa_qualifier_draw(int node,const fm08_uefa_qualifier_side *sides,int teams,
    int extra_wanted,int allow_association_fallback,compdraw_rnd_t random,void *context,
    fm08_uefa_qualifier_draw_result *output);
// Pinned FM08 STATIC binding: F56800 thiscall(RNG,n), ret4; original cup
// draw E181F0 passes global RANDOM at01B212B8. Does not seed/copy the live
// game RNG. Only call from the trusted game-thread adapter after startup.
int __cdecl fm08_uefa_game_rng_binding_valid(void);
int __cdecl fm08_uefa_game_rng(void *context,int bound);
