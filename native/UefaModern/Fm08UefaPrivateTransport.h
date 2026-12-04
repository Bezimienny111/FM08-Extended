#pragma once
#include "Fm08UefaRuntime.h"
#include "Fm08UefaCalendarReader.h"

#define FM08_UEFA_PRIVATE_TRANSPORT_FULL_BYTES (24u+sizeof(fm08_uefa_runtime_full_snapshot))
#define FM08_UEFA_PRIVATE_TRANSPORT_CALENDAR_BYTES (FM08_UEFA_PRIVATE_TRANSPORT_FULL_BYTES+sizeof(fm08_uefa_calendar_snapshot))

typedef struct {
    unsigned int abi, bytes;
    volatile long writing, serial;
    unsigned int epoch, watermark;
    fm08_uefa_runtime_full_snapshot snapshot;
    // ABI3 ONLY. ABI2 bytes stays64396 even though struct capacity is72332.
    // An absent/unavailable calendar is never replaced by guessed dates.
    fm08_uefa_calendar_snapshot calendar;
} fm08_uefa_private_transport_state;

typedef struct {
    int (__cdecl *ready)(void);
    void (__cdecl *status)(fm08_uefa_runtime_status *);
    int (__cdecl *export_full)(fm08_uefa_runtime_full_snapshot *,unsigned int);
    int (__cdecl *calendar)(const fm08_uefa_runtime_full_snapshot *,fm08_uefa_calendar_snapshot *,unsigned int);
} fm08_uefa_private_capture_api;

extern fm08_uefa_private_transport_state fm08_uefa_private_transport;
fm08_uefa_private_transport_state *__cdecl fm08_uefa_private_transport_address(void);
// Only the held annual game-thread owner may invoke this read-only collector.
// Uses existing resident years; no DA9A80 call or fixture file writes.
int __cdecl fm08_uefa_private_score_archive(const fm08_uefa_runtime_full_snapshot *,
    fm08_uefa_score_archive *,unsigned int,fm08_uefa_score_archive_progress *);
int __cdecl fm08_uefa_private_phase_scores(const fm08_uefa_runtime_full_snapshot *,int,
    fm08_uefa_score_archive *,unsigned int,fm08_uefa_score_archive_progress *);
// Called on the native pre-save thread AFTER the save gate lock is acquired.
// 1=captured enhanced state;2=classic passthrough;0=refuse before any file write.
int __cdecl fm08_uefa_private_capture(void *save_gate);
// Same producer with explicit trusted bindings for isolated owned checks.
// Calendar is optional. Missing/pending/invalid calendar still publishes Full
// ABI2; owner must refuse a new-phase save until its calendar is available.
int fm08_uefa_private_capture_with_api(void *save_gate,const fm08_uefa_private_capture_api *api);
// Explicit new required-money channel. Old capture ABI2/3/layout stays intact.
#include "Fm08UefaFinancialWorld.h"
enum { FM08_UEFA_WORLD_OPTIONS_BYTES=32,FM08_UEFA_WORLD_CAPTURE_ABI=4,
    FM08_UEFA_WORLD_CAPTURE_BYTES=1072912 };
typedef struct {
    unsigned int abi,bytes,flags;volatile long sealed;unsigned int reserved[4];
} fm08_uefa_private_world_options_state;
typedef struct {
    unsigned int abi,bytes;volatile long writing,serial;
    unsigned int epoch,watermark,flags,reserved;
    fm08_uefa_world_snapshot snapshot;
    fm08_uefa_calendar_snapshot calendar;
} fm08_uefa_private_world_transport_state;
typedef struct {
    int (__cdecl *ready)(void);
    void (__cdecl *status)(fm08_uefa_runtime_status *);
    int (__cdecl *export_world)(fm08_uefa_world_snapshot *,unsigned int,unsigned int);
    int (__cdecl *calendar)(const fm08_uefa_runtime_full_snapshot *,fm08_uefa_calendar_snapshot *,unsigned int);
} fm08_uefa_private_world_capture_api;
extern fm08_uefa_private_world_options_state fm08_uefa_private_world_options;
extern fm08_uefa_private_world_transport_state fm08_uefa_private_world_capture;
int __cdecl fm08_uefa_private_world_mode(void); //0legacy,1World3,2modernWorld4,-1invalid
//0legacy;1successful OR honestly deferred before canonical years exist;-1invalid.
int __cdecl fm08_uefa_private_world_bootstrap_before_setup(void);
int __cdecl fm08_uefa_private_world_bootstrap_after_setup(void);
fm08_uefa_financial_world *__cdecl fm08_uefa_private_financial_world_owner(void);
int __cdecl fm08_uefa_private_world_capture_now(void *save_gate);
int fm08_uefa_private_world_capture_with_api(void *,const fm08_uefa_private_world_capture_api *);
// Internal game-thread helpers expose financial AGGREGATE nested Full, not RAW
// Runtime counters. ACK subtracts the exact current financial count once.
int __cdecl fm08_uefa_private_world_export_full(fm08_uefa_runtime_full_snapshot *,unsigned int);
int __cdecl fm08_uefa_private_world_capture_full(fm08_uefa_runtime_full_snapshot *,unsigned int);
int __cdecl fm08_uefa_private_world_ack_qualifying(const fm08_uefa_qualifying_state *,unsigned int,unsigned int,unsigned int);
// Load owner calls after managed old-world retention ACK, before Runtime.begin.
int __cdecl fm08_uefa_private_world_begin_load(unsigned int epoch);
// Invoke only after the immutable managed owner retained this exact World.
int __cdecl fm08_uefa_private_world_retain_full(const fm08_uefa_runtime_full_snapshot *,unsigned int,unsigned int,unsigned int);

// Separate capture ABI5 carries required modern-money World4, whose inner ABI
// is4. Capture ABI4 above still means legacy World3; never infer from size.
#include "Fm08UefaWorld4.h"
enum { FM08_UEFA_MODERN_CAPTURE_ABI=5,
    FM08_UEFA_MODERN_CAPTURE_BYTES=32+UEFA_WORLD4_BYTES+sizeof(fm08_uefa_calendar_snapshot) };
typedef struct {
    unsigned int abi,bytes;volatile long writing,serial;
    unsigned int epoch,watermark,flags,reserved;
    fm08_uefa_world4_snapshot snapshot;
    fm08_uefa_calendar_snapshot calendar;
} fm08_uefa_private_modern_transport_state;
typedef struct {
    int (__cdecl *ready)(void);
    void (__cdecl *status)(fm08_uefa_runtime_status *);
    int (__cdecl *export_world4)(fm08_uefa_world4_snapshot *,unsigned int);
    int (__cdecl *calendar)(const fm08_uefa_runtime_full_snapshot *,fm08_uefa_calendar_snapshot *,unsigned int);
} fm08_uefa_private_modern_capture_api;
extern fm08_uefa_private_modern_transport_state fm08_uefa_private_modern_capture;
// Held game-thread save gate only; owner export must already include committed
// retained facts/quotes. No payment, FX, owner activation or legacy fallback.
int fm08_uefa_private_modern_capture_with_api(void *,const fm08_uefa_private_modern_capture_api *);
// Shared pinned bindings; no credits or process mutation in these helpers.
int __cdecl fm08_uefa_private_finance_bind(fm08_uefa_finance_api *);
int __cdecl fm08_uefa_private_native_calendar(const fm08_uefa_runtime_full_snapshot *,fm08_uefa_calendar_snapshot *,unsigned int);
