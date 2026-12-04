#pragma once
#include "Fm08UefaFinance.h"

enum { UEFA_FINANCE_STATE_ABI=1, UEFA_FINANCE_STATE_YEARS=301,
    UEFA_FINANCE_FREEZE_CL_ENTRY=1, UEFA_FINANCE_FREEZE_EL_ENTRY=2,
    UEFA_FINANCE_FREEZE_CL_TV=4, UEFA_FINANCE_FREEZE_EL_TV=8,
    UEFA_FINANCE_INITIAL_LEAGUE_ONLY=16 };
// Exact3324 bytes; all prices are already converted native base-currency values.
// Offset0 season,4 flags,8 book1732,1740 facts600,2340 CLentry288,
//2628 ELentry288,2916 CLTV288,3204 ELTV64,3268 ELfield56.
typedef struct {
    int season;
    unsigned int flags;
    fm08_uefa_finance_book book;
    fm08_uefa_finance_modern_cl_inputs modern_cl;
    fm08_uefa_finance_quote cl_entry[36],el_entry[36],cl_tv[36],el_tv[8];
    fm08_uefa_finance_el_field el_field;
} fm08_uefa_finance_year;
// Exact1000540 bytes. Allocate on HEAP.301 covers the existing inclusive
//1900..2200 supported year range; unused slots are all zero. Never discard years.
typedef struct {
    unsigned int abi,bytes,year_count,event_count;
    fm08_uefa_finance_year years[UEFA_FINANCE_STATE_YEARS];
} fm08_uefa_finance_state;

int __cdecl fm08_uefa_finance_state_valid(const fm08_uefa_finance_state *state);
// init accepts zero-filled fresh storage, or the same already-empty state.
// It cannot reset a used archive. Empty header has0 events; each begin adds1.
int __cdecl fm08_uefa_finance_state_init(fm08_uefa_finance_state *state);
int __cdecl fm08_uefa_finance_state_begin_year(fm08_uefa_finance_state *state,
    const int *canonical108,int count,int season,unsigned int initial_flag,int *new_events);
int __cdecl fm08_uefa_finance_state_freeze_entry(fm08_uefa_finance_state *state,
    const int *canonical108,int count,int season,int cup,
    const fm08_uefa_finance_quote *quotes,int quote_count,int *new_events);
int __cdecl fm08_uefa_finance_state_freeze_modern_cl_tv(fm08_uefa_finance_state *state,
    const int *canonical108,int count,int season,const fm08_uefa_finance_modern_cl_inputs *facts,
    const fm08_uefa_finance_quote *quotes,int quote_count,int *new_events);
int __cdecl fm08_uefa_finance_state_freeze_el_tv(fm08_uefa_finance_state *state,
    const int *canonical108,int count,int season,const fm08_uefa_finance_el_field *field,
    const fm08_uefa_finance_quote *quotes,int quote_count,int *new_events);
// new_events is exactly returned credits here, EVEN if a batch fails partially.
// No quote is recalculated or multiplied during application. Caller must hold
// the same world/save lifecycle lock; callbacks may not mutate archive memory.
int __cdecl fm08_uefa_finance_state_apply(fm08_uefa_finance_state *state,
    const int *canonical108,int count,int season,int cup,int kind,
    uefa_finance_credit credit,void *context,int *new_events);
int __cdecl fm08_uefa_finance_state_apply_native(fm08_uefa_finance_state *state,
    const int *canonical108,int count,int season,int cup,int kind,
    const fm08_uefa_finance_api *api,void *comp,void *stage,void *final_stage,int *new_events);
