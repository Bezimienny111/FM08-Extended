#pragma once
#include "Fm08UefaRuntime.h"
#include "Fm08UefaFinanceState.h"

enum { UEFA_WORLD_ABI=3, UEFA_WORLD_BYTES=1064944, UEFA_WORLD_FINANCIAL_MODE=1 };
// Pointer-free SOURCE contract; allocate on heap. The whole watermark ALREADY
// includes the finance events retained in full.retired_events. Never add twice.
typedef struct {
    unsigned int abi,bytes,epoch,whole_event_sequence;
    int phase_season;
    unsigned int finance_event_count,flags,reserved;
    fm08_uefa_runtime_full_snapshot full;
    fm08_uefa_finance_state finance;
} fm08_uefa_world_snapshot;

// Pure envelope/cross-domain validation, no runtime locks, restore, RNG or IO.
// Calls the public pure annual and finance validators. Full2's private complete
// card/bracket/compiled-draw restore validators are NOT public: this validates
// its headers, canonical cohorts, bounded status, annual/proposal envelopes and
// event arithmetic, not all Full2 sporting semantics. Caller must authenticate
// the nested Full2 separately (trusted export or complete managed validation).
// Caller also binds world/save identity and compares retained history prefixes;
// one self-contained frame cannot prove continuity against an earlier archive.
int __cdecl fm08_uefa_world_validate(const fm08_uefa_world_snapshot *frame,
    unsigned int expected_epoch);
// Shared bounded Full2 envelope check for both financial transport versions.
// Same limited semantics documented above; not an authenticated native restore.
int __cdecl fm08_uefa_full_envelope_validate(const fm08_uefa_runtime_full_snapshot *full,
    unsigned int expected_epoch);
// No output writes on any failure. Does not export runtime state or settle money.
// Explicit allow_bootstrap=1 permits initialized empty finance alongside an
// untouched ordinary phase, no annual/retired/whole events. World3 initial flags
//4/6 retain empty finance throughout qualifying (zero phase/retired events),
// since the first financial year starts only after the earned phase is active.
// Other bootstrap argument values refuse. Full2 sporting validation limits above
// still apply; initial marker does not authenticate a career or titleholder.
int __cdecl fm08_uefa_world_wrap(const fm08_uefa_runtime_full_snapshot *full,
    const fm08_uefa_finance_state *finance,unsigned int expected_epoch,
    int allow_bootstrap,fm08_uefa_world_snapshot *output,unsigned int capacity);
