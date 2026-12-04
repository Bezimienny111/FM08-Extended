#include "Fm08UefaStage.h"
#include <string.h>

typedef unsigned char byte;
typedef void *(__fastcall *get_item)(void *list, void *unused, int index);

static int modern_comp(const void *comp)
{
    int uid;
    if (!comp) return 0;
    uid = *(const int *)((const byte *)comp + 0x14);
    return uid == 1301394 || uid == 1301396 || uid == 99000001;
}

static int completed(const byte *stage, const void *comp, const void *vtable)
{
    return stage && vtable && *(void *const *)stage == vtable && modern_comp(comp)
        && *(void *const *)(stage + 0x30) == comp && stage[0x20] == 1;
}

const void *__cdecl fm08_uefa_completed_dependency(const void *raw_target,const void *raw_stage,
    const void *comp_vtable,const void *league_vtable,const void *cup_vtable)
{
    const byte *target=raw_target,*stage=raw_stage,*source;const void *const *items;int index,year,uid;
    if(!target||!stage||!comp_vtable||!league_vtable||!cup_vtable
        ||*(const void *const *)target!=comp_vtable||!modern_comp(target)||stage[0x20]!=1)return NULL;
    source=*(const byte *const *)(stage+0x30);
    if(!source||source==target||*(const void *const *)source!=comp_vtable||!modern_comp(source))return NULL;
    year=*(const unsigned short *)(source+0xD8);uid=*(const int *)(source+0x14);
    if(year<1900||year>2200||*(const unsigned short *)(target+0xD8)!=year
        ||source[0xE9]!=(uid==1301394?21:22)||target[0xE9]!=(*(const int *)(target+0x14)==1301394?21:22))return NULL;
    index=stage[0x18];items=*(const void *const *const *)(source+0xD0);
    if(index>(uid==1301396?10:12)||source[0xD4]>13||index>=source[0xD4]||!items||items[index]!=stage
        ||*(const void *const *)stage!=(index==0?league_vtable:cup_vtable))return NULL;
    return source;
}

int __cdecl fm08_uefa_read_league_order(const void *raw, const void *comp,
    const void *vtable, int games, int *output)
{
    const byte *stage = (const byte *)raw, *rows, *rules;
    int uids[36], i, j, uid;
    if (!output || !completed(stage, comp, vtable) || stage[0x18] != 0 || stage[0x38] != 36) return 0;
    uid = *(const int *)((const byte *)comp + 0x14);
    if (games != (uid == 99000001 ? 6 : 8)) return 0;
    rows = *(const byte *const *)(stage + 0x34); rules = *(const byte *const *)(stage + 0x3C);
    if (!rows || !rules || rules[0x10] != games || rules[0x0B] != 36) return 0;
    for (i = 0; i < 36; ++i) {
        const byte *row = rows + i * 0x50;
        const byte *team = *(const byte *const *)row;
        if (!team || row[0x14] != games) return 0;
        uids[i] = *(const int *)(team + 0x14);
        if (uids[i] <= 0) return 0;
        for (j = 0; j < i; ++j) if (uids[i] == uids[j]) return 0;
    }
    // DD3330 invokes DD0B70 before final completion. This exports its native
    // order, NOT a claim that the remaining modern UEFA tiebreakers were applied.
    memcpy(output, uids, sizeof uids); return 1;
}

static int read_round_winners(const void *raw, const void *comp,
    const void *vtable, int expected_stage, const int *pairs, int count, int *output)
{
    const byte *stage = (const byte *)raw, *rules, *seats, *round, *ties;
    const byte *const *by_round;
    void **list_vt;
    int i, j, found, a, b, result[UEFA_QUALIFIER_MAX_TEAMS / 2], seen[UEFA_QUALIFIER_MAX_TEAMS / 2] = {0};
    if (!pairs || !output || count < 2 || count > UEFA_QUALIFIER_MAX_TEAMS || count % 2
        || !completed(stage, comp, vtable) || stage[0x18] != expected_stage) return 0;
    if (*(const short *)(stage + 0x3C) != count) return 0;
    rules = *(const byte *const *)(stage + 0x34); seats = *(const byte *const *)(stage + 0x38);
    by_round = *(const byte *const *const *)(stage + 0x40);
    // Each modern KO stage is a separate one-round CUP_STAGE. +14 is the
    // native round-list COUNT, not the final round's zero-based index.
    if (!rules || !seats || !by_round || rules[0x14] != 1 || !by_round[0]) return 0;
    list_vt = *(void ***)(rules + 0x0C);
    if (!list_vt || !list_vt[11]) return 0;
    round = ((get_item)list_vt[11])((void *)(rules + 0x0C), 0, 0);
    if (!round || *(const short *)(round + 0x2A) != count / 2) return 0;
    ties = by_round[0];
    for (i = 0; i < count; ++i) {
        if (pairs[i] <= 0) return 0;
        for (j = 0; j < i; ++j) if (pairs[i] == pairs[j]) return 0;
    }
    for (i = 0; i < count / 2; ++i) {
        const byte *tie = ties + i * 0x46, *first, *second;
        a = *(const short *)tie; b = *(const short *)(tie + 8);
        if (a < 0 || a >= count || b < 0 || b >= count || a == b || tie[0x10] > 1) return 0;
        first = *(const byte *const *)(seats + a * 8); second = *(const byte *const *)(seats + b * 8);
        if (!first || !second) return 0;
        a = *(const int *)(first + 0x14); b = *(const int *)(second + 0x14);
        found = -1;
        for (j = 0; j < count / 2; ++j) {
            if ((pairs[j * 2] == a && pairs[j * 2 + 1] == b)
                || (pairs[j * 2] == b && pairs[j * 2 + 1] == a)) { found = j; break; }
        }
        if (found < 0 || seen[found]++) return 0;
        result[found] = tie[0x10] == 0 ? a : b;
    }
    // Native tie order/seat orientation can differ. Publish in the canonical
    // bracket tie order after matching both participant UIDs, never by index.
    memcpy(output, result, (size_t)(count / 2) * sizeof(int)); return 1;
}

int __cdecl fm08_uefa_read_cup_winners(const void *raw, const void *comp,
    const void *vtable, const int *pairs, int count, int *output)
{
    const byte *stage = (const byte *)raw;
    if (!stage || stage[0x18] < 1 || stage[0x18] > 5
        || (count != 2 && count != 4 && count != 8 && count != 16)) return 0;
    return read_round_winners(stage, comp, vtable, stage[0x18], pairs, count, output);
}

int __cdecl fm08_uefa_read_qualifier_winners(const void *raw, const void *comp,
    const void *vtable, int expected_season, int expected_stage, const int *pairs, int count, int *output, int capacity)
{
    // Existing phase0 / knockout1..5 identities are reserved. The annual host
    // must supply its explicit qualifying-stage binding, never infer the round
    // from the cup UID or accept an old season's phase as an elimination round.
    if (!comp || expected_season < 1900 || expected_season > 2200
        || *(const unsigned short *)((const byte *)comp + 0xD8) != expected_season
        || expected_stage < 6 || expected_stage > 126 || capacity < count / 2) return 0;
    return read_round_winners(raw, comp, vtable, expected_stage, pairs, count, output);
}

int __cdecl fm08_uefa_read_league_statistics(const void *raw, const void *comp,
    const void *vtable, int games, const fm08_uefa_rank_row *seed, fm08_uefa_rank_row *out)
{
    const byte *rows;
    fm08_uefa_rank_row result[36];
    int uids[36], i, j, k;
    if (!seed || !out || !fm08_uefa_read_league_order(raw, comp, vtable, games, uids)) return 0;
    rows = *(const byte *const *)((const byte *)raw + 0x34);
    for (i = 0; i < 36; ++i) {
        const byte *row = rows + i * 0x50;
        for (j = 0; j < 36 && seed[j].uid != uids[i]; ++j) {}
        if (j == 36) return 0;
        for (k = j + 1; k < 36; ++k) if (seed[k].uid == uids[i]) return 0;
        result[i] = seed[j];
        result[i].played = row[0x14]; result[i].points = *(const short *)(row + 0x1E);
        result[i].goals_for = *(const unsigned short *)(row + 0x1A);
        result[i].goals_against = *(const unsigned short *)(row + 0x1C);
        result[i].away_goals = *(const unsigned short *)(row + 0x3A);
        result[i].wins = row[0x16]; result[i].away_wins = row[0x36];
    }
    memcpy(out, result, sizeof result); return 1;
}

int __cdecl fm08_uefa_apply_league_order(void *raw, const void *comp,
    const void *vtable, int games, const int *ranked)
{
    byte result[36 * 0x50], *rows;
    int uids[36], i, j, k;
    if (!ranked || !fm08_uefa_read_league_order(raw, comp, vtable, games, uids)) return 0;
    rows = *(byte **)((byte *)raw + 0x34);
    for (i = 0; i < 36; ++i) {
        for (k = 0; k < i; ++k) if (ranked[k] == ranked[i]) return 0;
        for (j = 0; j < 36 && uids[j] != ranked[i]; ++j) {}
        if (j == 36) return 0;
        memcpy(result + i * 0x50, rows + j * 0x50, 0x50);
        result[i * 0x50 + 4] = (byte)i;
    }
    memcpy(rows, result, sizeof result); return 1;
}

int __cdecl fm08_uefa_read_domestic_table(const void *raw, int expected_uid, int season,
    const void *comp_vtable, const void *stats_vtable, const void *rows_vtable,
    void *database, uefa_team_lookup lookup, int *output, int capacity)
{
    const byte *comp = (const byte *)raw, *stats, *const *rows;
    const byte *seen[UEFA_QUALIFIER_MAX_TEAMS];
    int uids[UEFA_QUALIFIER_MAX_TEAMS], keys[UEFA_QUALIFIER_MAX_TEAMS];
    int count, i, j;
    if (!comp || !output || !database || !lookup || !comp_vtable || !stats_vtable || !rows_vtable
        || expected_uid <= 0 || season < 1900 || season > 2200 || capacity < 1
        || *(const void *const *)comp != comp_vtable
        || *(const int *)(comp + 0x14) != expected_uid
        || *(const unsigned short *)(comp + 0xD8) != season
        || comp[0xE9] != 0 || comp[0xE4] != 1) return 0;
    stats = *(const byte *const *)(comp + 0xE0);
    if (!stats || *(const void *const *)stats != stats_vtable
        || *(const void *const *)(stats + 8) != comp
        || *(const void *const *)(stats + 0x2C) != rows_vtable) return 0;
    count = *(const short *)(stats + 0x34);
    if (count < 1 || count > UEFA_QUALIFIER_MAX_TEAMS || count > capacity
        || count > *(const short *)(stats + 0x38)) return 0;
    rows = *(const byte *const *const *)(stats + 0x30);
    if (!rows) return 0;
    for (i = 0; i < count; ++i) {
        const byte *row = rows[i], *team;
        if (!row || !(team = *(const byte *const *)row)) return 0;
        uids[i] = *(const int *)(team + 0x14);
        keys[i] = (int)*(const signed char *)(row + 0x1A);
        if (uids[i] <= 0 || keys[i] < 0 || keys[i] > count
            || lookup(database, NULL, uids[i]) != team) return 0;
        for (j = 0; j < i; ++j) if (seen[j] == row || uids[i] == uids[j]) return 0;
        seen[i] = row;
    }
    // Sort only our copies. The stock function changes a shared sort mode and
    // qsorts the live row pointers; a read-only observer must do neither.
    for (i = 1; i < count; ++i) {
        int uid = uids[i], key = keys[i];
        for (j = i; j > 0 && (keys[j-1] > key || (keys[j-1] == key && uids[j-1] > uid)); --j) {
            keys[j] = keys[j-1]; uids[j] = uids[j-1];
        }
        keys[j] = key; uids[j] = uid;
    }
    memcpy(output, uids, (size_t)count * sizeof(int)); return count;
}
