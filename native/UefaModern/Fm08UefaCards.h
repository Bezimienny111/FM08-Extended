#pragma once

typedef struct {
    int yellow[2], straight_red[2], second_yellow[2], points[2], players[2];
} fm08_uefa_match_cards;

// Pinned FM08 MATCH_STATS/MATCH_TEAM_STATS/MATCH_PLAYER_STATS layouts. Caller
// must establish final post-match context (not a live changing match frame).
// Includes the native squad count (up to23), not only the starting eleven.
// Exact native distinction used by M_ca UI: second-yellow dismissal is3 total;
// a first yellow followed by a straight red is4. No aggregate Y+3R fallback.
int __cdecl fm08_uefa_read_match_cards(const void *stats, fm08_uefa_match_cards *output);
