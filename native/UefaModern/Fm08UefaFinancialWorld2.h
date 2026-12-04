#pragma once
#include "Fm08UefaFinancialWorld.h"
#include "Fm08UefaWorld4.h"
#include "Fm08UefaFinance2Native.h"

typedef struct fm08_uefa_financial_world2 fm08_uefa_financial_world2;
typedef struct {
    fm08_uefa_financial_world_ops runtime;
    // Trusted managed owner receipt: exact approved facts AND converted quotes
    // are retained immutably in the same world before native commit. This is
    // not permission to accept an arbitrary JSON flag/hash without replay.
    int (__cdecl *facts_retained)(void *,unsigned int epoch,int season,int kind,int cup,
        const unsigned char policy[32],const unsigned char facts[32],const fm08_uefa_award2 *,int count);
} fm08_uefa_financial_world2_ops;

// Runtime lifecycle/save reservation required throughout each call, as in the
// legacy owner. This component never attaches, installs hooks or performs IO.
fm08_uefa_financial_world2 *__cdecl fm08_uefa_financial_world2_create(
    const fm08_uefa_financial_world2_ops *,const fm08_uefa_finance_api *,const unsigned char policy[32]);
int __cdecl fm08_uefa_financial_world2_destroy(fm08_uefa_financial_world2 *);
int __cdecl fm08_uefa_financial_world2_enable(fm08_uefa_financial_world2 *,unsigned int epoch);
int __cdecl fm08_uefa_financial_world2_begin(fm08_uefa_financial_world2 *,unsigned int epoch,fm08_uefa_financial_delta *);
// Read-only work selector: 1 requires the full managed quote/payment protocol,
// 0 proves no group/payment is currently due, -1 refuses inconsistent ownership
// or source. It never marks anything paid, acknowledges a frame or advances time.
int __cdecl fm08_uefa_financial_world2_needs_settlement(fm08_uefa_financial_world2 *,unsigned int epoch);
// Last work-selector refusal only; does not authorize retry or payment.
int __cdecl fm08_uefa_financial_world2_work_failure(void);
// At most one uncommitted quote group. Repeats return its original conversion;
// changed facts/rows or sporting state refuse instead of silently repricing.
int __cdecl fm08_uefa_financial_world2_propose(fm08_uefa_financial_world2 *,unsigned int epoch,int kind,int cup,
    const unsigned char facts[32],const fm08_uefa_award2 *eur,int count,fm08_uefa_award2 *converted,int capacity);
int __cdecl fm08_uefa_financial_world2_commit(fm08_uefa_financial_world2 *,unsigned int epoch,int kind,int cup,
    const unsigned char facts[32],const fm08_uefa_award2 *converted,int count,fm08_uefa_financial_delta *);
// Reject an UNCOMMITTED proposal after failed managed validation. Exact draft
// hash required; no frozen quote, payment receipt or event is removed/reset.
int __cdecl fm08_uefa_financial_world2_cancel(fm08_uefa_financial_world2 *,unsigned int epoch,const unsigned char facts[32]);
int __cdecl fm08_uefa_financial_world2_pay(fm08_uefa_financial_world2 *,unsigned int epoch,int kind,int cup,fm08_uefa_financial_delta *);
// No export while a quote awaits accepted fact retention/commit. Native save
// cannot lose an accepted conversion draft or snapshot half a returned credit.
int __cdecl fm08_uefa_financial_world2_export(fm08_uefa_financial_world2 *,unsigned int epoch,fm08_uefa_world4_snapshot *,unsigned int bytes);
int __cdecl fm08_uefa_financial_world2_restore(fm08_uefa_financial_world2 *,const fm08_uefa_world4_snapshot *,unsigned int bytes,unsigned int epoch);
int __cdecl fm08_uefa_financial_world2_retry_finish_load(fm08_uefa_financial_world2 *,unsigned int epoch);
int __cdecl fm08_uefa_financial_world2_acknowledge(fm08_uefa_financial_world2 *,const fm08_uefa_world4_snapshot *,unsigned int bytes,unsigned int epoch,unsigned int whole);
int __cdecl fm08_uefa_financial_world2_can_advance(fm08_uefa_financial_world2 *,unsigned int epoch);
