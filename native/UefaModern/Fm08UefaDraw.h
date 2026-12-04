#pragma once
#include "compdraw.h"

// Versioned extension in previously unsupported high have bits. Legacy0x3F
// remains strict. The count is total domestic fixtures, NOT a per-club limit.
// own=rows only accompanies this marker; every other normal draw rule remains.
#define FM08_UEFA_DRAW_MINIMAL_COUNTRY 0x100
#define FM08_UEFA_DRAW_POLICY_V1 0x200
#define FM08_UEFA_DRAW_COUNTRY_COUNT_SHIFT 16
#define FM08_UEFA_DRAW_COUNTRY_COUNT_MASK 0x00FF0000

int fm08_uefa_pattern_draw_minimal(const complg_draw_t *,const compdraw_team_t *,int,int,
    compdraw_rnd_t,void *,int *,int *,complg_log_t,int *,int *);
int __cdecl fm08_uefa_draw_minimal(const complg_draw_t *,const compdraw_team_t *,int,int,
    compdraw_rnd_t,void *,int *,int *,complg_log_t,complg_draw_t *accepted);

// ABI v1, x86 cdecl. Draw data and callbacks use the pinned OpenFM declaration;
// neither this API nor compdraw.c embeds FM07 addresses. UID 99000001 is the
// Conference identity, confirmed in the separate X40/X41 FM08 databases.
int __cdecl fm08_uefa_draw_abi_version(void);
// Structural/identity preflight; consumes no RNG and publishes no slots.
int __cdecl fm08_uefa_draw_input_valid(const complg_draw_t *record,
    const compdraw_team_t *teams,int count,complg_log_t log);
int __cdecl fm08_uefa_draw(const complg_draw_t *record, const compdraw_team_t *teams,
    int count, int holder_uid, compdraw_rnd_t random, void *random_context,
    int *slots, int *steps, complg_log_t log);
int __cdecl fm08_uefa_verify(const complg_draw_t *record, const compdraw_team_t *teams,
    int count, int holder_uid, const int *slots, complg_log_t log);
