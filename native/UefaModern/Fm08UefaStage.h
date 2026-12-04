#pragma once
#include "Fm08UefaRank.h"
#include "Fm08UefaHost.h"

// Read-only adapters for verified native stage objects. The installer supplies
// the hash-verified FM08 stage vtables, never addresses copied from FM07.
// Output contains UIDs only. All guards must pass before any output is written.
// Read-only candidate for a FOREIGN completed modern stage notification.
// Native D7CFB0 forwards the SAME source-stage pointer to another competition.
// Caller MUST additionally resolve the returned parent through current DB and
// require the identical canonical pointer. NULL is never permission to ignore
// an invalid completion. Own-stage completions continue their normal path.
const void *__cdecl fm08_uefa_completed_dependency(const void *target,const void *stage,
    const void *comp_vtable,const void *league_vtable,const void *cup_vtable);
int __cdecl fm08_uefa_read_league_order(const void *stage, const void *comp,
    const void *league_vtable, int games_per_team, int *native_order_36);
int __cdecl fm08_uefa_read_cup_winners(const void *stage, const void *comp,
    const void *cup_vtable, const int *canonical_home_away, int teams, int *winners);
// Annual qualifying stages: complete native outcomes for even2..128 clubs.
// The explicit binding must use a stage index6..126 (phase0/KO1..5 reserved).
// This adapter neither creates stages nor infers away-goals/ET/penalty winners.
int __cdecl fm08_uefa_read_qualifier_winners(const void *stage, const void *comp,
    const void *cup_vtable, int expected_season, int expected_stage, const int *canonical_home_away,
    int teams, int *winners, int capacity);
int __cdecl fm08_uefa_read_league_statistics(const void *stage, const void *comp,
    const void *league_vtable, int games, const fm08_uefa_rank_row *seed_rows,
    fm08_uefa_rank_row *output_36);
// Game-thread completion boundary only. Mirrors native qsort's whole-row move
// and position byte update; it does not change fixtures or qualification rules.
int __cdecl fm08_uefa_apply_league_order(void *stage, const void *comp,
    const void *league_vtable, int games, const int *ranked_uids_36);

// Read the native domestic qualification order from a completed season's
// COMP_STATS, rather than calling D70770/D6C7B0 (which mutate native state).
// Run at a game-thread safe point with freshly resolved, hash-verified objects.
// Only ordinary league kind0 is supported here; other formats need their own
// verified result source. This is NOT the modern36-team phase row layout.
// Uses the same key as D47BD0's D42FD0 sort with mode3: signed row+1A, then UID.
// Returns count, or0 without changing output. Senior eligibility is a separate
// domestic-selection input, not inferred from a team's name or array position.
int __cdecl fm08_uefa_read_domestic_table(const void *comp, int expected_uid, int season,
    const void *comp_vtable, const void *stats_vtable, const void *rows_vtable,
    void *database, uefa_team_lookup lookup, int *output, int capacity);
