#pragma once
#include "Fm08UefaWorld.h"
#include "Fm08UefaFinance2.h"

enum {UEFA_WORLD4_ABI=4,UEFA_WORLD4_BYTES=8227540,UEFA_WORLD4_FINANCIAL_MODE=2};
// Heap transport only. The full cumulative watermark already includes finance
// events in retired_events. No payment, native restore or hooks are installed
// by this pointer-free envelope; existing World3 retains its original contract.
typedef struct {
    unsigned int abi,bytes,epoch,whole_event_sequence;
    int phase_season;
    unsigned int finance_event_count,flags,reserved;
    fm08_uefa_runtime_full_snapshot full;
    fm08_uefa_finance2_state finance;
} fm08_uefa_world4_snapshot;

// Reuses bounded Full2 envelope checks, validates Finance2 and current cohort.
// Caller must ALSO authenticate complete sporting state/history, approved quote
// facts, live world/epoch and returned-credit continuity. This is not that owner.
int __cdecl fm08_uefa_world4_validate(const fm08_uefa_world4_snapshot *,unsigned int expected_epoch);
// Same content checks without constructing an 8 MB transport copy.
int __cdecl fm08_uefa_world4_contents_validate(const fm08_uefa_runtime_full_snapshot *,
    const fm08_uefa_finance2_state *,unsigned int expected_epoch);
// Exact capacity required. No output writes on failure. Initial empty finance
// is legal only while first qualifying is pending, never as active unpaid phases.
int __cdecl fm08_uefa_world4_wrap(const fm08_uefa_runtime_full_snapshot *,
    const fm08_uefa_finance2_state *,unsigned int expected_epoch,
    fm08_uefa_world4_snapshot *,unsigned int capacity);
