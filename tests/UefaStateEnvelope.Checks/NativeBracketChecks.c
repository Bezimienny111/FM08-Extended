#include "Fm08UefaBracket.h"
#include <stdio.h>
#include <string.h>

static int checks;
#define CHECK(x, message) do { ++checks; if (!(x)) { printf("FAIL %s\n", message); return 1; } } while (0)

int main(void)
{
    static const int cups[] = {1301394, 1301396, 99000001};
    static const int ends[] = {8, 16, 20, 22, 23};
    int ids[36], wins[23], out[16], i, cup, round, k;
    unsigned int bits;
    fm08_uefa_bracket p, bad, sentinel;
    for (i = 0; i < 36; ++i) ids[i] = 1001 + i;
    memset(&sentinel, 0x5a, sizeof sentinel);
    for (cup = 0; cup < 3; ++cup) {
        CHECK(fm08_uefa_bracket_build(cups[cup], ids, 36, 0, &p), "build three cup brackets");
        CHECK(p.ties[0].first_home.value == 1021 && p.ties[0].first_away.value == 1011
            && p.ties[1].first_home.value == 1019 && p.ties[1].first_away.value == 1013
            && p.ties[2].first_home.value == 1023 && p.ties[2].first_away.value == 1009
            && p.ties[3].first_home.value == 1017 && p.ties[3].first_away.value == 1015,
            "official silver playoff rank bands");
        CHECK(p.ties[8].first_away.value == 1005 && p.ties[9].first_away.value == 1003
            && p.ties[10].first_away.value == 1007 && p.ties[11].first_away.value == 1001,
            "official silver R16 bye paths");
        CHECK(p.ties[22].first_home.kind == UEFA_SIDE_WINNER && p.ties[22].first_home.value == 20
            && p.ties[22].first_away.value == 21 && p.ties[22].legs == 1, "silver nominal home in final");
        for (bits = 0; bits < 4096u; ++bits) {
            if (!fm08_uefa_bracket_build(cups[cup], ids, 36, bits, &p)) return 2;
            memset(wins, 0, sizeof wins);
            for (round = 0; round < 5; ++round) {
                int start = round ? ends[round - 1] : 0;
                if (!fm08_uefa_bracket_round(&p, round, wins, start, out, (ends[round] - start) * 2)) return 3;
                for (k = start; k < ends[round]; ++k) {
                    // Upsets in every PO/R16: lower-ranked entrants take all
                    // top-eight paths, which must retain their original seed.
                    wins[k] = out[(k - start) * 2];
                    if (wins[k] <= 1008 || wins[k] > 1024) return 4;
                }
            }
            if (p.ties[16].inherited_seed < 3 || p.ties[16].inherited_seed > 4
                || p.ties[17].inherited_seed < 1 || p.ties[17].inherited_seed > 2
                || p.ties[20].inherited_seed < 1 || p.ties[20].inherited_seed > 2) return 5;
        }
        CHECK(bits == 4096u, "all4096 pair decisions and upset paths remain valid");
        CHECK(fm08_uefa_bracket_build(cups[cup], ids, 36, 0, &p), "restore fixture plan");
        memset(wins, 0, sizeof wins); wins[0] = ids[35];
        memset(out, 0x5a, sizeof out);
        CHECK(!fm08_uefa_bracket_round(&p, 1, wins, 8, out, 16) && out[0] == 0x5a5a5a5a,
            "nonparticipant winner refused before publication");
        bad = p; bad.ties[8].first_away.value = ids[8];
        CHECK(!fm08_uefa_bracket_round(&bad, 0, NULL, 0, out, 16), "tampered restored bracket refused");
        CHECK(!fm08_uefa_bracket_round(&p, 2, wins, 8, out, 8), "incomplete earlier rounds refused");
    }
    p = sentinel; ids[35] = ids[0];
    CHECK(!fm08_uefa_bracket_build(cups[0], ids, 36, 0, &p) && !memcmp(&p, &sentinel, sizeof p),
        "duplicate entrants refused without partial output");
    ids[35] = 1036;
    CHECK(!fm08_uefa_bracket_build(cups[0], ids, 36, 4096, &p), "unknown decision bits refused");
    CHECK(!fm08_uefa_bracket_build(1301398, ids, 36, 0, &p), "Intertoto cannot use modern bracket");
    printf("PASS %d checks; 4096 draw combinations x3 cups x5 rounds, all-upset propagation\n", checks);
    return 0;
}
