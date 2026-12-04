#pragma once

// Amounts are native base-currency integers, after the pinned F599C0 EUR
// conversion. No display currency or guessed currency preference is involved.
enum { UEFA_FINANCE_ENTRY = 1, UEFA_FINANCE_TV = 2 };
// One financial lifecycle owner across legacy and modern modes. This lease
// carries no payment authority and does not replace either owner's busy lock.
int __cdecl fm08_uefa_finance_owner_claim(void *owner);
int __cdecl fm08_uefa_finance_owner_release(void *owner);
typedef struct {
    int team_uid;
    unsigned int paid;
    int entry_base, tv_base;
} fm08_uefa_finance_receipt;
typedef struct {
    unsigned int abi;
    fm08_uefa_finance_receipt teams[108];
} fm08_uefa_finance_book;
typedef struct { int team_uid, amount_base; } fm08_uefa_finance_quote;
// False means no credit was made. Production may return true ONLY after the
// verified native credit primitive returns, never from a queued request.
typedef int (__cdecl *uefa_finance_credit)(void *context, int uid, int amount, int income_class);

int __cdecl fm08_uefa_finance_init(fm08_uefa_finance_book *book, const int *uids, int count);
int __cdecl fm08_uefa_finance_valid(const fm08_uefa_finance_book *book, const int *uids, int count);
// Stage-appropriate caller must resolve ALL36 canonical TEAM/finance objects
// and quotes before entering this operation. No live pointer is persisted.
int __cdecl fm08_uefa_finance_apply(fm08_uefa_finance_book *book, const int *uids,
    int count, int cup, int kind, const fm08_uefa_finance_quote *quotes,
    uefa_finance_credit credit, void *context, int *new_credits);
// Native E1E710's numeric field is deliberately NOT labelled reputation.
int __cdecl fm08_uefa_finance_tv_euro(int signed_nation_f7);
int __cdecl fm08_uefa_finance_tv_base(int converted_base, int origin_type,
    int association_parameter3, int nation_f4);

// E1F640: quarterfinal field only. Final membership takes precedence over
// semifinal membership; the two supplements are NOT cumulative. Values are
// converted separately, as in the original, before their native-base sum.
int __cdecl fm08_uefa_finance_el_tv_euro(int signed_nation_f7);
int __cdecl fm08_uefa_finance_el_tv_base(int converted_tier, int converted_semi,
    int converted_final, int semifinalist, int finalist);

// Same ABI1 book/receipt size. The final canonical subset is authenticated on
// EVERY resume, including receipts already paid outside that subset. This is
// needed because original EL TV pays eight quarterfinalists, not all36.
int __cdecl fm08_uefa_finance_apply_field(fm08_uefa_finance_book *book,
    const int *uids, int count, int cup, int kind,
    const fm08_uefa_finance_quote *quotes, int quote_count,
    uefa_finance_credit credit, void *context, int *new_credits);
// Stricter active-policy guard for journal restore: Conference must remain
// unpaid and original EL TV has at most eight recipients. ABI1 shape unchanged.
int __cdecl fm08_uefa_finance_native_book_valid(const fm08_uefa_finance_book *book,
    const int *uids, int count);
// Number of returned native credits (0..116), or-1 for invalid active scope.
// Integrator increments its whole-world watermark by new_credits EVEN when
// a settlement returns0 after a partially successful batch.
int __cdecl fm08_uefa_finance_events(const fm08_uefa_finance_book *book,
    const int *uids, int count);

// Production call ABIs for the pinned FM08 EXE. The owning installer MUST
// authenticate the executable and bind these symbols/vtables before use.
// This component never opens/attaches to a process or installs a hook.
typedef void *(__fastcall *uefa_finance_lookup)(void *, void *, int);
typedef void *(__fastcall *uefa_finance_owner)(void *, void *);
typedef void *(__fastcall *uefa_finance_team_record)(void *, void *, void *);
typedef signed char (__fastcall *uefa_finance_parameter)(void *, void *, int);
typedef __int64 (__cdecl *uefa_finance_convert)(int, int, int, int);
typedef void (__fastcall *uefa_finance_native_credit)(void *, void *, void *, int, int, void *);
typedef struct {
    unsigned int abi;
    void *database;
    uefa_finance_lookup team;                    // C21640 DATABASE, TEAM UID
    uefa_finance_owner club, nation;             // C7C7A0 / C7C7B0 TEAM
    uefa_finance_team_record qualification;      // D6E1B0 COMP, TEAM
    uefa_finance_team_record stats_row;          // D42B30 COMP_STATS, TEAM
    uefa_finance_parameter parameter;            // D42AE0 row,3
    uefa_finance_convert convert;                // F599C0 cash64,from,to
    uefa_finance_native_credit pay;              // D6F310 COMP,TEAM,amount,class,STAGE
    const void *comp_vtable, *league_vtable, *cup_vtable;
    const void *stats_vtable, *finance_vtable;
} fm08_uefa_finance_api;

// Frozen, actual modern bracket participants, supplied by the runtime host.
// All IDs must be canonical entrants of this season's EL. Do not infer
// membership from old stock stage indexes or a club's domestic division.
typedef struct { int quarter[8], semi[4], final[2]; } fm08_uefa_finance_el_field;

// Exact scalar inputs, independently frozen by the annual host. KNOWN means
// evidence of presence OR absence, never a missing-data default. Origin=-1
// is known no active D6E1B0 record. Parameter3=-1 is known no TEAM/COMP history.
// Parameter3 is signed record+1A via D42AE0(3), NOT a domestic league position
// or an association rank. Semantic modern-path mapping needs explicit proof.
enum { UEFA_FINANCE_ORIGIN_KNOWN=1, UEFA_FINANCE_HISTORY_KNOWN=2,
       UEFA_FINANCE_HISTORY_PRESENT=4 };
typedef struct {
    int team_uid;
    unsigned int known;
    int origin_type, parameter3;
} fm08_uefa_finance_cl_fact;
typedef struct {
    unsigned int abi;
    int season;
    fm08_uefa_finance_cl_fact teams[36];
} fm08_uefa_finance_cl_inputs;

// Game-thread only, under the owning runtime's lifecycle/save lock. The native
// adapter rejects reentrant/concurrent settlement before invoking any callback.
// Read/preflight ALL36 identities and native finance objects before credit.
// ENTRY is at phase0, with final_stage=NULL. Both TV distributions wait for
// completed final5: CL retains phase0 as its payment context, EL uses final5.
// The EL completed bracket must also be present. Conference refuses: unapproved
// draft amounts are not enabled. No native pointer is stored in the book.
int __cdecl fm08_uefa_finance_quote_native(const fm08_uefa_finance_api *api,
    void *comp, void *stage, void *final_stage, int season, const int *uids, int count, int cup,
    int kind, const fm08_uefa_finance_el_field *el,
    fm08_uefa_finance_quote *quotes, int capacity, int *quote_count);
int __cdecl fm08_uefa_finance_settle_native(fm08_uefa_finance_book *book,
    const fm08_uefa_finance_api *api, void *comp, void *stage, void *final_stage, int season,
    const int *uids, int count, int cup, int kind,
    const fm08_uefa_finance_el_field *el, int *new_credits);
// Optional scalar-input route. No legacy qualification/stats list is needed
// when exact known inputs are supplied. The existing native route above is
// retained. The host must bind these inputs to the same world/season/journal;
// this584-byte VALUE type is not automatically added to any save ABI.
int __cdecl fm08_uefa_finance_quote_frozen(const fm08_uefa_finance_api *api,
    void *comp, void *stage, void *final_stage, int season, const int *uids, int count, int cup,
    int kind, const fm08_uefa_finance_el_field *el, const fm08_uefa_finance_cl_inputs *cl,
    fm08_uefa_finance_quote *quotes, int capacity, int *quote_count);
int __cdecl fm08_uefa_finance_settle_frozen(fm08_uefa_finance_book *book,
    const fm08_uefa_finance_api *api, void *comp, void *stage, void *final_stage, int season,
    const int *uids, int count, int cup, int kind,
    const fm08_uefa_finance_el_field *el, const fm08_uefa_finance_cl_inputs *cl, int *new_credits);

// USER19Nov2026 modern policy, explicitly separate from native origin types.
// Entry round:0=direct,1=Q1,2=Q2,3=Q3,4=Q4. Factors1,5/9,5/8,5/7,5/6.
// Final league-phase positions1..24 retain full TV;25..36 half. LP playoff
// losers remain in1..24. This is approved project policy, not recovered FM08.
enum { UEFA_FINANCE_MODERN_MAGIC=0x4D545631, UEFA_FINANCE_MODERN_ABI=1,
       UEFA_FINANCE_MODERN_POLICY=1, UEFA_FINANCE_MODERN_ENTRY_KNOWN=1,
       UEFA_FINANCE_MODERN_POSITION_KNOWN=2 };
typedef struct {
    int team_uid;
    unsigned int known;
    int entry_round, final_league_position;
} fm08_uefa_finance_modern_cl_fact;
// Immutable600-byte little-endian VALUE packet. Parent must retain exact bytes
// with world identity, season, canonical108 and policy hash before any TV
// payment; restore the same bytes before resuming receipts. No native pointers,
// implicit unknown/absence, new origin type or automatic save ABI extension.
typedef struct {
    unsigned int magic, abi, byte_size, policy;
    int season;
    unsigned int team_count;
    fm08_uefa_finance_modern_cl_fact teams[36];
} fm08_uefa_finance_modern_cl_inputs;
int __cdecl fm08_uefa_finance_modern_cl_valid(
    const fm08_uefa_finance_modern_cl_inputs *cl, const int *uids, int count, int season);
int __cdecl fm08_uefa_finance_modern_tv_base(int converted_base, int entry_round,
    int final_league_position, int nation_f4);
int __cdecl fm08_uefa_finance_quote_modern_cl_tv(const fm08_uefa_finance_api *api,
    void *comp, void *stage, void *final_stage, int season, const int *uids, int count,
    const fm08_uefa_finance_modern_cl_inputs *cl,
    fm08_uefa_finance_quote *quotes, int capacity, int *quote_count);
int __cdecl fm08_uefa_finance_settle_modern_cl_tv(fm08_uefa_finance_book *book,
    const fm08_uefa_finance_api *api, void *comp, void *stage, void *final_stage,
    int season, const int *uids, int count,
    const fm08_uefa_finance_modern_cl_inputs *cl, int *new_credits);

// Apply an already-frozen complete36/36/36/8 native-base price plan. Retains
// trusted TEAM/finance/COMP/stage/year/subset checks and shared reentry guard,
// but performs NO FX conversion, nation/origin read or re-quotation.
int __cdecl fm08_uefa_finance_apply_frozen_native(fm08_uefa_finance_book *book,
    const fm08_uefa_finance_api *api,void *comp,void *stage,void *final_stage,int season,
    const int *uids,int count,int cup,int kind,const fm08_uefa_finance_el_field *el,
    const fm08_uefa_finance_quote *quotes,int quote_count,int *new_credits);

// Read-only exact same native identity/stage/finance/subset checks as frozen
// apply. No book, paid-bit probe, converter, re-quote or credit is involved.
int __cdecl fm08_uefa_finance_preflight_frozen_native(const fm08_uefa_finance_api *api,
    void *comp,void *stage,void *final_stage,int season,const int *uids,int count,
    int cup,int kind,const fm08_uefa_finance_el_field *el,
    const fm08_uefa_finance_quote *quotes,int quote_count);
