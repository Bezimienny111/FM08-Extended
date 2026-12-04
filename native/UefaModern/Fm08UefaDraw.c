#include "Fm08UefaDraw.h"
#include <string.h>

typedef struct { compdraw_rnd_t next; void *context; int failed; } checked_rng_t;

static int next_checked(void *context, int bound)
{
    checked_rng_t *r = (checked_rng_t *)context;
    int value;
    if(r->failed)return 0; // never spend more game RNG after the first bad reply
    if (bound < 1) { r->failed = 1; return 0; }
    value = r->next(r->context, bound);
    if (value < 0 || value >= bound) { r->failed = 1; return 0; }
    return value;
}

static int shape_ok(const complg_draw_t *d, const compdraw_team_t *t, int n, complg_log_t log)
{
    int i, j, conference,exception,count;
    if (!d || !t || !log || n != 36 || d->teams != 36 || d->slots != 36 || d->groups != 1
        || d->stage < 0 || d->stage > 127) return 0;
    if (d->uid != 1301394 && d->uid != 1301396 && d->uid != 99000001) return 0;
    conference = d->uid == 99000001;
    exception=(d->have&FM08_UEFA_DRAW_MINIMAL_COUNTRY)!=0;
    count=(d->have&FM08_UEFA_DRAW_COUNTRY_COUNT_MASK)>>FM08_UEFA_DRAW_COUNTRY_COUNT_SHIFT;
    if(d->have!=(0x3F|(d->have&FM08_UEFA_DRAW_POLICY_V1)|(exception?FM08_UEFA_DRAW_MINIMAL_COUNTRY:0)
        |(count<<FM08_UEFA_DRAW_COUNTRY_COUNT_SHIFT))||(!exception&&count)
        ||(exception&&(!(d->have&FM08_UEFA_DRAW_POLICY_V1)||count<1||count>18*d->rows)))return 0;
    if (d->rows != (conference ? 6 : 8) || d->pots != (conference ? 6 : 4)
        || d->block != (conference ? 6 : 9) || d->per_pot != (conference ? 1 : 2)
        || d->split != (conference ? -1 : 1) || d->home != (conference ? 3 : 4)
        || d->own != (exception?d->rows:0) || d->other != 2 || d->run != 2
        || d->holder != (d->uid == 1301394 ? 1 : 0)) return 0;
    for (i = 0; i < n; ++i) {
        if (t[i].uid < 0 || t[i].nation < 0 || t[i].coef < 0) return 0;
        for (j = 0; j < i; ++j) if (t[j].uid == t[i].uid) return 0;
    }
    return compdraw_check(d, log);
}

int __cdecl fm08_uefa_draw_abi_version(void) { return 1; }
int __cdecl fm08_uefa_draw_input_valid(const complg_draw_t *d,const compdraw_team_t *t,int n,complg_log_t log)
{return shape_ok(d,t,n,log);}

// Local deterministic search ordering for validation, not the game RNG. A
// saved exception must still have a minimum-cost solution under identical
// clubs/pots/matrix; no random callback or native game state is touched here.
static int verify_order(void *unused,int bound){(void)unused;return bound>0?0:-1;}
static void verify_log(const char *format,...){(void)format;}

int __cdecl fm08_uefa_verify(const complg_draw_t *d, const compdraw_team_t *t,
    int n, int holder_uid, const int *slots, complg_log_t log)
{
    int team, day, other, i,domestic=0;
    if (!slots || !shape_ok(d, t, n, log) || !compdraw_verify(d, t, n, holder_uid, slots, log)) return 0;
    // Supplement the reference verifier: no repeated opponent, and Conference
    // paired pots 1/2, 3/4, 5/6 each supply exactly one home and one away match.
    for (team = 0; team < 36; ++team) {
        int seen[36] = {0}, pair_home[3] = {0}, pair_games[3] = {0};
        for (day = 0; day < d->rows; ++day) {
            int v = d->plan[day * COMPLG_DRAW_MAXSLOTS + team];
            other = (v < 0 ? -v : v) - 1;
            if (seen[other]++) return 0;
            if(other>team&&t[slots[team]].nation==t[slots[other]].nation)++domestic;
            if (d->uid == 99000001) {
                i = (other / d->block) / 2;
                pair_games[i]++; pair_home[i] += v > 0;
            }
        }
        if (d->uid == 99000001)
            for (i = 0; i < 3; ++i) if (pair_games[i] != 2 || pair_home[i] != 1) return 0;
    }
    if(d->have&FM08_UEFA_DRAW_MINIMAL_COUNTRY){
        int declared=(d->have&FM08_UEFA_DRAW_COUNTRY_COUNT_MASK)>>FM08_UEFA_DRAW_COUNTRY_COUNT_SHIFT;
        complg_draw_t strict=*d;int check_slots[36],check_steps,check_pairs,check_minimum;
        if(domestic!=declared)return 0;
        strict.have=0x3F;strict.own=0;
        if(!fm08_uefa_pattern_draw_minimal(&strict,t,n,holder_uid,verify_order,NULL,check_slots,&check_steps,
            verify_log,&check_pairs,&check_minimum)||check_pairs!=declared||check_minimum!=declared)return 0;
    }else if(domestic)return 0;
    return 1;
}

int __cdecl fm08_uefa_draw(const complg_draw_t *d, const compdraw_team_t *t,
    int n, int holder_uid, compdraw_rnd_t random, void *context,
    int *slots, int *steps, complg_log_t log)
{
    int candidate[36], trials = 0;
    checked_rng_t rng;
    if (steps) *steps = 0;
    if (!slots || !random || !shape_ok(d, t, n, log)||d->have!=0x3F) return 0;
    rng.next = random; rng.context = context; rng.failed = 0;
    if (!compdraw_run(d, t, n, holder_uid, next_checked, &rng, candidate, &trials, log)
        || rng.failed || !fm08_uefa_verify(d, t, n, holder_uid, candidate, log)) {
        if (steps) *steps = trials;
        return 0;
    }
    // Publish only after all reference and modern-format checks pass.
    memcpy(slots, candidate, sizeof candidate);
    if (steps) *steps = trials;
    return 1;
}

int __cdecl fm08_uefa_draw_minimal(const complg_draw_t *d,const compdraw_team_t *t,int n,int holder_uid,
    compdraw_rnd_t random,void *context,int *slots,int *steps,complg_log_t log,complg_draw_t *accepted)
{
    complg_draw_t effective;int candidate[36],count=0,minimum=0;checked_rng_t rng;
    if(!accepted||!slots||!random||!shape_ok(d,t,n,log)||d->have!=0x3F)return 0;
    rng.next=random;rng.context=context;rng.failed=0;
    if(!fm08_uefa_pattern_draw_minimal(d,t,n,holder_uid,next_checked,&rng,candidate,steps,log,&count,&minimum)
        ||rng.failed||count!=minimum)return 0;
    effective=*d;
    effective.have|=FM08_UEFA_DRAW_POLICY_V1;
    if(count){effective.have|=FM08_UEFA_DRAW_MINIMAL_COUNTRY|(count<<FM08_UEFA_DRAW_COUNTRY_COUNT_SHIFT);effective.own=d->rows;}
    if(!fm08_uefa_verify(&effective,t,n,holder_uid,candidate,log))return 0;
    *accepted=effective;memcpy(slots,candidate,sizeof candidate);return 1;
}
