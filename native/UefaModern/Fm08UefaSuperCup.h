#pragma once
#include "Fm08UefaRuntime.h"

// Configured once by the private owner while FM entry is held. Source bytes
// are the reviewed, hash-bound InitialDomesticResults, not a native history.
typedef struct {int season,champions,europe;} fm08_uefa_supercup_initial_row;
typedef struct {
    unsigned int abi,bytes,count,reserved;
    unsigned char source_sha256[32];
    fm08_uefa_supercup_initial_row rows[2];
} fm08_uefa_supercup_initial_input;
typedef struct {
    unsigned int abi,bytes;
    int season,champions,europe,source_kind,phase_season;
    unsigned int epoch;
} fm08_uefa_supercup_pair;
enum {FM08_SUPERCUP_INITIAL_SOURCE=1,FM08_SUPERCUP_ACTUAL_FINALS=2,FM08_SUPERCUP_NATIVE_HISTORY=3};
typedef struct {int season,winner,runner;} fm08_uefa_supercup_history_row;
extern fm08_uefa_supercup_initial_input fm08_uefa_supercup_initial_seed;
// 1=complete source,0=not yet available,-1=invalid. Refusals leave out intact.
// This never allocates a native stage, alters history or draws RNG.
int __cdecl fm08_uefa_supercup_select(const fm08_uefa_runtime_full_snapshot *,
    const fm08_uefa_supercup_initial_input *,int,fm08_uefa_supercup_pair *);
// Preserve an already committed current-year native result only when the two
// stage entrants equal its winner/runner. Native caller also verifies objects,
// canonical parent, world and epoch. 1=played,0=older history,-1=invalid.
int __cdecl fm08_uefa_supercup_played_pair(int,int,int,int,int,int);
// Same-year phase rollover can retire the previous final bracket. Read-only
// native histories then supply actual winners, bound to the new CL holder.
// Missing/outdated Conference history returns0 for the initial seed path;
// partial, future or contradictory actual histories refuse, never fall back.
int __cdecl fm08_uefa_supercup_select_history(const fm08_uefa_runtime_full_snapshot *,int,
    const fm08_uefa_supercup_history_row[3],fm08_uefa_supercup_pair *);
