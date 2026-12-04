/* FM08 project fork of OpenFM compdraw.c, snapshot 3b52c1a.
 * Original source is preserved in reference/OpenFM2007_20261117.
 * The original search is retained under fm08_uefa_reference_search. Approved
 * 36-team phases dispatch BEFORE RNG to Fm08UefaCountryPattern.inc: enumerate
 * valid country masks, solve exact cover, then assign shuffled club identities.
 * Same constraints and independent verifier; bounded preparation and cover,
 * one shuffle and no retry. See COUNTRY_PATTERN_DRAW_20261120.md.
 * Reference source SHA256: 85237357c957eef1ec9b93315b0e5d427512426a380591b68964181b5640c68d */
// League-phase / group draw (1.5.1 T19), see compdraw.h. Sources per choice (docs/ops/comp_data.md "League-phase draw"):
// - pots: entrants sorted holder first, club coefficient desc, uid asc; pot p = sorted block p, slot = list index (FM27
//   FUN_181e28c10 :5542-5611, R1.5.1-040; FM07 holder-first pots FUN_00CD1640 / sort FUN_00CBF580, as
//   comphost_generic.c set_pots); the holder flag only from the record (eur_access `slot holder`, fm27:0x18298359e).
// - association limits: own as FM07's group draw refuses the same nation (FUN_00CD2BE0, text_00cd0000.c:1496-1507); other from
//   the record (UCL Art 16.02, R1.5.1-012).
// - dead ends: FM07 restarts the whole draw, unbounded (FUN_00CD2BE0 :1670-1681); here a backtracking search under one step
//   budget that refuses when spent (Art 16.03 alternative conditions, cross-check only).
// - RNG: the caller's callback (the game's FUN_00DCEDB0 on 0x01842338, as FUN_00CD2BE0 at 0x00CD2E75); none here.
#include "compdraw.h"
#include <string.h>

#define MS COMPLG_DRAW_MAXSLOTS
#define MAXT 256 // entrants of one draw (groups x slots)
#define ALL_LINES 0x3F

static int plan_v(const complg_draw_t *d, int r, int t)
{
	return d->plan[r * MS + t];
}
static int plan_o(const complg_draw_t *d, int r, int t) // the 0-based opponent slot
{
	int v = d->plan[r * MS + t];
	return (v < 0 ? -v : v) - 1;
}

// row r: every |v| in 1..slots, not the slot itself, the opponent's cell points back with the opposite sign
static int row_matching(const complg_draw_t *d, int r)
{
	int t;
	for (t = 0; t < d->slots; t++) {
		int v = plan_v(d, r, t), o = (v < 0 ? -v : v) - 1;
		if (o < 0 || o >= d->slots || o == t || plan_v(d, r, o) != (v > 0 ? -(t + 1) : t + 1))
			return 0;
	}
	return 1;
}

// P consecutive equal slot blocks where every slot meets k = rows / P opponents per block (k <= block - 1); *h the positive
// count per slot and block when one value, else -1
static int plan_pots(const complg_draw_t *d, int p, int *h)
{
	int S = d->slots, R = d->rows, b, k, t, q, r, hh = -2;
	if (p < 1 || S % p || R % p || (k = R / p) > (b = S / p) - 1)
		return 0;
	for (t = 0; t < S; t++)
		for (q = 0; q < p; q++) {
			int c = 0, pos = 0;
			for (r = 0; r < R; r++)
				if (plan_o(d, r, t) / b == q) {
					c++;
					pos += plan_v(d, r, t) > 0;
				}
			if (c != k)
				return 0;
			hh = hh == -2 ? pos : hh == pos ? hh : -1;
		}
	*h = hh;
	return 1;
}

// per-slot home count (-1 when it differs by slot), longest same-sign run, slots with both signs in the first / last w rows
static void plan_days(const complg_draw_t *d, int *home, int *run, int wf, int *first, int wl, int *last)
{
	int t, r;
	*home = -2, *run = 0, *first = 0, *last = 0;
	for (t = 0; t < d->slots; t++) {
		int h = 0, cur = 0, fp = 0, fn = 0, lp = 0, ln = 0;
		for (r = 0; r < d->rows; r++) {
			int pos = plan_v(d, r, t) > 0;
			h += pos;
			cur = r && pos == (plan_v(d, r - 1, t) > 0) ? cur + 1 : 1;
			if (cur > *run)
				*run = cur;
			if (r < wf)
				pos ? fp++ : fn++;
			if (r >= d->rows - wl)
				pos ? lp++ : ln++;
		}
		*home = *home == -2 ? h : *home == h ? h : -1;
		*first += fp && fn;
		*last += lp && ln;
	}
}

int compdraw_check(const complg_draw_t *d, complg_log_t log)
{
	int ok = 1, r, p, best = 0, bh = 0, h, home, run, first, last;
	if (!d) {
		log("draw: refused: the stage has no draw record (no `phase plan` / `phase draw` lines)");
		return 0;
	}
#define NO(...) (log(__VA_ARGS__), ok = 0)
	if ((d->have & ALL_LINES) != ALL_LINES)
		NO("draw %d stage %d refused: `phase draw` lines missing (have 0x%X of 0x3F: groups 1, pots 2, days 4, seed 8, association 16, "
		   "deadlock 32)", d->uid, d->stage, d->have);
	if (d->rows < 1 || d->slots < 2) {
		NO("draw %d stage %d refused: plan of %d rows x %d slots", d->uid, d->stage, d->rows, d->slots);
		return 0;
	}
	for (r = 0; r < d->rows; r++)
		if (!row_matching(d, r))
			NO("draw %d stage %d refused: plan row %d is not a perfect matching (|v| 1-based, the opponent points back, opposite signs)",
				d->uid, d->stage, r);
	if (!ok)
		return 0;
	if (d->groups < 1 || d->groups * d->slots != d->teams)
		NO("draw %d stage %d refused: groups %d x %d slots is not the stage's %d teams", d->uid, d->stage, d->groups, d->slots, d->teams);
	for (p = 1; p <= d->slots; p++)
		if (plan_pots(d, p, &h))
			best = p, bh = h;
	if (d->pots * d->block != d->slots)
		NO("draw %d stage %d refused: pots %d x block %d is not the plan's %d slots", d->uid, d->stage, d->pots, d->block, d->slots);
	if (!best || d->pots != best || d->block != d->slots / best || d->per_pot != d->rows / best || d->split != bh)
		NO("draw %d stage %d refused: `phase draw pots %d block %d per_pot %d split %d` is not the plan's pots %d block %d per_pot %d "
		   "split %d (split -1 = differs by slot)", d->uid, d->stage, d->pots, d->block, d->per_pot, d->split, best,
			best ? d->slots / best : 0, best ? d->rows / best : 0, bh);
	if (d->per_pot > d->block - 1)
		NO("draw %d stage %d refused: per_pot %d > block %d - 1 (a slot meets its own pot)", d->uid, d->stage, d->per_pot, d->block);
	if (d->first_w < 1 || d->first_w > d->rows || d->last_w < 1 || d->last_w > d->rows) {
		NO("draw %d stage %d refused: days windows first %d / last %d outside 1..%d rows", d->uid, d->stage, d->first_w, d->last_w,
			d->rows);
		return 0;
	}
	plan_days(d, &home, &run, d->first_w, &first, d->last_w, &last);
	if (home < 0 || home != d->home || run != d->run || first != d->first || last != d->last)
		NO("draw %d stage %d refused: `phase draw days home %d run %d first %d %d last %d %d` is not the plan's home %d run %d first %d "
		   "last %d (home -1 = differs by slot)", d->uid, d->stage, d->home, d->run, d->first_w, d->first, d->last_w, d->last, home, run,
			first, last);
	if (d->own < 0 || d->other < -1 || (d->other == 0 && d->own < d->rows))
		NO("draw %d stage %d refused: limits own %d other %d: no entrant mix meets them (%d opponents per entrant)", d->uid, d->stage,
			d->own, d->other, d->rows);
#undef NO
	return ok;
}

// ------------------------------------------------------------------------------------------------ the search
typedef struct {
	const complg_draw_t *d;
	const compdraw_team_t *t;
	int team[MS]; // slot of the group -> entrant index, -1 empty
	char *used; // by entrant index
} srch_t;

// the filled opponents of slot x keep its limits: own association <= own, any other <= other (-1 none)
static int slot_ok(const srch_t *s, int x)
{
	const complg_draw_t *d = s->d;
	int r, r2, nx;
	if (s->team[x] < 0)
		return 1;
	nx = s->t[s->team[x]].nation;
	for (r = 0; r < d->rows; r++) {
		int u = plan_o(d, r, x), na, c = 0;
		if (s->team[u] < 0)
			continue;
		na = s->t[s->team[u]].nation;
		for (r2 = 0; r2 < d->rows; r2++) {
			int u2 = plan_o(d, r2, x);
			c += s->team[u2] >= 0 && s->t[s->team[u2]].nation == na;
		}
		if (na == nx ? c > d->own : d->other >= 0 && c > d->other)
			return 0;
	}
	return 1;
}

// slot x (filled) and every opponent slot of it keep their limits
static int fits(const srch_t *s, int x)
{
	int r;
	if (!slot_ok(s, x))
		return 0;
	for (r = 0; r < s->d->rows; r++)
		if (!slot_ok(s, plan_o(s->d, r, x)))
			return 0;
	return 1;
}

// one level of the search: the empty slot with the fewest fitting unused entrants of its pot (lowest slot on a tie) and those
// entrants in the pot's drawn order
typedef struct {
	int x, nc, i, c[MS];
} frame_t;

// Kuhn's augmenting path: pot slot k (of the pot's empty slots) to a member index, over the fit masks
static int augment(const unsigned __int64 *mask, int k, int *owner, unsigned __int64 *seen)
{
	int i;
	for (i = 0; i < 64; i++)
		if ((mask[k] >> i & 1) && !(*seen >> i & 1)) {
			*seen |= (unsigned __int64)1 << i;
			if (owner[i] < 0 || augment(mask, owner[i], owner, seen)) {
				owner[i] = k;
				return 1;
			}
		}
	return 0;
}

// the next frame: 0 on a dead end (an empty slot with no fitting entrant, or a pot whose empty slots cannot all get one; forward
// checking, deterministic)
static int next_frame(srch_t *s, int *const *ord, frame_t *f)
{
	const complg_draw_t *d = s->d;
	unsigned __int64 mask[MS];
	int x, i, p, best = MS + 1, B = d->block;
	for (x = 0; x < d->slots; x++) {
		int cnt = 0;
		mask[x] = 0;
		if (s->team[x] >= 0)
			continue;
		for (i = 0; i < B; i++) {
			int c = ord[x / B][i];
			if (s->used[c])
				continue;
			s->team[x] = c;
			if (fits(s, x))
				mask[x] |= (unsigned __int64)1 << i, cnt++;
			s->team[x] = -1;
		}
		if (!cnt)
			return 0;
        { int a,b,unique=0;
          for(a=0;a<B;a++) if(mask[x] >> a & 1) {
             for(b=0;b<a;b++) if((mask[x] >> b & 1) && s->t[ord[x/B][a]].nation==s->t[ord[x/B][b]].nation) break;
             if(b==a) unique++;
          }
          if(unique<best) best=unique, f->x=x;
        }
	}
	for (p = 0; p < d->pots; p++) {
		unsigned __int64 pm[MS];
		int owner[64], k = 0, m = 0;
		for (x = p * B; x < (p + 1) * B; x++)
			if (s->team[x] < 0)
				pm[k++] = mask[x];
		for (i = 0; i < 64; i++)
			owner[i] = -1;
		for (i = 0; i < k; i++) {
			unsigned __int64 seen = 0;
			m += augment(pm, i, owner, &seen);
		}
		if (m < k)
			return 0;
	}
	for (i = 0, f->nc = 0; i < B; i++)
		if (mask[f->x] >> i & 1) {
            int z, c = ord[f->x / B][i];
            for(z=0;z<f->nc;z++) if(s->t[f->c[z]].nation == s->t[c].nation) break;
            if(z==f->nc) f->c[f->nc++] = c;
        }
    { int a,b; for(a=1;a<f->nc;a++) {
        int c=f->c[a],score=0,z;
        for(z=0;z<d->slots;z++) if(!s->used[z] && s->t[z].nation==s->t[c].nation) score++;
        for(b=a;b>0;b--) {
            int prev=0; for(z=0;z<d->slots;z++) if(!s->used[z] && s->t[z].nation==s->t[f->c[b-1]].nation) prev++;
            if(prev>=score) break;
            f->c[b]=f->c[b-1];
        }
        f->c[b]=c;
    }}
	f->i = 0;
	return 1;
}

// a precedes b in the seeding order (holder first, coefficient desc, uid asc)
static int seeds_before(const compdraw_team_t *t, int a, int b, int hold)
{
	int ha = hold && t[a].uid == hold, hb = hold && t[b].uid == hold;
	if (ha != hb)
		return ha;
	if (t[a].coef != t[b].coef)
		return t[a].coef > t[b].coef;
	return t[a].uid < t[b].uid;
}

// counting bounds no placement can beat (checked before the search, so a mix that cannot be drawn is refused at once): per
// association A of the group, its clubs need at least rows - own opponents outside A each, and a club outside A meets at most
// `other` of A; per pot pair (p, q), A's clubs of pot p need at least k - min(k, own) opponents outside A from pot q, and each
// club outside A in pot q meets at most min(k, other) of A from pot p. sorted: the group's entrants in seeding order (pot = index / B)
static int counts_ok(const complg_draw_t *d, const compdraw_team_t *t, const int *sorted, int g, complg_log_t log)
{
	int S = d->slots, B = d->block, R = d->rows, k = d->per_pot, i, j, p, q;
	int ko = k < d->own ? k : d->own, kx = d->other < 0 || d->other > k ? k : d->other;
	for (i = 0; i < S; i++) {
		int na = t[sorted[i]].nation, m = 0, c[MS] = {0};
		for (j = 0; j < S; j++)
			if (t[sorted[j]].nation == na) {
				if (j < i)
					break; // A counted at its first club
				m++;
				c[j / B]++;
			}
		if (j < S)
			continue;
		if (d->other >= 0 && m * (R - (d->own < R ? d->own : R)) > d->other * (S - m)) {
			log("draw %d stage %d refused: association %d has %d of %d clubs in group %d: they need %d opponents from other "
				"associations, at most %d x %d exist", d->uid, d->stage, na, m, S, g, m * (R - (d->own < R ? d->own : R)), d->other, S - m);
			return 0;
		}
		for (p = 0; p < d->pots; p++)
			for (q = 0; q < d->pots; q++)
				if (c[p] * (k - ko) > (B - c[q]) * kx) {
					log("draw %d stage %d refused: association %d has %d clubs in pot %d and %d in pot %d (group %d): they need %d "
						"opponents from pot %d outside it, at most %d x %d exist", d->uid, d->stage, na, c[p], p + 1, c[q], q + 1, g,
						c[p] * (k - ko), q + 1, B - c[q], kx);
					return 0;
				}
	}
	return 1;
}

int fm08_uefa_reference_search(const complg_draw_t *d, const compdraw_team_t *t, int n, int holder_uid, compdraw_rnd_t rnd, void *ctx,
	int *slot, int *steps, complg_log_t log)
{
	static int ord[MS][MS]; // pot p's members in drawn order (one group at a time)
	static frame_t fr[MS + 1];
	int *rows[MS];
	int g, i, j, x, st = 0, S, B, hold, depth;
	char used[MAXT];
	srch_t s;
	if (steps)
		*steps = 0;
	if (!compdraw_check(d, log))
		return 0;
	S = d->slots, B = d->block, hold = d->holder ? holder_uid : 0;
	if (!t || !slot || !rnd || n != d->groups * S || n > MAXT) {
		log("draw %d stage %d refused: %d entrants for %d groups x %d slots (at most %d)", d->uid, d->stage, n, d->groups, S, MAXT);
		return 0;
	}
	for (i = 0; i < n; i++)
		for (j = i + 1; j < n; j++)
			if (t[i].uid == t[j].uid) {
				log("draw %d stage %d refused: entrant uid %d twice", d->uid, d->stage, t[i].uid);
				return 0;
			}
	memset(used, 0, sizeof used);
	s.d = d, s.t = t, s.used = used;
	for (g = 0; g < d->groups; g++) {
		int sorted[MS], k;
		for (i = 0; i < S; i++) { // insertion sort of the group's entrants by the seeding order
			int e = g * S + i;
			for (k = i; k > 0 && seeds_before(t, e, sorted[k - 1], hold); k--)
				sorted[k] = sorted[k - 1];
			sorted[k] = e;
		}
		if (!counts_ok(d, t, sorted, g, log))
			return 0;
		for (i = 0; i < d->pots; i++) { // each pot's order: Fisher-Yates over rnd
			memcpy(ord[i], sorted + i * B, (size_t)B * sizeof(int));
			for (k = B - 1; k > 0; k--) {
				int r = rnd(ctx, k + 1), tmp;
				if (r < 0 || r > k) {
					log("draw %d stage %d refused: the RNG returned %d for [0, %d)", d->uid, d->stage, r, k + 1);
					return 0;
				}
				tmp = ord[i][k], ord[i][k] = ord[i][r], ord[i][r] = tmp;
			}
			rows[i] = ord[i];
		}
		for (x = 0; x < S; x++)
			s.team[x] = -1;
		// depth-first: per level the most constrained empty slot, its entrants in drawn order; a dead end undoes the level's
		// entrant and tries its next; no level left -> no assignment; one budget over all levels and groups
		depth = next_frame(&s, rows, &fr[0]) ? 0 : -1;
		while (depth >= 0) {
			frame_t *f = &fr[depth];
			int c;
			if (f->i > 0 && s.team[f->x] >= 0) // the level's last entrant failed below: undo it
				used[s.team[f->x]] = 0, s.team[f->x] = -1;
			if (f->i >= f->nc) {
				depth--;
				continue;
			}
			c = f->c[f->i++];
			if (++st > COMPDRAW_STEP_BUDGET) {
				log("draw %d stage %d refused: step budget %d spent (group %d, %d of %d slots filled)", d->uid, d->stage, COMPDRAW_STEP_BUDGET,
					g, depth, S);
				if (steps)
					*steps = st - 1;
				return 0;
			}
			s.team[f->x] = c;
			used[c] = 1;
			if (depth + 1 == S)
				break;
			if (next_frame(&s, rows, &fr[depth + 1]))
				depth++;
		}
		if (depth < 0) {
			log("draw %d stage %d refused: no assignment meets the association limits (group %d, %d steps)", d->uid, d->stage, g, st);
			if (steps)
				*steps = st;
			return 0;
		}
		for (x = 0; x < S; x++)
			slot[g * S + x] = s.team[x];
	}
	if (steps)
		*steps = st;
	return 1;
}

// ------------------------------------------------------------------------------------------------ the checker
int compdraw_verify(const complg_draw_t *d, const compdraw_team_t *t, int n, int holder_uid, const int *slot, complg_log_t log)
{
	int ok = 1, S, B, R, G, x, y, r, i, q, hold, seen[MAXT], bad[8] = {0};
	if (!d || !t || !slot || d->slots < 2 || d->rows < 1 || d->block < 1 || d->groups < 1) {
		log("draw verify: no record, entrants or slots");
		return 0;
	}
	S = d->slots, B = d->block, R = d->rows, G = d->groups, hold = d->holder ? holder_uid : 0;
	if (n != G * S || n > MAXT) {
		log("draw %d stage %d verify: %d entrants for %d groups x %d slots", d->uid, d->stage, n, G, S);
		return 0;
	}
	for (r = 0; r < R; r++)
		for (x = 0; x < S; x++) {
			int v = plan_v(d, r, x), o = (v < 0 ? -v : v) - 1;
			if (o < 0 || o >= S || o == x || plan_v(d, r, o) != (v > 0 ? -(x + 1) : x + 1)) {
				log("draw %d stage %d verify: plan row %d slot %d: %d is not a matching pair", d->uid, d->stage, r, x, v);
				return 0;
			}
		}
	memset(seen, 0, sizeof seen);
	for (x = 0; x < n; x++) {
		if (slot[x] < 0 || slot[x] >= n || seen[slot[x]]++) {
			log("draw %d stage %d verify: stage row %d holds entrant %d (out of range or twice)", d->uid, d->stage, x, slot[x]);
			return 0;
		}
		for (y = 0; y < n; y++)
			if (y != x && t[y].uid == t[x].uid) {
				log("draw %d stage %d verify: entrant uid %d twice", d->uid, d->stage, t[x].uid);
				return 0;
			}
	}
	for (x = 0; x < n; x++) {
		int e = slot[x], g = x / S, l = x % S, rank = 0, h = 0, run = 0, cur = 0, fp = 0, fn = 0, lp = 0, ln = 0;
		int per[MS], pos[MS], own = 0;
		if (e / S != g && !bad[0]++)
			log("draw %d stage %d verify: entrant %d (uid %d, group %d) in group %d", d->uid, d->stage, e, t[e].uid, e / S, g);
		for (y = g * S; y < (g + 1) * S; y++) // seeding rank in the group, counted (not sorted)
			if (y != e) {
				int hy = hold && t[y].uid == hold, he = hold && t[e].uid == hold;
				rank += hy != he ? hy : t[y].coef != t[e].coef ? t[y].coef > t[e].coef : t[y].uid < t[e].uid;
			}
		if (rank / B != l / B && !bad[1]++)
			log("draw %d stage %d verify: uid %d (seeding rank %d, pot %d) on slot %d of pot %d", d->uid, d->stage, t[e].uid, rank,
				rank / B, l, l / B);
		memset(per, 0, sizeof per);
		memset(pos, 0, sizeof pos);
		for (r = 0; r < R; r++) {
			int v = plan_v(d, r, l), o = g * S + (v < 0 ? -v : v) - 1, oe = slot[o], same = 0, r2;
			h += v > 0;
			cur = r && (v > 0) == (plan_v(d, r - 1, l) > 0) ? cur + 1 : 1;
			run = cur > run ? cur : run;
			if (r < d->first_w)
				v > 0 ? fp++ : fn++;
			if (r >= R - d->last_w)
				v > 0 ? lp++ : ln++;
			if (oe / S != e / S && !bad[0]++)
				log("draw %d stage %d verify: uid %d meets uid %d of another group", d->uid, d->stage, t[e].uid, t[oe].uid);
			if (t[oe].nation == t[e].nation)
				own++;
			for (r2 = 0; r2 < R; r2++) {
				int v2 = plan_v(d, r2, l);
				same += t[slot[g * S + (v2 < 0 ? -v2 : v2) - 1]].nation == t[oe].nation;
			}
			if (t[oe].nation != t[e].nation && d->other >= 0 && same > d->other && !bad[2]++)
				log("draw %d stage %d verify: uid %d meets %d clubs of association %d (limit %d)", d->uid, d->stage, t[e].uid, same,
					t[oe].nation, d->other);
			q = ((v < 0 ? -v : v) - 1) / B;
			per[q]++;
			pos[q] += v > 0;
		}
		if (own > d->own && !bad[3]++)
			log("draw %d stage %d verify: uid %d meets %d clubs of its own association %d (limit %d)", d->uid, d->stage, t[e].uid, own,
				t[e].nation, d->own);
		if ((h != d->home || run > d->run) && !bad[4]++)
			log("draw %d stage %d verify: uid %d has %d home matches (want %d), a run of %d (at most %d)", d->uid, d->stage, t[e].uid, h,
				d->home, run, d->run);
		for (q = 0; q < d->pots; q++)
			if ((per[q] != d->per_pot || (d->split >= 0 && pos[q] != d->split)) && !bad[5]++)
				log("draw %d stage %d verify: uid %d meets %d of pot %d, %d at home (want %d, %d)", d->uid, d->stage, t[e].uid, per[q], q,
					pos[q], d->per_pot, d->split);
		bad[6] += fp && fn;
		bad[7] += lp && ln;
	}
	if (bad[6] != G * d->first || bad[7] != G * d->last) {
		log("draw %d stage %d verify: %d / %d entrants split in the first %d / last %d matchdays (want %d / %d)", d->uid, d->stage, bad[6],
			bad[7], d->first_w, d->last_w, G * d->first, G * d->last);
		ok = 0;
	}
	for (i = 0; i < 6; i++)
		ok &= !bad[i];
	return ok;
}

#include <limits.h>
#include "Fm08UefaCountryPattern.inc"
