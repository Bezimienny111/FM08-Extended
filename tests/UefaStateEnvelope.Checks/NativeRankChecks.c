#include "Fm08UefaRank.h"
#include <stdio.h>
#include <string.h>

static int checks;
static fm08_uefa_rank_row rows[36];
#define CHECK(x, label) do { ++checks; if (!(x)) { printf("FAIL %s\n", label); return 1; } } while (0)
static void reset(int games)
{
    int i, k;
    memset(rows, 0, sizeof rows);
    for (i = 0; i < 36; ++i) {
        rows[i].uid = 1001 + i; rows[i].played = games;
        rows[i].coefficient_milli = 100000 - i; rows[i].coefficient_tie_order = i + 1;
        for (k = 0; k < games / 2; ++k) {
            rows[i].opponent_uids[k * 2] = 1001 + (i + k + 1) % 36;
            rows[i].opponent_uids[k * 2 + 1] = 1001 + (i + 35 - k) % 36;
        }
    }
    rows[0].points = rows[18].points = 10;
    rows[0].goals_for = rows[18].goals_for = rows[0].goals_against = rows[18].goals_against = 20;
    rows[0].away_goals = rows[18].away_goals = 2;
    rows[0].wins = rows[18].wins = 2; rows[0].away_wins = rows[18].away_wins = 1;
    rows[0].disciplinary_points = rows[18].disciplinary_points = 2;
    rows[0].coefficient_milli = 1; rows[18].coefficient_milli = 100000;
}
static int sentinel(const int *a)
{ int i; for (i = 0; i < 36; ++i) if (a[i] != -777) return 0; return 1; }
static int frozen_seed_checks(const char *path)
{
    FILE *file = fopen(path, "rb");
    unsigned int header[3], cup[3];
    int c, i, j, out[36];
    CHECK(file && fread(header, sizeof header, 1, file) == 1
        && header[0] == 0x55534544 && header[1] == 1 && header[2] == 3, "frozen real-field seed header");
    for (c = 0; c < 3; ++c) {
        CHECK(fread(cup, sizeof cup, 1, file) == 1 && cup[0] == (c == 0 ? 1301394u : c == 1 ? 1301396u : 99000001u)
            && cup[1] == (c == 2 ? 6u : 8u) && cup[2] <= 4095
            && fread(rows, sizeof rows, 1, file) == 1, "native layout consumes actual 36-club ranking metadata");
        for (i = 0; i < 36; ++i) rows[i].played = (int)cup[1];
        CHECK(!fm08_uefa_rank_table(rows, 36, (int)cup[1], out), "real field does not infer missing discipline as zero");
        // Explicit owned-test results only, not claimed real match/card data.
        for (i = 0; i < 36; ++i) rows[i].disciplinary_points = 0;
        CHECK(fm08_uefa_rank_table(rows, 36, (int)cup[1], out), "native ranker accepts frozen real opponent graph and coefficients");
        for (i = 1; i < 36; ++i) {
            int a = -1, b = -1;
            for (j = 0; j < 36; ++j) { if (rows[j].uid == out[i - 1]) a = j; if (rows[j].uid == out[i]) b = j; }
            CHECK(a >= 0 && b >= 0 && (rows[a].coefficient_milli > rows[b].coefficient_milli
                || (rows[a].coefficient_milli == rows[b].coefficient_milli
                    && rows[a].coefficient_tie_order < rows[b].coefficient_tie_order)),
                "equal owned match results follow published coefficient order without UID fallback");
        }
    }
    CHECK(fgetc(file) == EOF && fclose(file) == 0, "frozen seed transport has no unparsed trailing payload");
    return 0;
}
int main(int argc, char **argv)
{
    int games, key, i, out[36];
    for (games = 6; games <= 8; games += 2) {
        for (key = 0; key < 12; ++key) {
            reset(games);
            switch (key) {
            case 0: rows[0].points++; break;
            case 1: rows[0].goals_against--; break;
            case 2: rows[0].goals_for++; rows[0].goals_against++; break;
            case 3: rows[0].away_goals++; break;
            case 4: rows[0].wins++; break;
            case 5: rows[0].away_wins++; break;
            case 6: rows[1].points = 1; break;
            case 7: rows[1].goals_for = 1; break;
            case 8: rows[1].goals_for = rows[1].goals_against = 1; break;
            case 9: rows[0].disciplinary_points--; break;
            case 10: rows[0].coefficient_milli = 200000; break;
            case 11: rows[0].coefficient_milli = rows[18].coefficient_milli; break;
            }
            CHECK(fm08_uefa_rank_table(rows, 36, games, out) && out[0] == 1001 && out[1] == 1019,
                "each Article18/D8 criterion independently outranks later coefficient preference");
        }
        reset(games); rows[0].disciplinary_points = -1;
        for (i = 0; i < 36; ++i) out[i] = -777;
        CHECK(!fm08_uefa_rank_table(rows, 36, games, out) && sentinel(out), "required unknown discipline never becomes zero or partial output");
        rows[0].points++;
        CHECK(fm08_uefa_rank_table(rows, 36, games, out) && out[0] == 1001,
            "unneeded discipline cannot block a ranking already decided by points");
        reset(games); rows[0].coefficient_milli = rows[18].coefficient_milli; rows[0].coefficient_tie_order = 0;
        for (i = 0; i < 36; ++i) out[i] = -777;
        CHECK(!fm08_uefa_rank_table(rows, 36, games, out) && sentinel(out), "unknown equal-coefficient ordering has no UID/name fallback");
        reset(games); rows[0].opponent_uids[0] = rows[0].opponent_uids[1];
        CHECK(!fm08_uefa_rank_table(rows, 36, games, out), "duplicate opponent cannot inflate collective points");
        reset(games); rows[0].opponent_uids[0] = 99999;
        CHECK(!fm08_uefa_rank_table(rows, 36, games, out), "foreign opponent rejected");
        reset(games); rows[0].opponent_uids[0] = rows[0].uid;
        CHECK(!fm08_uefa_rank_table(rows, 36, games, out), "self opponent rejected");
        reset(games); rows[0].uid = rows[1].uid;
        CHECK(!fm08_uefa_rank_table(rows, 36, games, out), "duplicate table club rejected");
        reset(games); rows[35].played--;
        CHECK(!fm08_uefa_rank_table(rows, 36, games, out), "incomplete final table rejected");
    }
    if (argc > 1 && frozen_seed_checks(argv[1])) return 1;
    printf("PASS %d modern ranking checks;6/8 games; owned x86 DLL, no FM process\n", checks);
    return 0;
}
