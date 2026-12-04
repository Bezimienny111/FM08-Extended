#include "Fm08UefaDraw.h"
#include <stdio.h>
#include <stdarg.h>

static char last_error[1024];
static void logger(const char *format, ...)
{
    va_list args; va_start(args, format);
    vsnprintf(last_error, sizeof last_error, format, args); va_end(args);
}
static int next_random(void *context, int bound)
{
    unsigned *state = (unsigned *)context;
    *state = *state * 1664525u + 1013904223u;
    return (int)((*state >> 8) % (unsigned)bound);
}

int main(int argc, char **argv)
{
    FILE *plans, *field, *out;
    unsigned header[3], entry_header[3];
    int record, frozen[3][38];
    if (argc != 4 || !(plans = fopen(argv[1], "rb"))) return 2;
    if (!(field = fopen(argv[2], "rb"))) { fclose(plans); return 2; }
    if (fread(header, sizeof header, 1, plans) != 1 || header[0] != 0x55445257
        || header[1] != sizeof(complg_draw_t) || header[2] != 3
        || fread(entry_header, sizeof entry_header, 1, field) != 1
        || entry_header[0] != 0x55454E54 || entry_header[1] != 36 || entry_header[2] != 3) return 3;
    for (record = 0; record < 3; ++record) {
        complg_draw_t d;
        compdraw_team_t teams[36];
        int uid, holder, slot[36], steps, seed, i;
        if (fread(&d, sizeof d, 1, plans) != 1 || fread(&uid, 4, 1, field) != 1
            || fread(&holder, 4, 1, field) != 1 || fread(teams, sizeof teams, 1, field) != 1
            || d.uid != uid) return 4;
        frozen[record][0] = uid;
        for (seed = 1; seed <= 5; ++seed) {
            unsigned random = (unsigned)seed;
            if (!fm08_uefa_draw(&d, teams, 36, holder, next_random, &random, slot, &steps, logger)
                || !fm08_uefa_verify(&d, teams, 36, holder, slot, logger)) {
                fprintf(stderr, "FAIL real field uid%d seed%d steps%d: %s\n", uid, seed, steps, last_error);
                return 5;
            }
            if (seed == 1) {
                frozen[record][1] = steps;
                for (i = 0; i < 36; ++i) frozen[record][i + 2] = teams[slot[i]].uid;
            }
            printf("PASS real field uid%d seed%d steps%d\n", uid, seed, steps);
        }
    }
    if (fgetc(plans) != EOF || fgetc(field) != EOF) return 6;
    fclose(plans); fclose(field);
    // The caller supplies a new owned output path; never replace a draw.
    if ((out = fopen(argv[3], "rb")) != NULL) { fclose(out); return 7; }
    if (!(out = fopen(argv[3], "wb"))) return 8;
    header[0] = 0x5544534C; header[1] = sizeof frozen[0]; header[2] = 3;
    if (fwrite(header, sizeof header, 1, out) != 1 || fwrite(frozen, sizeof frozen, 1, out) != 1
        || fclose(out) != 0) return 9;
    printf("PASS 15 real-field draws; first seed slots frozen; no FM injection\n");
    return 0;
}
