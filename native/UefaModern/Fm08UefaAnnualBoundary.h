#pragma once
#include "Fm08UefaRuntime.h"
#include "Fm08UefaCoefficientInit.h"
#include "Fm08UefaCalendarReader.h"

typedef struct {
    unsigned int abi,bytes;
    int season,count;
    fm08_uefa_coefficient_request rows[FM08_UEFA_COEFFICIENT_MAX_CLUBS];
} fm08_uefa_boundary_coefficient_request;

// Separate command transport. Neither Full ABI2 nor PrivateLoad ABI3 changes.
// Owner writes detached history/plan/metadata, then publishes decision=1 with
// release ordering. It must bind the exact generation/epoch/events/token/date.
// Captured and identity header fields are immutable while phase==1. ABI1 keeps
// DWORD60 reserved0. ABI2 explicitly names it initial_cl_holder_uid:0 during
// sampling, authenticated positive holder only immediately before initial
// decision1; ordinary renewal always0. Size/header offsets are unchanged.
typedef struct {
    unsigned int abi,bytes;
    volatile long enabled,active,phase;
    unsigned int generation,epoch,events;
    int source_year,target_year;
    unsigned int world_token,date;
    int receiver_uid;
    volatile long decision;
    int result;
    int initial_cl_holder_uid;
    fm08_uefa_runtime_full_snapshot captured;
    fm08_uefa_qualifying_state history,plan;
    fm08_uefa_qualifier_metadata metadata;
    // Dedicated one-batch domestic fallback factors. Owner requests count
    // then decision=2. Native samples ONLY random(context,31), publishes serial
    // equal to generation, and clears decision. Owner waits for BOTH serial==
    // generation AND decision==0 before consuming or issuing another command.
    // Owner never writes samples or
    // serial. Repeating the same count reuses this batch; changing it refuses.
    volatile long sample_count;
    volatile long sample_serial;
    unsigned char samples[8192];
} fm08_uefa_annual_boundary_state;

typedef struct {
    unsigned int (__cdecl *token)(void);
    unsigned int (__cdecl *date)(void);
    void (__cdecl *yield)(void);
    int (__cdecl *export_full)(fm08_uefa_runtime_full_snapshot *,unsigned int);
    int (__cdecl *acknowledge)(const fm08_uefa_qualifying_state *,unsigned int,unsigned int,unsigned int);
    int (__cdecl *prepare)(const fm08_uefa_qualifying_state *,const fm08_uefa_qualifier_metadata *,
        compdraw_rnd_t,void *,complg_log_t);
    compdraw_rnd_t random;
    void *random_context;
    complg_log_t log;
    int (__cdecl *ready)(void); // runtime_ready; blocks paused archive worlds
    int (__cdecl *prepare_initial)(const fm08_uefa_qualifying_state *,const fm08_uefa_qualifier_metadata *,int,
        compdraw_rnd_t,void *,complg_log_t); // required only by explicit ABI2 initial helper
    // ABI2 decision4 only: request(header16+count*12) in history+plan, response
    //49168 in same region. Same-generation exact request reuses frozen receipt.
    int (__cdecl *initialize_selected)(const fm08_uefa_coefficient_request *,int,int,
        fm08_uefa_coefficient_receipt *,unsigned int);
    // ABI2 decision5 only, closed source season: actual complete archived
    // scores50416 in the same51928-byte scratch. No IO-loading fallback.
    int (__cdecl *collect_scores)(const fm08_uefa_runtime_full_snapshot *,
        fm08_uefa_score_archive *,unsigned int,fm08_uefa_score_archive_progress *);
    // ABI2 decision6 only: separate pointer-free CoefficientOwner control.
    // Exact held source/generation; only owner APPLIED1/CACHED2 are success.
    // No RNG/extra World event; actual annual prepare+1 commits later.
    int (__cdecl *apply_projection)(const fm08_uefa_runtime_full_snapshot *,unsigned int);
} fm08_uefa_annual_boundary_api;

enum {
    FM08_UEFA_ANNUAL_PREPARED=1,FM08_UEFA_ANNUAL_ALREADY_PREPARED=2,
    FM08_UEFA_ANNUAL_BAD_ARGUMENT=-1,FM08_UEFA_ANNUAL_BUSY=-2,
    FM08_UEFA_ANNUAL_BAD_SOURCE=-3,FM08_UEFA_ANNUAL_DENIED=-4,
    FM08_UEFA_ANNUAL_TIMEOUT=-5,FM08_UEFA_ANNUAL_STALE=-6,
    FM08_UEFA_ANNUAL_BAD_PLAN=-7,FM08_UEFA_ANNUAL_BAD_HISTORY=-8,
    FM08_UEFA_ANNUAL_ACK_REFUSED=-9,FM08_UEFA_ANNUAL_PREPARE_REFUSED=-10,
    FM08_UEFA_ANNUAL_BAD_SAMPLE_REQUEST=-11,FM08_UEFA_ANNUAL_BAD_RANDOM=-12,
    FM08_UEFA_ANNUAL_BAD_COEFFICIENT_REQUEST=-13,FM08_UEFA_ANNUAL_COEFFICIENT_REFUSED=-14,
    FM08_UEFA_ANNUAL_BAD_SCORE_REQUEST=-15,FM08_UEFA_ANNUAL_SCORE_UNAVAILABLE=-16,
    FM08_UEFA_ANNUAL_BAD_PROJECTION_REQUEST=-17,FM08_UEFA_ANNUAL_PROJECTION_REFUSED=-18
};
extern fm08_uefa_annual_boundary_state fm08_uefa_annual_boundary_control;
// Game thread BEFORE D77BA0 clears any old stages. Caller filters unrelated,
// classic and initialization work; this helper requires a ready modern world.
// 1/2 permits the reset; every negative result MUST refuse/hold the caller.
// Failure is sticky (active=1,negative phase/result); no timeout is consent.
// Lifecycle owner may reinitialize only while game-thread consumers are held.
// No hook, native callback wrapper, owner publisher or lifecycle reset here.
int fm08_uefa_annual_boundary_begin_with_api(int receiver_uid,
    const fm08_uefa_runtime_full_snapshot *source,const fm08_uefa_annual_boundary_api *api);
// ABI2 only; source/target SAME actual COMP phase year. Caller attests a trusted
// newly initialized private career via ready (not a loaded existing world).
// Fresh flags4/noannual/whole0, no prior finals invented. Same-year already
// prepared fresh initial book returns2 without a request/RNG. No native pump.
int fm08_uefa_annual_boundary_begin_initial_with_api(int receiver_uid,
    const fm08_uefa_runtime_full_snapshot *source,const fm08_uefa_annual_boundary_api *api);
