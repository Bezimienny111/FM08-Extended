#include "Fm08UefaDraw.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

static int checks;
static char last_error[1024];
static void draw_log(const char *format, ...)
{
    va_list args; va_start(args, format);
    vsnprintf(last_error, sizeof last_error, format, args); va_end(args);
}
static int random_next(void *context, int bound)
{
    unsigned *state = (unsigned *)context;
    *state = *state * 1664525u + 1013904223u;
    return (int)((*state >> 8) % (unsigned)bound);
}
static int bad_random(void *context, int bound) { (void)context; return bound; }
static void require(int ok, const char *name)
{
    if (!ok) { fprintf(stderr, "FAIL %s: %s\n", name, last_error); exit(1); }
    ++checks;
}
static int unchanged(const int *slot)
{ int i; for (i = 0; i < 36; ++i) if (slot[i] != -777) return 0; return 1; }
static void reset(int *slot) { int i; for (i = 0; i < 36; ++i) slot[i] = -777; }

int main(int argc, char **argv)
{
    FILE *input;
    unsigned magic, size, records;
    int record;
    if (argc != 2 || !(input = fopen(argv[1], "rb"))) return 2;
    if (fread(&magic, 4, 1, input) != 1 || fread(&size, 4, 1, input) != 1 || fread(&records, 4, 1, input) != 1
        || magic != 0x55445257 || size != sizeof(complg_draw_t) || records != 3) return 3;
    require(sizeof(void *) == 4 && fm08_uefa_draw_abi_version() == 1, "x86 module ABI v1");
    for (record = 0; record < 3; ++record) {
        complg_draw_t d, bad;
        compdraw_team_t teams[36], changed[36];
        int slot[36], first[36], steps, i, seed;
        unsigned random;
        if (fread(&d, sizeof d, 1, input) != 1) return 4;
        for (i = 0; i < 36; ++i) { teams[i].uid = 1000 + i; teams[i].nation = 500 + i % 12; teams[i].coef = 90000 - i * 1000; }
        for (seed = 1; seed <= 5; ++seed) {
            random = (unsigned)seed; reset(slot);
            require(fm08_uefa_draw(&d, teams, 36, 1035, random_next, &random, slot, &steps, draw_log)
                && steps <= COMPDRAW_STEP_BUDGET && fm08_uefa_verify(&d, teams, 36, 1035, slot, draw_log), "valid three-cup draw");
            if (seed == 1) memcpy(first, slot, sizeof first);
        }
        random = 1;
        require(fm08_uefa_draw(&d, teams, 36, 1035, random_next, &random, slot, &steps, draw_log)
            && !memcmp(first, slot, sizeof first), "same input/RNG reproduces draw");
        slot[1] = slot[0];
        require(!fm08_uefa_verify(&d, teams, 36, 1035, slot, draw_log), "duplicate drawn club refused");
        memcpy(changed, teams, sizeof teams); changed[1].uid = changed[0].uid; reset(slot); random = 1;
        require(!fm08_uefa_draw(&d, changed, 36, 1035, random_next, &random, slot, &steps, draw_log) && unchanged(slot), "duplicate entrant cannot publish partial draw");
        for (i = 0; i < 36; ++i) changed[i] = teams[i], changed[i].nation = 500;
        reset(slot); random = 1;
        require(!fm08_uefa_draw(&d, changed, 36, 1035, random_next, &random, slot, &steps, draw_log)
            && steps <= COMPDRAW_STEP_BUDGET && unchanged(slot), "impossible association mix refuses without fallback");
        bad = d; bad.plan[0] = 0; reset(slot); random = 1;
        require(!fm08_uefa_draw(&bad, teams, 36, 1035, random_next, &random, slot, &steps, draw_log) && unchanged(slot), "malformed plan cannot publish partial draw");
        reset(slot); random = 1;
        require(!fm08_uefa_draw(&d, teams, 36, 1035, bad_random, &random, slot, &steps, draw_log) && unchanged(slot), "invalid RNG callback cannot publish draw");
        printf("PASS native draw uid%d: 36 clubs, %d games/club, %d league fixtures\n", d.uid, d.rows, d.rows * 18);
    }
    fclose(input);
    printf("PASS %d native DLL draw checks; synthetic entrants, no FM process\n", checks);
    return 0;
}
