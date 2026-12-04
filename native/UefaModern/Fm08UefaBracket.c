#include "Fm08UefaBracket.h"
#include <string.h>

static int cup_ok(int uid) { return uid == 1301394 || uid == 1301396 || uid == 99000001; }
static fm08_uefa_side team(int uid) { fm08_uefa_side s; s.kind = UEFA_SIDE_TEAM; s.value = uid; return s; }
static fm08_uefa_side winner(int tie) { fm08_uefa_side s; s.kind = UEFA_SIDE_WINNER; s.value = tie; return s; }
static int rank_for(unsigned int bits, int first_rank, int blue)
{
    return first_rank + (((bits >> ((first_rank - 1) / 2)) & 1u) ^ (unsigned int)blue);
}
static void set_tie(fm08_uefa_tie *tie, int round, int slot, int legs,
    fm08_uefa_side home, fm08_uefa_side away, int seed)
{
    tie->round = round; tie->slot = slot; tie->legs = legs;
    tie->first_home = home; tie->first_away = away; tie->inherited_seed = seed;
}

int __cdecl fm08_uefa_bracket_build(int uid, const int *ranked, int count,
    unsigned int bits, fm08_uefa_bracket *output)
{
    // Annex B, top to bottom on each side: seeded11/13/9/15, byes5/3/7/1.
    static const int seeded[4] = {11, 13, 9, 15};
    static const int unseeded[4] = {21, 19, 23, 17};
    static const int byes[4] = {5, 3, 7, 1};
    fm08_uefa_bracket p;
    int side, k, i, j;
    if (!output || !ranked || count != 36 || !cup_ok(uid) || bits > 4095u) return 0;
    for (i = 0; i < 36; ++i) {
        if (ranked[i] <= 0) return 0;
        for (j = 0; j < i; ++j) if (ranked[i] == ranked[j]) return 0;
    }
    memset(&p, 0, sizeof p); p.abi = 1; p.competition_uid = uid; p.pair_decisions = bits;
    memcpy(p.ranked_uids, ranked, sizeof p.ranked_uids);
    for (side = 0; side < 2; ++side) {
        for (k = 0; k < 4; ++k) {
            int at = side * 4 + k;
            int a = rank_for(bits, unseeded[k], side), b = rank_for(bits, seeded[k], side);
            int bye = rank_for(bits, byes[k], side);
            set_tie(&p.ties[at], 0, at, 2, team(ranked[a - 1]), team(ranked[b - 1]), 0);
            set_tie(&p.ties[8 + at], 1, at, 2, winner(at), team(ranked[bye - 1]), bye);
        }
        for (k = 0; k < 2; ++k) {
            int left = 8 + side * 4 + k * 2, right = left + 1, at = 16 + side * 2 + k;
            int high = p.ties[left].inherited_seed < p.ties[right].inherited_seed ? left : right;
            int low = high == left ? right : left;
            set_tie(&p.ties[at], 2, side * 2 + k, 2, winner(low), winner(high), p.ties[high].inherited_seed);
        }
        {
            int left = 16 + side * 2, right = left + 1;
            int high = p.ties[left].inherited_seed < p.ties[right].inherited_seed ? left : right;
            int low = high == left ? right : left;
            set_tie(&p.ties[20 + side], 3, side, 2, winner(low), winner(high), p.ties[high].inherited_seed);
        }
    }
    set_tie(&p.ties[22], 4, 0, 1, winner(20), winner(21), 0);
    *output = p; return 1;
}

static int resolve(const fm08_uefa_side *side, const int *wins, int count)
{
    if (side->kind == UEFA_SIDE_TEAM) return side->value;
    if (side->kind == UEFA_SIDE_WINNER && side->value >= 0 && side->value < count) return wins[side->value];
    return 0;
}

int __cdecl fm08_uefa_bracket_round(const fm08_uefa_bracket *p, int round,
    const int *wins, int completed, int *out, int out_count)
{
    static const int starts[5] = {0, 8, 16, 20, 22}, counts[5] = {8, 8, 4, 2, 1};
    fm08_uefa_bracket rebuilt;
    int pairs[16], i, j, home, away;
    if (!p || !out || round < 0 || round > 4 || completed != starts[round]
        || (completed && !wins) || out_count != counts[round] * 2) return 0;
    if (!fm08_uefa_bracket_build(p->competition_uid, p->ranked_uids, 36, p->pair_decisions, &rebuilt)
        || memcmp(p, &rebuilt, sizeof rebuilt)) return 0;
    // Every completed tie must have one of its actual participants as winner.
    for (i = 0; i < completed; ++i) {
        home = resolve(&p->ties[i].first_home, wins, i);
        away = resolve(&p->ties[i].first_away, wins, i);
        if (!home || !away || home == away || (wins[i] != home && wins[i] != away)) return 0;
    }
    for (i = 0; i < counts[round]; ++i) {
        const fm08_uefa_tie *t = &p->ties[starts[round] + i];
        home = resolve(&t->first_home, wins, completed); away = resolve(&t->first_away, wins, completed);
        if (!home || !away || home == away) return 0;
        for (j = 0; j < i * 2; ++j) if (pairs[j] == home || pairs[j] == away) return 0;
        pairs[i * 2] = home; pairs[i * 2 + 1] = away;
    }
    memcpy(out, pairs, (size_t)out_count * sizeof *out); return 1;
}
