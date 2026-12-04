#pragma once
#include <windows.h>
#include <stdint.h>
#define FM08_RANK_TRACE_CAPACITY 4096u
#define FM08_RANK_TRACE_BUDGET 32768u
typedef struct {
    volatile LONG version;uint32_t hits,key[16];
    uint32_t first_date,last_date,cached_rows,cached_max,row_argument,max_argument;
} fm08_rank_query_sample;
typedef struct {
    uint32_t abi,bytes,enabled,capacity,window_budget;
    volatile LONG lock;
    volatile uint32_t generation;
    volatile LONG phase,active,remaining,probes,selected,records,busy_drops,refused,faults,changed,limited,capacity_drops,counter_exhausted;
    fm08_rank_query_sample samples[FM08_RANK_TRACE_CAPACITY];
} fm08_rank_query_trace_state;
typedef struct {
    /* Trusted stable scalar addresses,bound only before the entry can execute. */
    const volatile uint32_t *date,*generation,*load_thread,*epoch,*token;
    const volatile LONG *phase,*active;
} fm08_rank_query_trace_binding;
extern fm08_rank_query_trace_state fm08_rankinfo_query_trace;
int __cdecl fm08_rank_query_trace_bind(const fm08_rank_query_trace_binding *,uint32_t);
void __cdecl fm08_rank_query_trace_observe(const uint32_t *);
/* No installer here. Replays EXACT original first5 bytes at D73AE0. */
void fm08_rank_query_trace_entry(void);
