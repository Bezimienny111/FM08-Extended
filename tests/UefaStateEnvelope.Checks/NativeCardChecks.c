#include "Fm08UefaCards.h"
#include <stdio.h>
#include <string.h>

typedef unsigned char byte;
static byte stats[0x98 + 2 * 0x14C], players[2][23 * 0x5C];
static int checks;
#define CHECK(x, label) do { ++checks; if (!(x)) { printf("FAIL %s\n", label); return 1; } } while (0)
static void reset(void)
{
    int s, i;
    memset(stats, 0, sizeof stats); memset(players, 0, sizeof players);
    *(unsigned int *)stats = 0x01238B84;
    for (s = 0; s < 2; ++s) {
        byte *team = stats + 0x98 + s * 0x14C;
        team[0x0C] = 23;
        *(unsigned int *)team = 0x01586E44; *(void **)(team + 0xFC) = players[s];
        for (i = 0; i < 23; ++i) {
            byte *p = players[s] + i * 0x5C;
            *(unsigned int *)p = 0x015105F4;
            *(int *)(p + 8) = s * 100 + i;
        }
    }
}
int main(void)
{
    fm08_uefa_match_cards out, previous;
    int side, slot, scenario;
    for (side = 0; side < 2; ++side) for (slot = 0; slot < 23; ++slot) for (scenario = 0; scenario < 5; ++scenario) {
        byte *p;
        static const int expected[5] = {0, 1, 3, 3, 4};
        reset(); p = players[side] + slot * 0x5C;
        if (scenario == 1 || scenario == 4) p[0x21] = 1;
        if (scenario >= 2) p[0x22] = 1;
        if (scenario == 2 || scenario == 4) p[0x30] = 1;
        if (scenario == 3) p[0x21] = 2;
        CHECK(fm08_uefa_read_match_cards(stats, &out) && out.points[side] == expected[scenario]
            && out.points[1 - side] == 0 && out.players[0] == 23 && out.players[1] == 23,
            "every squad slot/side distinguishes no card, yellow, direct red, second yellow and yellow+direct red");
    }
    reset(); CHECK(fm08_uefa_read_match_cards(stats, &out), "full zero-card match has verified player coverage");
    memset(&out, 0xA5, sizeof out); previous = out;
    *(int *)(players[1] + 22 * 0x5C + 8) = 0;
    CHECK(!fm08_uefa_read_match_cards(stats, &out) && !memcmp(&out, &previous, sizeof out), "duplicate last player refuses without partial publication");
    reset(); *(int *)(players[1] + 22 * 0x5C + 8) = -1;
    CHECK(fm08_uefa_read_match_cards(stats, &out) && out.players[1] == 22, "unused empty squad slot is allowed");
    players[1][22 * 0x5C + 0x21] = 1;
    CHECK(!fm08_uefa_read_match_cards(stats, &out), "unbound player with a card is not silently ignored");
    reset(); players[0][0x21] = 2;
    CHECK(!fm08_uefa_read_match_cards(stats, &out), "second yellow without completed red flag refuses transitional frame");
    reset(); *(void **)(stats + 0x98 + 0xFC) = NULL;
    CHECK(!fm08_uefa_read_match_cards(stats, &out), "summary without full player data is not treated as zero cards");
    reset(); *(unsigned int *)stats = 0;
    CHECK(!fm08_uefa_read_match_cards(stats, &out), "unverified MATCH_STATS layout rejected");
    reset(); stats[0x98 + 0x0C] = 11; players[0][22 * 0x5C + 0x21] = 1;
    CHECK(fm08_uefa_read_match_cards(stats, &out) && out.players[0] == 11 && out.points[0] == 0,
        "allocated slots beyond native squad count do not contribute stale card data");
    printf("PASS %d exact card-reader checks;all23 slots both sides; owned x86 objects, not final FM events\n", checks);
    return 0;
}
