#pragma once

// Pointer-free annual graph. Node order matches UefaQualificationPlan.Nodes:
// 0..6 CL qualifiers,7..11 EL,12..18 Conference,19..21 league phases.
// Direct arrays are the already-allocated, frozen country/titleholder places.
// No country selection, RNG, file IO or native function call is hidden here.
#define FM08_UEFA_QUAL_NODES 22
#define FM08_UEFA_QUAL_ROUNDS 19
#define FM08_UEFA_QUAL_FIELD 128
typedef struct {
    unsigned int abi, bytes;
    int season, shape[4], extra_count, extra_ties[16];
    unsigned int drawn, completed, revision;
    int direct[FM08_UEFA_QUAL_NODES][FM08_UEFA_QUAL_FIELD];
    int pairs[FM08_UEFA_QUAL_ROUNDS][FM08_UEFA_QUAL_FIELD];
    int winners[FM08_UEFA_QUAL_ROUNDS][FM08_UEFA_QUAL_FIELD / 2];
} fm08_uefa_qualifying_state;
// ABI2 keeps the same byte length but pairs may contain stable source-tie
// tokens: -1-((source_node*64+tie)*2+loser). These are NEVER TEAM UIDs.
// revision packs event count[0..7], association exceptions[8..26], and one
// failed-attempt node+1[27..31]. ABI1 remains unchanged and readable.

typedef struct { int cup, native_stage, teams, direct; } fm08_uefa_qualifying_node;
int __cdecl fm08_uefa_qualifying_init(int season, const int *shape,
    const int *direct_22_by_128, fm08_uefa_qualifying_state *output);
int __cdecl fm08_uefa_qualifying_init_forecast(int season,const int *shape,
    const int *direct_22_by_128,fm08_uefa_qualifying_state *output);
int __cdecl fm08_uefa_qualifying_validate(const fm08_uefa_qualifying_state *state);
int __cdecl fm08_uefa_qualifying_node_info(const fm08_uefa_qualifying_state *state,
    int node, fm08_uefa_qualifying_node *output);
// Return field size, -2 while a source round is unfinished, -1 on invalid input.
// The caller supplies a complete capacity; no partial output on failure/wait.
int __cdecl fm08_uefa_qualifying_field(const fm08_uefa_qualifying_state *state,
    int node, int *output, int capacity);
int __cdecl fm08_uefa_qualifying_forecast_field(const fm08_uefa_qualifying_state *state,
    int node,int *output,int capacity);
int __cdecl fm08_uefa_qualifying_pair_uids(const fm08_uefa_qualifying_state *state,
    int node,int *output,int capacity);
int __cdecl fm08_uefa_qualifying_resolve_token(const fm08_uefa_qualifying_state *state,int token);
unsigned int __cdecl fm08_uefa_qualifying_revision(const fm08_uefa_qualifying_state *state);
unsigned int __cdecl fm08_uefa_qualifying_exceptions(const fm08_uefa_qualifying_state *state);
int __cdecl fm08_uefa_qualifying_failed_node(const fm08_uefa_qualifying_state *state);
int __cdecl fm08_uefa_qualifying_fail_attempt(fm08_uefa_qualifying_state *state,int node);
int __cdecl fm08_uefa_qualifying_draw(fm08_uefa_qualifying_state *state,
    int node, const int *pairs, int teams, const int *extra_ties, int extra_count);
int __cdecl fm08_uefa_qualifying_draw_marked(fm08_uefa_qualifying_state *state,int node,
    const int *pairs,int teams,const int *extra_ties,int extra_count,int association_exception);
int __cdecl fm08_uefa_qualifying_complete(fm08_uefa_qualifying_state *state,
    int season, int cup, int native_stage, const int *winners, int count);
