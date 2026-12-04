#pragma once

#define FM08_UEFA_COEFFICIENT_MAX_CLUBS 1024
#define FM08_UEFA_COEFFICIENT_RECEIPT_BYTES 49168
#define FM08_UEFA_COEFFICIENT_NATIVE_GETTER 0x00C600B0u
typedef void *(__fastcall *fm08_uefa_coefficient_lookup)(void *,void *,int);
// ECX=CLUB, ignored EDX, stack(create=1,forward=0), native RET8.
typedef void *(__fastcall *fm08_uefa_coefficient_getter)(void *,void *,int,int);
typedef int (__cdecl *fm08_uefa_coefficient_binding)(void);
typedef struct {
    unsigned int abi;
    void *database;
    fm08_uefa_coefficient_lookup team_lookup,nation_lookup;
    fm08_uefa_coefficient_getter coefficient_getter;
    fm08_uefa_coefficient_binding binding_valid;
} fm08_uefa_coefficient_api;
// Source flags and original allocation mu are authenticated by the owner against its ORIGINAL input
// snapshot, not invented/recomputed after native initialization or a retry.
typedef struct {int uid,nation,missing_at_allocation;} fm08_uefa_coefficient_request;
enum {UEFA_COEF_MISSING_AT_ALLOCATION=1,UEFA_COEF_MISSING_BEFORE_ATTEMPT=2,UEFA_COEF_CREATED_THIS_ATTEMPT=4};
typedef struct {
    int uid,nation,constructor_nation;
    unsigned int native_float_bits;
    int coefficient_milli,history_count,recent_milli[5];
    unsigned int flags;
} fm08_uefa_coefficient_receipt_row;
typedef struct {
    unsigned int abi,bytes;
    int season,count;
    fm08_uefa_coefficient_receipt_row rows[FM08_UEFA_COEFFICIENT_MAX_CLUBS];
} fm08_uefa_coefficient_receipt;
enum {UEFA_COEF_PREFLIGHT=1,UEFA_COEF_CREATE=2,UEFA_COEF_FREEZE=3,UEFA_COEF_DONE=4};
typedef struct {int stage,failed_uid,create_calls,created_count;} fm08_uefa_coefficient_progress;
// Only call while the trusted owner holds the SAME game-thread/world epoch.
// Preflights the WHOLE selected cohort before its first native mutation.
// 1 complete receipt;0 invalid/preflight refusal;-1 native/create/freeze failure.
// Output is unchanged on failure. Native allocations already made are NOT
// rolled back: retain progress and retry using the same original requests.
// Main allocation NULL can be retried; a native partially constructed non-NULL
// block with fewer than5 items is refused on retry, never filled with fake0.
int __cdecl fm08_uefa_coefficient_init_selected(const fm08_uefa_coefficient_api *api,int season,
    const fm08_uefa_coefficient_request *selected,int count,fm08_uefa_coefficient_receipt *output,
    unsigned int capacity,fm08_uefa_coefficient_progress *progress);
// Static code/data checks only; no allocation/getter call or game mutation.
// Caller supplies the separately authenticated EXE/source/world identity.
int __cdecl fm08_uefa_coefficient_binding_valid(void);
