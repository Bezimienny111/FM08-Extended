#pragma once
#include "Fm08UefaQualifierDraw.h"

/* Read-only, pointer-free actual allocation, NOT phase survivors or a forecast.
 * Qualification transfers never add another place to an association. The
 * caller must bind this temporary view to the current authenticated world,
 * season and request lifecycle before using it in an FM UI serializer. */
#define FM08_UEFA_ALLOCATION_MAX_ASSOCIATIONS 64
typedef struct {
    int nation;
    int places[3][2]; /* cup CL/EL/Conference, direct league phase/qualifying */
} fm08_uefa_allocation_row;
typedef struct {
    unsigned int abi,bytes;
    int season,count,total;
    fm08_uefa_allocation_row rows[FM08_UEFA_ALLOCATION_MAX_ASSOCIATIONS];
} fm08_uefa_allocation_view;
/* Validate first, then publish whole output. No partial output on refusal.
 * Includes only actually allocated associations; absence is unavailable, not0.
 * Does not alter input, generate participants, draw, consume RNG or call FM. */
int __cdecl fm08_uefa_allocation_project(const fm08_uefa_qualifying_state *,
    const fm08_uefa_qualifier_metadata *,fm08_uefa_allocation_view *);
int __cdecl fm08_uefa_allocation_find(const fm08_uefa_allocation_view *,int nation,
    fm08_uefa_allocation_row *);
