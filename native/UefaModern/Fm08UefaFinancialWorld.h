#pragma once
#include "Fm08UefaWorld.h"
typedef struct fm08_uefa_financial_world fm08_uefa_financial_world;
typedef struct {
    unsigned int abi;void *context;
    int (__cdecl *export_raw)(void *,fm08_uefa_runtime_full_snapshot *,unsigned int);
    int (__cdecl *prepare_restore_raw)(void *,const fm08_uefa_runtime_full_snapshot *,unsigned int,unsigned int);
    int (__cdecl *prepare_restore_initial)(void *,const fm08_uefa_runtime_full_snapshot *,unsigned int,unsigned int);
    int (__cdecl *finish_load)(void *,unsigned int,unsigned int);
    void *(__cdecl *resolve_comp)(void *,int);
    // Trusted lifecycle predicates. fresh requires NEW career before consumers;
    // load_ready authenticates the verified save/companion boundary before restore.
    int (__cdecl *fresh)(void *,unsigned int);
    int (__cdecl *load_ready)(void *,unsigned int);
} fm08_uefa_financial_world_ops;
typedef struct { int events,credits; } fm08_uefa_financial_delta;
// All objects/archives on HEAP, default OFF. Only one enabled owner process-wide.
// Caller MUST reserve Runtime against mutation/reset/load/RNG throughout EVERY
// call; global try-busy protects this owner, not arbitrary Runtime consumers.
// Native callbacks run outside Runtime.state_lock; no worker waits in this API.
fm08_uefa_financial_world *__cdecl fm08_uefa_financial_world_create(
    const fm08_uefa_financial_world_ops *,const fm08_uefa_finance_api *);
int __cdecl fm08_uefa_financial_world_destroy(fm08_uefa_financial_world *);
int __cdecl fm08_uefa_financial_world_enable(fm08_uefa_financial_world *,unsigned int epoch);
int __cdecl fm08_uefa_financial_world_entry(fm08_uefa_financial_world *,unsigned int epoch,fm08_uefa_financial_delta *);
int __cdecl fm08_uefa_financial_world_tv(fm08_uefa_financial_world *,unsigned int epoch,fm08_uefa_financial_delta *);
// Raw Runtime counters are copied; finance is added ONCE only to the World copy.
// Active worlds require a begun exact financial year. Pending4/6 may stay empty.
int __cdecl fm08_uefa_financial_world_export(fm08_uefa_financial_world *,unsigned int epoch,
    fm08_uefa_world_snapshot *,unsigned int bytes);
// Caller has verified Full's complete sporting semantics and trusted metadata
// through existing Runtime restore callback, and authenticated the career/save.
// Finish failure leaves restore_pending: no export/settlement until retry succeeds.
int __cdecl fm08_uefa_financial_world_restore(fm08_uefa_financial_world *,
    const fm08_uefa_world_snapshot *,unsigned int bytes,unsigned int epoch);
int __cdecl fm08_uefa_financial_world_retry_finish_load(fm08_uefa_financial_world *,unsigned int epoch);
// ACK is lifecycle-local exact bytes, NOT a file-write operation. Owner supplies
// it only AFTER immutable owner retention (NOT an unpaired file write). Load revokes it. Both gates required
// before native annual clear and before activation/RNG; integration owns callers.
// can_advance allows later sporting progress only with same epoch/phase year,
// nondecreasing whole watermark and byte-identical complete financial archive.
int __cdecl fm08_uefa_financial_world_acknowledge(fm08_uefa_financial_world *,
    const fm08_uefa_world_snapshot *,unsigned int bytes,unsigned int epoch,unsigned int whole);
int __cdecl fm08_uefa_financial_world_can_advance(fm08_uefa_financial_world *,unsigned int epoch);
