#include "Fm08UefaCards.h"
#include <string.h>

typedef unsigned char byte;

int __cdecl fm08_uefa_read_match_cards(const void *raw, fm08_uefa_match_cards *output)
{
    const byte *stats = (const byte *)raw;
    fm08_uefa_match_cards result;
    int people[46], n = 0, side, i, j;
    unsigned int root_vt;
    if (!stats || !output) return 0;
    root_vt = *(const unsigned int *)stats;
    if (root_vt != 0x01238B84 && root_vt != 0x01586E5C) return 0;
    memset(&result, 0, sizeof result);
    for (side = 0; side < 2; ++side) {
        const byte *team = stats + 0x98 + side * 0x14C;
        const byte *players;
        int count = (signed char)team[0x0C];
        if (*(const unsigned int *)team != 0x01586E44) return 0;
        if (count < 1 || count > 23) return 0;
        players = *(const byte *const *)(team + 0xFC);
        if (!players) return 0;
        for (i = 0; i < count; ++i) {
            const byte *p = players + i * 0x5C;
            unsigned int vt = *(const unsigned int *)p;
            int person = *(const int *)(p + 8), yellow = p[0x21], red = p[0x22] != 0;
            if (vt != 0x015105D8 && vt != 0x015105F4) return 0;
            if (person < 0) {
                if (yellow || red || p[0x30]) return 0;
                continue;
            }
            for (j = 0; j < n; ++j) if (people[j] == person) return 0;
            people[n++] = person; ++result.players[side];
            if (yellow > 2 || (!red && yellow == 2)) return 0;
            result.yellow[side] += yellow;
            if (!red) result.points[side] += yellow;
            else if (yellow != 2 && p[0x30]) {
                ++result.straight_red[side]; result.points[side] += yellow + 3;
            } else {
                ++result.second_yellow[side]; result.points[side] += 3;
            }
        }
        // Full squad data must exist on both sides. An empty reconstructed
        // summary is not proof of zero disciplinary points.
        if (!result.players[side]) return 0;
    }
    memcpy(output, &result, sizeof result); return 1;
}
