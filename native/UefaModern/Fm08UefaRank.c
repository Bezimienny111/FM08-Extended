#include "Fm08UefaRank.h"
#include <string.h>

static int desc(int a, int b) { return a > b ? -1 : a < b ? 1 : 0; }
static int compare(const fm08_uefa_rank_row *a, const fm08_uefa_rank_row *b,
    const int *agg_a, const int *agg_b, int *missing)
{
    int d, k;
    int ka[9] = {a->points, a->goals_for - a->goals_against, a->goals_for,
        a->away_goals, a->wins, a->away_wins, agg_a[0], agg_a[1], agg_a[2]};
    int kb[9] = {b->points, b->goals_for - b->goals_against, b->goals_for,
        b->away_goals, b->wins, b->away_wins, agg_b[0], agg_b[1], agg_b[2]};
    for (k = 0; k < 9; ++k) if ((d = desc(ka[k], kb[k])) != 0) return d;
    if (a->disciplinary_points < 0 || b->disciplinary_points < 0) { *missing = 1; return 0; }
    if ((d = desc(b->disciplinary_points, a->disciplinary_points)) != 0) return d;
    if ((d = desc(a->coefficient_milli, b->coefficient_milli)) != 0) return d;
    // D.8 supplies the coefficient ordering (annual history, association and
    // domestic position). The first-season published UEFA order is a frozen
    // input; this code does not invent historical season coefficients.
    if (a->coefficient_tie_order <= 0 || b->coefficient_tie_order <= 0
        || a->coefficient_tie_order == b->coefficient_tie_order) { *missing = 1; return 0; }
    return desc(b->coefficient_tie_order, a->coefficient_tie_order);
}

int __cdecl fm08_uefa_rank_table(const fm08_uefa_rank_row *rows, int count,
    int games, int *output)
{
    int aggregates[36][3] = {{0}}, order[36], ranked[36], missing = 0;
    int i, j, k, opponent, d, at;
    if (!rows || !output || count != 36 || (games != 6 && games != 8)) return 0;
    for (i = 0; i < count; ++i) {
        const fm08_uefa_rank_row *r = &rows[i];
        if (r->uid <= 0 || r->played != games || r->points < -1000 || r->points > 1000
            || r->goals_for < 0 || r->goals_for > 65535 || r->goals_against < 0 || r->goals_against > 65535
            || r->away_goals < 0 || r->away_goals > r->goals_for
            || r->wins < 0 || r->wins > games || r->away_wins < 0 || r->away_wins > r->wins
            || r->disciplinary_points < -1 || r->disciplinary_points > 1000000
            || r->coefficient_milli < 0 || r->coefficient_tie_order < 0) return 0;
        for (j = 0; j < i; ++j) if (rows[j].uid == r->uid) return 0;
        order[i] = i;
    }
    for (i = 0; i < count; ++i) for (k = 0; k < games; ++k) {
        opponent = rows[i].opponent_uids[k];
        if (opponent == rows[i].uid) return 0;
        for (j = 0; j < k; ++j) if (opponent == rows[i].opponent_uids[j]) return 0;
        for (j = 0; j < count && opponent != rows[j].uid; ++j) {}
        if (j == count) return 0;
        // A complete league-phase graph must be symmetric.
        for (at = 0; at < games && rows[j].opponent_uids[at] != rows[i].uid; ++at) {}
        if (at == games) return 0;
        aggregates[i][0] += rows[j].points;
        aggregates[i][1] += rows[j].goals_for - rows[j].goals_against;
        aggregates[i][2] += rows[j].goals_for;
    }
    // Compare every pair once before publishing so unavailable disciplinary or
    // coefficient tie data cannot be hidden by an incidental sort traversal.
    for (i = 0; i < count; ++i) for (j = 0; j < i; ++j)
        (void)compare(&rows[i], &rows[j], aggregates[i], aggregates[j], &missing);
    if (missing) return 0;
    for (i = 1; i < count; ++i) {
        at = order[i]; j = i;
        while (j > 0) {
            d = compare(&rows[at], &rows[order[j - 1]], aggregates[at], aggregates[order[j - 1]], &missing);
            if (d >= 0) break;
            order[j] = order[j - 1]; --j;
        }
        order[j] = at;
    }
    if (missing) return 0;
    for (i = 0; i < count; ++i) ranked[i] = rows[order[i]].uid;
    memcpy(output, ranked, sizeof ranked); return 1;
}
