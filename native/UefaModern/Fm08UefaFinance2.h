#pragma once

// Pointer-free modern financial policy2 archive. Legacy FinanceState ABI1 and
// World3 are unchanged. This is NOT yet a World4/game integration or installer.
// All amounts_base are frozen results of the pinned EUR7 conversion, never UI
// currency values. Original EUR and native-base prices are both retained.
enum {
    UEFA_FINANCE2_ABI=2, UEFA_FINANCE2_YEARS=301,
    UEFA_FINANCE2_INITIAL_MAX=512, UEFA_FINANCE2_PHASE=108,
    UEFA_FINANCE2_GROUPS=10, UEFA_FINANCE2_ROWS=836,
    UEFA_FINANCE2_YEAR_BYTES=27120, UEFA_FINANCE2_BYTES=8163136,
    UEFA_AWARD_ENTRY=1, UEFA_AWARD_TV=2, UEFA_AWARD_RANK=3,
    UEFA_AWARD_QUALIFICATION=4,
    UEFA_AWARD_DUE=1, UEFA_AWARD_KNOWN_NOT_DUE=2
};

typedef struct {
    int team_uid,competition_uid,stage_index,kind;
    int reason,amount_eur,amount_base,paid;
} fm08_uefa_award2;

typedef struct {
    int season;
    unsigned int frozen_groups,event_count,initial_count;
    unsigned char policy_sha256[32];
    unsigned char facts_sha256[UEFA_FINANCE2_GROUPS][32];
    fm08_uefa_award2 awards[UEFA_FINANCE2_ROWS];
} fm08_uefa_finance2_year;

typedef struct {
    unsigned int abi,bytes,year_count,event_count;
    fm08_uefa_finance2_year years[UEFA_FINANCE2_YEARS];
} fm08_uefa_finance2_state;

// False MUST mean no credit was made. Success is acknowledged only after the
// trusted native payment primitive RETURNS. The copy passed to the callback is
// not a mutable archive row. Income class8=TV,3=other UEFA awards.
typedef int (__cdecl *uefa_finance2_credit)(void *,const fm08_uefa_award2 *,int income_class);

int __cdecl fm08_uefa_finance2_valid(const fm08_uefa_finance2_state *,unsigned int bytes);
int __cdecl fm08_uefa_finance2_init(fm08_uefa_finance2_state *,unsigned int bytes);
// Sorted108..512initial identities and canonical CL/EL/Conference36each; phase IDs
// must be an exact unique subset. New years require a COMPLETE previous year.
// Existing years/prices/receipts cannot be reset, repriced or reinterpreted.
int __cdecl fm08_uefa_finance2_begin(fm08_uefa_finance2_state *,unsigned int bytes,
    int season,const unsigned char policy_sha256[32],const int *initial,int initial_count,const int *phase108,int *new_events);
// Qualification is one initial_count-row group (cup=-1), with known-not-due zero
// rows. Other kinds have36rows in canonical cup0/1/2 slot order and positive
// prices. Freeze is atomic, hash-bound and idempotent; never re-quote on reload.
// Caller MUST first prove logical eligibility/context against the current Full
// sporting world and retain the corresponding immutable facts under this hash.
int __cdecl fm08_uefa_finance2_freeze(fm08_uefa_finance2_state *,unsigned int bytes,
    int season,int kind,int cup,const unsigned char facts_sha256[32],
    const fm08_uefa_award2 *quotes,int count,int *new_events);
// Caller owns game-thread/lifecycle/save reservation and native preflight of
// EVERY due context before entering. No live pointers, lookups or FX here.
// Partial failure retains exact returned-credit receipts and new_events even
// when result=0. A repeat resumes only unpaid rows. Reentrant mutations refuse.
int __cdecl fm08_uefa_finance2_apply(fm08_uefa_finance2_state *,unsigned int bytes,
    int season,int kind,int cup,uefa_finance2_credit,void *context,int *new_events);
// Same-world/epoch publication continuity, NOT arbitrary save rollback. Frozen
// prices/facts and paid receipts must be retained exactly; only new groups,
// returned credits and consecutive years may be appended. No state is modified.
int __cdecl fm08_uefa_finance2_transition(const fm08_uefa_finance2_state *previous,
    const fm08_uefa_finance2_state *next,unsigned int bytes,unsigned int *new_events);
