#pragma once
#include "Fm08UefaFinance.h"
#include "Fm08UefaFinance2.h"

typedef struct fm08_uefa_awards2_native_batch fm08_uefa_awards2_native_batch;
typedef void *(__cdecl *uefa_awards2_resolve_comp)(void *,int);
// Trusted owner MUST first bind eligibility, approved policy/fact hash and
// native sporting/epoch to these rows. This layer validates actual payment
// identities/ABIs; arbitrary input amounts are not policy authorization.
// Caller holds the existing Runtime lifecycle/save reservation throughout.
// Quote converts EUR7 to base ONCE. No output on any failure; no payments.
int __cdecl fm08_uefa_awards2_quote_native(const fm08_uefa_finance_api *,
    uefa_awards2_resolve_comp,void *,int season,int kind,int cup,
    const fm08_uefa_award2 *,int count,fm08_uefa_award2 *output,int capacity);
// Prepare already-frozen base prices, with NO conversion. TV preserves the
// existing end-of-final payment time; its ranks/prices may be frozen earlier.
// Preflight ALL rows before any credit. Output must initially be NULL.
int __cdecl fm08_uefa_awards2_prepare_native(const fm08_uefa_finance_api *,
    uefa_awards2_resolve_comp,void *,int season,int kind,int cup,
    const fm08_uefa_award2 *,int count,fm08_uefa_awards2_native_batch **output);
// Finance2 apply callback: returns true ONLY AFTER pinned native pay returned.
// Income3 ordinary awards,8 TV. Rechecks exact COMP/STAGE/TEAM/finance pointers
// against the batch before EVERY call. No native pointers are persisted.
int __cdecl fm08_uefa_awards2_credit_native(void *batch,const fm08_uefa_award2 *,int income_class);
// Frees memory only; no files/IO. Refuses during any active finance callback.
int __cdecl fm08_uefa_awards2_release_native(fm08_uefa_awards2_native_batch *);
