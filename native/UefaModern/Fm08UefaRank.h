#pragma once

// Pointer-free completed-phase input. -1 disciplinary points / 0 coefficient
// tie order mean unavailable; they may never silently become a sporting zero.
typedef struct {
    int uid, played, points, goals_for, goals_against, away_goals, wins, away_wins;
    int disciplinary_points, coefficient_milli, coefficient_tie_order;
    int opponent_uids[8]; // six or eight distinct scheduled opponents
} fm08_uefa_rank_row;

// Article18 order, including opponents' collective results. Output is unchanged
// on invalid/missing required data; no team-name/UID sporting tiebreak fallback.
int __cdecl fm08_uefa_rank_table(const fm08_uefa_rank_row *rows, int count,
    int games, int *ranked_uids);
