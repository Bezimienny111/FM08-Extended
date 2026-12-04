#pragma once
// Pinned FM08, game-thread read only. No live calls besides supplied trusted UID lookups.
typedef const void *(__fastcall *fm08_uefa_score_lookup)(void *,void *,int);
typedef struct {
    unsigned int abi;
    void *database;
    fm08_uefa_score_lookup team_lookup,competition_lookup;
} fm08_uefa_score_api;
// Pointer-free ABI1,56 bytes. Native date is year<<16 | zero-based day.
// Goals include extra time when present, exclude penalty shootout/aggregate.
// round_name_known=0 is unavailable, NEVER an inferred native round name.
typedef struct {
    unsigned int abi,bytes;
    int competition_uid,season,stage,home_uid,away_uid,home_goals,away_goals;
    unsigned int native_date;
    int round_name_known,round_name_uid,home_result,away_result;
} fm08_uefa_match_score;
// Caller authenticates DAEDD3 completion provenance and holds the same world/save
// lifecycle reservation as Runtime.result. This reader cannot prove an arbitrary
// stats pointer came from a completed callback; it also requires native result state.
// 1 complete result;0 native pending/current fixture; -1 invalid/unsupported/stale.
// Both non-success results preserve output. Unknown status is never a zero score.
int __cdecl fm08_uefa_read_match_score(const void *stats,const void *canonical_comp,
    int season,int stage,int expected_home_uid,int expected_away_uid,
    const fm08_uefa_score_api *api,fm08_uefa_match_score *output);
// Direct archive path for a trusted held calendar visitor. Does NOT construct
// or impersonate MATCH_STATS/DAEDD3. Caller proves the enumerated fixture belongs
// to the same held world; exact archived native state/identity checks still run.
// Current/unplayed fixture returns0; unsupported/admin/stale input returns-1.
int __cdecl fm08_uefa_read_archived_fixture_score(const void *fixture,const void *canonical_comp,
    int season,int stage,int expected_home_uid,int expected_away_uid,
    const fm08_uefa_score_api *api,fm08_uefa_match_score *output);
