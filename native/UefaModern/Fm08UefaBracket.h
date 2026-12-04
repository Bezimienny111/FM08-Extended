#pragma once

// Pointer-free ABI v1. A side names a TEAM UID or an earlier tie's winner.
// The host supplies twelve recorded pair decisions; this code does not draw
// early, mutate FM objects, or recompute rank after an upset.
enum { UEFA_SIDE_TEAM = 1, UEFA_SIDE_WINNER = 2 };
typedef struct { int kind, value; } fm08_uefa_side;
typedef struct {
    int round, slot, legs;
    fm08_uefa_side first_home, first_away;
    int inherited_seed; // smallest original top-eight rank on this path, else 0
} fm08_uefa_tie;
typedef struct {
    int abi, competition_uid;
    int ranked_uids[36];
    unsigned int pair_decisions; // bit0 ranks1/2 ... bit11 ranks23/24; 0 first -> silver
    fm08_uefa_tie ties[23]; // 8 PO, 8 R16, 4 QF, 2 SF, 1 final
} fm08_uefa_bracket;

int __cdecl fm08_uefa_bracket_build(int competition_uid, const int *ranked_uids,
    int count, unsigned int pair_decisions, fm08_uefa_bracket *output);
int __cdecl fm08_uefa_bracket_round(const fm08_uefa_bracket *plan, int round,
    const int *completed_winners, int completed_count, int *home_away_uids,
    int output_count);
