#include "Fm08UefaStage.h"
#include <stdio.h>
#include <string.h>

typedef unsigned char byte;
static byte stage[0x70], comp[0x240], rules[0xD0], rows[36 * 0x50];
static byte teams[UEFA_QUALIFIER_MAX_TEAMS][0x30], seats[UEFA_QUALIFIER_MAX_TEAMS * 8],
    ties[UEFA_QUALIFIER_MAX_TEAMS / 2 * 0x46], round_data[0x60];
static void *league_vt[1], *cup_vt[1], *list_vt[12], *tie_buffers[1];
static int checks, list_calls;
#define CHECK(x, label) do { ++checks; if (!(x)) { printf("FAIL %s\n", label); return 1; } } while (0)
static void *__fastcall round_at(void *list, void *unused, int index)
{
    (void)unused; ++list_calls;
    return list == rules + 0x0C && index == 0 ? round_data : NULL;
}
static void reset(int uid)
{
    int i;
    memset(stage, 0, sizeof stage); memset(comp, 0, sizeof comp);
    memset(rules, 0, sizeof rules); memset(rows, 0, sizeof rows);
    memset(seats, 0, sizeof seats); memset(ties, 0, sizeof ties);
    memset(round_data, 0, sizeof round_data); list_calls = 0;
    *(int *)(comp + 0x14) = uid; stage[0x20] = 1;
    *(void **)(stage + 0x30) = comp; *(void **)(stage + 0x3C) = rules;
    for (i = 0; i < 36; ++i) *(int *)(teams[i] + 0x14) = 1001 + i;
}
static int sentinel(const int *out, int count)
{ int i; for (i = 0; i < count; ++i) if (out[i] != -777) return 0; return 1; }
static void *__fastcall domestic_lookup(void *database, void *unused, int uid)
{
    (void)unused;
    return database == (void *)0x123400 && uid >= 1001 && uid <= 1036 ? teams[uid-1001] : NULL;
}
static int domestic_checks(void)
{
    byte stats[0x97C], domestic_rows[20][0x24], before[20][0x24], comp_before[0x240];
    void *row_pointers[20], *pointers_before[20], *comp_vt[1], *stats_vt[1], *row_vt[1];
    int out[20], i;
    memset(stats, 0, sizeof stats); memset(domestic_rows, 0, sizeof domestic_rows);
    memset(comp, 0, sizeof comp);
    *(void ***)comp = comp_vt; *(int *)(comp+0x14) = 23; *(short *)(comp+0xD8) = 2008;
    comp[0xE4] = 1; *(void **)(comp+0xE0) = stats;
    *(void ***)stats = stats_vt; *(void **)(stats+8) = comp; *(void ***)(stats+0x2C) = row_vt;
    *(void **)(stats+0x30) = row_pointers; *(short *)(stats+0x34) = 20; *(short *)(stats+0x38) = 20;
    for (i = 0; i < 20; ++i) {
        *(int *)(teams[i]+0x14) = 1001+i;
        *(void **)domestic_rows[i] = teams[i]; domestic_rows[i][0x1A] = (byte)(19-i);
        row_pointers[i] = domestic_rows[i]; out[i] = -777;
    }
    memcpy(before,domestic_rows,sizeof before); memcpy(pointers_before,row_pointers,sizeof pointers_before);
    memcpy(comp_before,comp,sizeof comp_before);
    CHECK(fm08_uefa_read_domestic_table(comp,23,2008,comp_vt,stats_vt,row_vt,(void *)0x123400,
        domestic_lookup,out,20)==20 && out[0]==1020 && out[19]==1001,
        "domestic order follows native qualification key rather than array order or league36 layout");
    CHECK(!memcmp(before,domestic_rows,sizeof before) && !memcmp(pointers_before,row_pointers,sizeof pointers_before)
        && !memcmp(comp_before,comp,sizeof comp_before), "domestic observation does not sort or mark live objects");
    for (i = 0; i < 20; ++i) out[i] = -777;
    comp[0xE4] = 0;
    CHECK(!fm08_uefa_read_domestic_table(comp,23,2008,comp_vt,stats_vt,row_vt,(void *)0x123400,
        domestic_lookup,out,20) && sentinel(out,20), "unfinished domestic season cannot publish a provisional table");
    comp[0xE4] = 1;
    CHECK(!fm08_uefa_read_domestic_table(comp,23,2007,comp_vt,stats_vt,row_vt,(void *)0x123400,
        domestic_lookup,out,20) && sentinel(out,20), "wrong season cannot silently reuse another year's results");
    CHECK(!fm08_uefa_read_domestic_table(comp,24,2008,comp_vt,stats_vt,row_vt,(void *)0x123400,
        domestic_lookup,out,20) && sentinel(out,20), "wrong domestic competition identity refuses");
    comp[0xE9] = 2;
    CHECK(!fm08_uefa_read_domestic_table(comp,23,2008,comp_vt,stats_vt,row_vt,(void *)0x123400,
        domestic_lookup,out,20) && sentinel(out,20), "unsupported cup format is not guessed to be a league table");
    comp[0xE9] = 0; domestic_rows[19][0x1A] = 255;
    CHECK(!fm08_uefa_read_domestic_table(comp,23,2008,comp_vt,stats_vt,row_vt,(void *)0x123400,
        domestic_lookup,out,20) && sentinel(out,20), "late unknown qualification key cannot partly publish results");
    domestic_rows[19][0x1A] = 0; *(void **)domestic_rows[19] = teams[0];
    CHECK(!fm08_uefa_read_domestic_table(comp,23,2008,comp_vt,stats_vt,row_vt,(void *)0x123400,
        domestic_lookup,out,20) && sentinel(out,20), "duplicate domestic team refuses before output");
    *(void **)domestic_rows[19] = teams[19]; *(int *)(teams[19]+0x14) = 999999;
    CHECK(!fm08_uefa_read_domestic_table(comp,23,2008,comp_vt,stats_vt,row_vt,(void *)0x123400,
        domestic_lookup,out,20) && sentinel(out,20), "stale last TEAM resolver cannot publish partial table");
    *(int *)(teams[19]+0x14) = 1020;
    CHECK(!fm08_uefa_read_domestic_table(comp,23,2008,comp_vt,stats_vt,row_vt,(void *)0x123400,
        domestic_lookup,out,19) && sentinel(out,20), "small output buffer does not truncate the domestic field");
    domestic_rows[18][0x1A] = 0;
    CHECK(fm08_uefa_read_domestic_table(comp,23,2008,comp_vt,stats_vt,row_vt,(void *)0x123400,
        domestic_lookup,out,20)==20 && out[0]==1019 && out[1]==1020,
        "equal native qualification keys use source comparator's UID tiebreak");
    return 0;
}

static int qualifier_checks(void)
{
    const int sizes[] = {2, 18, 24, 38, 52, 82, 84, 126, 128};
    const int ids[] = {1301394, 1301396, 99000001};
    int pairs[UEFA_QUALIFIER_MAX_TEAMS], out[UEFA_QUALIFIER_MAX_TEAMS / 2];
    int cup, k, count, i, j, correct;
    for (cup = 0; cup < 3; ++cup) for (k = 0; k < sizeof sizes / sizeof sizes[0]; ++k) {
        reset(ids[cup]); count = sizes[k]; stage[0x18] = 6;
        *(unsigned short *)(comp + 0xD8) = 2008;
        *(void ***)stage = cup_vt; *(void **)(stage + 0x34) = rules;
        *(void **)(stage + 0x38) = seats; *(short *)(stage + 0x3C) = (short)count;
        *(void **)(stage + 0x40) = tie_buffers; tie_buffers[0] = ties;
        list_vt[11] = (void *)round_at; *(void ***)(rules + 0x0C) = list_vt; rules[0x14] = 1;
        *(short *)(round_data + 0x2A) = (short)(count / 2);
        for (i = 0; i < count; ++i) {
            *(int *)(teams[i] + 0x14) = pairs[i] = 1001 + i;
            *(void **)(seats + i * 8) = teams[i];
        }
        for (i = 0; i < count / 2; ++i) {
            j = count / 2 - 1 - i;
            *(short *)(ties + i * 0x46) = (short)(j * 2 + (i & 1));
            *(short *)(ties + i * 0x46 + 8) = (short)(j * 2 + 1 - (i & 1));
            ties[i * 0x46 + 0x10] = (byte)(i & 1); out[i] = -777;
        }
        CHECK(fm08_uefa_read_qualifier_winners(stage,comp,cup_vt,2008,6,pairs,count,out,count/2),
            "qualifier outcomes support actual variable even field sizes in all three cups");
        correct = 1; for (i = 0; i < count / 2; ++i) if (out[i] != pairs[i * 2]) correct = 0;
        CHECK(correct, "qualifier results preserve frozen pair identities despite native order and orientation");
        for (i = 0; i < count / 2; ++i) out[i] = -777;
        ties[(count/2-1)*0x46+0x10] = 255;
        CHECK(!fm08_uefa_read_qualifier_winners(stage,comp,cup_vt,2008,6,pairs,count,out,count/2)
            && sentinel(out,count/2), "last unresolved qualifying tie publishes no partial transfers");
        ties[(count/2-1)*0x46+0x10] = (byte)((count/2-1)&1);
        CHECK(!fm08_uefa_read_qualifier_winners(stage,comp,cup_vt,2008,6,pairs,count,out,count/2-1)
            && sentinel(out,count/2), "qualifier output capacity cannot truncate the round");
        CHECK(!fm08_uefa_read_qualifier_winners(stage,comp,cup_vt,2008,7,pairs,count,out,count/2)
            && sentinel(out,count/2), "another qualifying stage cannot satisfy the expected round binding");
        stage[0x18] = 5;
        CHECK(!fm08_uefa_read_qualifier_winners(stage,comp,cup_vt,2008,5,pairs,count,out,count/2)
            && sentinel(out,count/2), "old knockout final is not accepted as a qualifying result");
        stage[0x18] = 6;
        CHECK(!fm08_uefa_read_cup_winners(stage,comp,cup_vt,pairs,count,out),
            "qualifier support does not broaden final-knockout stage guards");
        CHECK(!fm08_uefa_read_qualifier_winners(stage,comp,cup_vt,2007,6,pairs,count,out,count/2)
            && sentinel(out,count/2), "same qualifier index in another season cannot publish transfers");
        pairs[count-1] = pairs[0];
        CHECK(!fm08_uefa_read_qualifier_winners(stage,comp,cup_vt,2008,6,pairs,count,out,count/2)
            && sentinel(out,count/2), "duplicate qualifying entrant prevents any published winner");
    }
    CHECK(!fm08_uefa_read_qualifier_winners(stage,comp,cup_vt,2008,6,pairs,127,out,64),
        "odd qualifying field refused before reading native arrays");
    CHECK(!fm08_uefa_read_qualifier_winners(stage,comp,cup_vt,2008,6,pairs,130,out,65),
        "qualifier upper bound refused before reading native arrays");
    return 0;
}
int main(void)
{
    static const int ids[3] = {1301394, 1301396, 99000001}, sizes[5] = {16, 16, 8, 4, 2};
    int out[36], pairs[16], cup, i, j, k, games, count;
    for (cup = 0; cup < 3; ++cup) {
        reset(ids[cup]); games = cup == 2 ? 6 : 8;
        *(void ***)stage = league_vt; *(void **)(stage + 0x34) = rows; stage[0x38] = 36;
        rules[0x10] = (byte)games; rules[0x0B] = 36;
        for (i = 0; i < 36; ++i) {
            *(void **)(rows + i * 0x50) = teams[35 - i]; rows[i * 0x50 + 0x14] = (byte)games; out[i] = -777;
        }
        CHECK(fm08_uefa_read_league_order(stage, comp, league_vt, games, out)
            && out[0] == 1036 && out[35] == 1001, "completed native row order exported by UID for all three cups");
        for (i = 0; i < 36; ++i) out[i] = -777;
        stage[0x20] = 0;
        CHECK(!fm08_uefa_read_league_order(stage, comp, league_vt, games, out) && sentinel(out, 36), "provisional table does not publish output");
        stage[0x20] = 1; rows[35 * 0x50 + 0x14]--;
        CHECK(!fm08_uefa_read_league_order(stage, comp, league_vt, games, out) && sentinel(out, 36), "last missing league match cannot publish partial ranking");
        rows[35 * 0x50 + 0x14]++; *(void **)(rows + 35 * 0x50) = teams[35];
        CHECK(!fm08_uefa_read_league_order(stage, comp, league_vt, games, out) && sentinel(out, 36), "duplicate row UID rejected before output");
        *(void **)(rows + 35 * 0x50) = teams[0];
        CHECK(!fm08_uefa_read_league_order(stage, comp, cup_vt, games, out), "wrong native stage vtable rejected");
    }
    for (cup = 0; cup < 3; ++cup) for (k = 0; k < 5; ++k) {
        reset(ids[cup]); count = sizes[k]; stage[0x18] = (byte)(k + 1);
        *(void ***)stage = cup_vt; *(void **)(stage + 0x34) = rules;
        *(void **)(stage + 0x38) = seats; *(short *)(stage + 0x3C) = (short)count;
        *(void **)(stage + 0x40) = tie_buffers; tie_buffers[0] = ties;
        list_vt[11] = (void *)round_at; *(void ***)(rules + 0x0C) = list_vt; rules[0x14] = 1;
        *(short *)(round_data + 0x2A) = (short)(count / 2);
        for (i = 0; i < count; ++i) {
            *(void **)(seats + i * 8) = teams[i]; pairs[i] = 1001 + i;
        }
        // Reverse native tie order and swap seat orientation on odd ties.
        for (i = 0; i < count / 2; ++i) {
            j = count / 2 - 1 - i;
            *(short *)(ties + i * 0x46) = (short)(j * 2 + (i & 1));
            *(short *)(ties + i * 0x46 + 8) = (short)(j * 2 + 1 - (i & 1));
            ties[i * 0x46 + 0x10] = (byte)(i & 1); // canonical first UID wins
            out[i] = -777;
        }
        CHECK(fm08_uefa_read_cup_winners(stage, comp, cup_vt, pairs, count, out) && list_calls == 1,
            "each completed cup/KO stage reads real-layout round and ties");
        for (i = 0; i < count / 2; ++i) CHECK(out[i] == pairs[i * 2], "winner follows canonical UID pair, not native tie or seat order");
        for (i = 0; i < count / 2; ++i) out[i] = -777;
        stage[0x20] = 0;
        CHECK(!fm08_uefa_read_cup_winners(stage, comp, cup_vt, pairs, count, out) && sentinel(out, count / 2), "unfinished cup has no observed winner");
        stage[0x20] = 1; ties[(count / 2 - 1) * 0x46 + 0x10] = 0xFF;
        CHECK(!fm08_uefa_read_cup_winners(stage, comp, cup_vt, pairs, count, out) && sentinel(out, count / 2), "last unresolved tie prevents partial winner publication");
        ties[(count / 2 - 1) * 0x46 + 0x10] = (byte)((count / 2 - 1) & 1);
        *(short *)(ties + 8) = -1;
        CHECK(!fm08_uefa_read_cup_winners(stage, comp, cup_vt, pairs, count, out) && sentinel(out, count / 2), "unset native seat rejected");
        *(short *)(ties + 8) = *(short *)ties;
        CHECK(!fm08_uefa_read_cup_winners(stage, comp, cup_vt, pairs, count, out), "same club on both tie seats rejected");
    }
    {
        fm08_uefa_rank_row seed[36], actual[36];
        byte before[sizeof rows];
        reset(1301394); *(void ***)stage = league_vt; stage[0x38] = 36;
        *(void **)(stage + 0x34) = rows; rules[0x10] = 8; rules[0x0B] = 36;
        memset(seed, 0, sizeof seed);
        for (i = 0; i < 36; ++i) {
            byte *row = rows + i * 0x50;
            *(void **)row = teams[35 - i]; row[0x14] = 8; row[0x16] = 3; row[0x36] = 2;
            *(short *)(row + 0x1E) = (short)(i - 2);
            *(unsigned short *)(row + 0x1A) = 9; *(unsigned short *)(row + 0x1C) = 5;
            *(unsigned short *)(row + 0x3A) = 4; row[0x4F] = (byte)(100 + i);
            seed[i].uid = 1001 + i; seed[i].coefficient_milli = i * 1000;
            seed[i].disciplinary_points = i; out[i] = 1001 + i;
        }
        CHECK(fm08_uefa_read_league_statistics(stage, comp, league_vt, 8, seed, actual)
            && actual[0].uid == 1036 && actual[0].points == -2 && actual[0].goals_for == 9
            && actual[0].goals_against == 5 && actual[0].away_goals == 4 && actual[0].wins == 3
            && actual[0].away_wins == 2 && actual[0].disciplinary_points == 35
            && actual[0].coefficient_milli == 35000, "FM08 stat fields overlaid by UID while preserving independent seed/discipline data");
        memcpy(before, rows, sizeof rows); out[35] = out[0];
        CHECK(!fm08_uefa_apply_league_order(stage, comp, league_vt, 8, out)
            && !memcmp(before, rows, sizeof rows), "invalid final order never partly reorders native rows");
        out[35] = 1036;
        CHECK(fm08_uefa_apply_league_order(stage, comp, league_vt, 8, out), "validated modern order applied to completed native table");
        for (i = 0; i < 36; ++i) {
            byte expected[0x50]; memcpy(expected, before + (35 - i) * 0x50, sizeof expected); expected[4] = (byte)i;
            CHECK(!memcmp(expected, rows + i * 0x50, sizeof expected), "native row bytes preserved except native zero-based position");
        }
    }
    if (domestic_checks()) return 1;
    if (qualifier_checks()) return 1;
    printf("PASS %d native stage reader checks; owned x86 objects, no FM process\n", checks);
    return 0;
}
