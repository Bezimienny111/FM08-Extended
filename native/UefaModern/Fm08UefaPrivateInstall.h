#pragma once

// Private fresh-process startup ONLY. The owning launcher must verify the full
// pinned EXE hash, create FM suspended, and call this before FM entry executes.
// No existing-process attachment, disk patching, file I/O or self-install.
int __cdecl fm08_uefa_private_install(const unsigned char *seed, unsigned int bytes);
int __cdecl fm08_uefa_private_install_status(void);
//0 constructed/uninitialized,1 exact53-row native ranking,-1 invalid shape.
//No initialization, lookup, writes, sorting or fallback is performed.
int __cdecl fm08_uefa_private_seed_initialization_state(const void *);
// Build-only helper, also executed against owned x86 test continuations.
unsigned int __cdecl fm08_uefa_private_match_guard(unsigned char *code, unsigned int bytes,
    const void *predicate, const void *single_table, const void *original);
// thiscall(comp,XML-stage) RET4 gate: defer before native stage allocation.
// Predicate is fastcall(comp,unused,XML-stage), also RET4.
unsigned int __cdecl fm08_uefa_private_stage_guard(unsigned char *code,unsigned int bytes,
    const void *predicate,const void *original);
// Whole D648F0 entry: thiscall(manager,COMP,flagA,flagB,flagC), RET16.
// Predicate is fastcall(manager,unused,COMP,flagA,flagB,flagC), RET16.
// Nonpositive synthetic predicate uses RET16 only for owned machine tests.
// Production negative outcomes MUST hold, never return a presumed retry.
unsigned int __cdecl fm08_uefa_private_annual_guard(unsigned char *code,unsigned int bytes,
    const void *predicate,const void *original);
int __fastcall fm08_uefa_private_annual_entry(void *manager,void *unused,void *comp,
    unsigned int flag_a,unsigned int flag_b,unsigned int flag_c);
// Pinned D7CE90 is thiscall(COMP,int), RET4 despite the old decompiler omitting
// its stack argument. Explicit callback permits owned stack/argument checks.
typedef void (__fastcall *fm08_uefa_private_selector)(void *,void *,unsigned int);
void __cdecl fm08_uefa_private_call_selector(void *comp,fm08_uefa_private_selector selector);
#include "Fm08UefaFinancialWorld.h"
// Trusted local callbacks for owned wrapper checks; not a serialized/control ABI.
// Production binds the existing Runtime, canonical lookup and selector below.
typedef struct {
    unsigned int abi;
    uefa_stage_complete complete;
    void (__cdecl *status)(fm08_uefa_runtime_status *);
    int (__cdecl *export_raw)(fm08_uefa_runtime_full_snapshot *,unsigned int);
    int (__cdecl *ready)(void),(__cdecl *mode)(void),(__cdecl *loading)(void),(__cdecl *on_game_thread)(void);
    void *(__cdecl *competition)(int);
    int (__cdecl *stage_ready)(const void *,int),(__cdecl *activate)(void);
    fm08_uefa_private_selector selector;
    fm08_uefa_financial_world *(__cdecl *owner)(void);
    int (__cdecl *capture_partial)(void);
    void (__cdecl *log)(const char *,...);
    void (__cdecl *hold)(int,int,int);
    const void *comp_vtable,*league_vtable,*cup_vtable;
    int (__cdecl *modern_settle)(unsigned int),(__cdecl *modern_can_advance)(unsigned int);
} fm08_uefa_private_stage_api;
// complete/native original executes before the payment/pump reentry guard.
// Credits and selector calls run OUTSIDE Runtime.state_lock, on its setup thread.
// Caller still must exclude unrelated Runtime resets/worker mutations; this
// guard is not an invented global mutex for every native consumer.
int __cdecl fm08_uefa_private_stage_complete_with_api(void *,void *,void *,const fm08_uefa_private_stage_api *);
#include "Fm08UefaPrivateLoad.h"
int __cdecl fm08_uefa_private_modern_load_stage_scope(const fm08_uefa_private_modern_load_state *,
    const fm08_uefa_runtime_status *,const void *,const void *,unsigned int);
#include "Fm08UefaCoefficientOwner.h"
// Narrow trusted projection wrapper; injectable only for OWNED checks. Production
// binds exact current game-thread/annual control/DB seed below, never a lazy getter.
typedef struct {
    unsigned int abi;void *context;
    int (__cdecl *binding_valid)(void *),(__cdecl *on_game_thread)(void *),(__cdecl *selected_ready)(void *),(__cdecl *loading)(void *);
    unsigned int (__cdecl *token)(void *),(__cdecl *date)(void *);
    int (__cdecl *export_full)(void *,fm08_uefa_runtime_full_snapshot *,unsigned int);
    const void *(__cdecl *canonical_seed)(void *);
    fm08_uefa_projection_api native;
    void (__cdecl *log)(void *,int,int),(__cdecl *hold)(void *,int,int);
} fm08_uefa_private_projection_api;
const void *__cdecl fm08_uefa_private_existing_eur_seed(const void *inline_byte_list);
int __cdecl fm08_uefa_private_projection_with_api(const fm08_uefa_runtime_full_snapshot *,unsigned int,
    const fm08_uefa_private_projection_api *);
// Narrow before-allocation correction of exactly ONE qualifying XML round.
// Numeric SYSDATA assignment preserves its existing descriptor and key. No
// generic XML editor, constructor, new node, RNG or native round is created.
typedef struct {
    unsigned int abi;void *context;
    void *(__fastcall *find)(void *,void *,unsigned int);
    void *(__fastcall *list)(void *,void *),*(__fastcall *record)(void *,void *);
    void *(__fastcall *item)(void *,void *,int);
    int (__fastcall *integer)(void *,void *);
    void *(__fastcall *assign)(void *,void *,const void *);
    const void *list_type,*record_type,*integer_type;
    int (__cdecl *held)(void *,const void *,int,int,int);
    // Compiled XML scalar attributes are often STRING_TYPE_TRAITS. Convert
    // only these two validated numeric fields using native owning copies.
    const void *string_type,*integer_descriptor;
    void (__fastcall *destroy)(void *,void *);
} fm08_uefa_private_xml_numbers_api;
//1 verified targets (including already-correct),0 refused/rolled back,
//-1 rollback failed: production caller MUST hold. Outputs are diagnostic only.
int __cdecl fm08_uefa_private_qualifier_xml_numbers(const void *,void *,int,int,int,
    const fm08_uefa_private_xml_numbers_api *,int *,int *);
// D763A0 filters explicit phase-fixture selectors by COMP+D8. Refresh only
// that selector's year before phase0 construction; retain dates and pairs.
int __cdecl fm08_uefa_private_phase_xml_year(const void *,void *,int,
    const fm08_uefa_private_xml_numbers_api *,int *,int *);
// Preserve native caller authentication while excluding projection reentry.
int __fastcall fm08_uefa_private_collect(void *,void *,void *,void *);
void __fastcall fm08_uefa_private_result(void *,void *,void *);
// D73AE0's legacy fallback asks CC[0] even while only qualifying stages exist.
// Keep every nonnull native result and every unrelated/classic receiver intact.
typedef struct {
    unsigned int abi;void *context;
    int (__cdecl *selected)(void *,const void *);
    const void *comp_vtable,*array_vtable,*cup_vtable;
} fm08_uefa_private_stage_fallback_api;
#include "Fm08UefaPrivateLoad.h"
// Read-only exception for an AUTHENTICATED World3 native archive reader.
// It does not finish/release a load or permit callbacks that mutate Runtime.
int __cdecl fm08_uefa_private_load_stage_scope(const fm08_uefa_private_world_load_state *,
    const fm08_uefa_runtime_status *,const void *,const void *,unsigned int);
const void *__cdecl fm08_uefa_private_qualifier_stage_fallback(const void *,const void *,
    const fm08_uefa_private_stage_fallback_api *);
unsigned int __cdecl fm08_uefa_private_stage_fallback_guard(unsigned char *,unsigned int,
    const void *,const void *);
// E23440 is the old aggregate pick/clear for unloaded European nations.
// 1: an authenticated modern annual plan owns admission; 2: stock passthrough;
// -1: selected modern owner is inconsistent, fail closed rather than repick.
int __cdecl fm08_uefa_private_seed_unloaded_scope(const void *,const void *,
    const fm08_uefa_runtime_full_snapshot *,int,int);

// Obsolete June Fair Play access only:1 modern ownership,2 passthrough,-1 refuse.
// Does not mutate seed, award places or suppress fair-play result statistics.
int __cdecl fm08_uefa_private_seed_fairplay_scope(const void *,const void *,
    const fm08_uefa_runtime_full_snapshot *,int,int,int);

// Diagnostic forwarding contract; the production observer only reads source
// objects and logs, then the exact native DDT parser always runs once.
typedef void (__fastcall *fm08_uefa_retention_original)(void *,void *,void *,void *);
typedef void (__cdecl *fm08_uefa_retention_observer)(const void *,int);
int __cdecl fm08_uefa_private_retention_dispatch(void *,void *,void *,
    fm08_uefa_retention_original,fm08_uefa_retention_observer);

// Final native retention call only: preserve original result, extend exact marked empty CLUBs.
typedef int (__fastcall *fm08_uefa_retention_predicate)(void *,void *);
int __cdecl fm08_uefa_private_retain_dispatch(void *,int,fm08_uefa_retention_predicate,int *);

// Both pinned XML cash endpoints use thiscall(STAGE, five stack arguments), RET20.
// Observer is optional and read-only; the native original runs exactly once.
typedef struct {
    unsigned int endpoint;void *stage,*team;unsigned int p2,p3,p4,p5;
} fm08_uefa_xml_award_call;
typedef void (__fastcall *fm08_uefa_xml_award_original)(void *,void *,void *,unsigned int,unsigned int,unsigned int,unsigned int);
typedef void (__cdecl *fm08_uefa_xml_award_observer)(void *,const fm08_uefa_xml_award_call *,int);
/* Pure startup decoder. Does not invoke stored native addresses. */
int __cdecl fm08_uefa_private_seed_config(const unsigned char *,unsigned int,unsigned char *,fm08_uefa_runtime_config *);
int __cdecl fm08_uefa_private_xml_award_dispatch(const fm08_uefa_xml_award_call *,
    fm08_uefa_xml_award_original,fm08_uefa_xml_award_observer,void *);
