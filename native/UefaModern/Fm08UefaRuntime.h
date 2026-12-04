#pragma once
#include <stddef.h>
#include <string.h>
#include "Fm08UefaHost.h"
#include "Fm08UefaBracket.h"
#include "Fm08UefaRank.h"
#include "Fm08UefaCards.h"
#include "Fm08UefaQualifying.h"
#include "Fm08UefaDraw.h"
#include "Fm08UefaQualifierDraw.h"
#include "Fm08UefaAllocationView.h"
#include "Fm08UefaClubInfo.h"

typedef int (__fastcall *uefa_stage_index)(void *node, void *unused);
typedef int (__fastcall *uefa_entrant_collector)(void *comp, void *unused, void *node, void *array);
typedef void (__fastcall *uefa_stage_complete)(void *comp, void *unused, void *stage);
typedef int (__cdecl *uefa_discipline_points)(void *comp, int team_uid, int *points);
typedef void (__fastcall *uefa_comp_result)(void *comp, void *unused, void *stats);
#define FM08_UEFA_RESULT_CALLER 0x00DAEDD3u

// Configure once before either hook can run, in an owned fresh process. This
// module never attaches, installs patches, reads a file, or starts FM itself.
typedef struct {
    unsigned int abi;
    fm08_uefa_factory_api factory;
    void *database;
    uefa_team_lookup team_lookup;
    uefa_stage_index stage_index;
    uefa_entrant_collector original_collector; // verified six-byte trampoline
    int slot_uids[3][36]; // CL, EL, Conference; copied, not borrowed
    // ABI4: true native boundaries and an explicit DATABASE COMP resolver.
    // them in one owned configuration prevents a partially configured hook.
    uefa_stage_complete original_completion;
    const void *league_vtable, *cup_vtable;
    uefa_discipline_points discipline;
    fm08_uefa_rank_row phase_seed[3][36];
    unsigned int bracket_decisions[3];
    uefa_comp_result original_result;
    uefa_team_lookup competition_lookup; // C21500 thiscall DATABASE, ret4
} fm08_uefa_runtime_config;

typedef struct {
    int configured, setup_calls, setup_status, entry_calls, last_uid, last_stage;
    int last_error; //1:config,2:setup,3:stage,4:entries,5:bracket,6:table,7:discipline,8:result,9:world,10:annual not ready,11:phase draw failure
    int entries[3];
    int completion_calls;
    unsigned int completed_stages[3], event_sequence;
    int result_calls, duplicate_results;
    int world_mode; //0:unclassified,1:classic passthrough,2:enhanced,3:rejected
    unsigned int world_epoch;
} fm08_uefa_runtime_status;

typedef struct {
    fm08_uefa_bracket bracket;
    int winners[23], completed;
} fm08_uefa_runtime_knockout;

typedef struct {
    int team_a, team_b; // canonical ascending UID pair, not process pointers
    fm08_uefa_match_cards cards; // side0=A,side1=B
} fm08_uefa_card_fixture;
typedef struct {
    int count, problem;
    int points[36], games[36]; // same owned slot order as runtime configuration
    fm08_uefa_card_fixture fixtures[144];
} fm08_uefa_card_ledger;

// Pointer-free, fixed-width native transport, copied under one runtime lock.
// This is not the on-disk .uefa format; its managed bridge must still supply
// the verified world/native-save identity, pair matrix, dates and rules hash.
typedef struct {
    unsigned int abi, bytes;
    fm08_uefa_runtime_status status;
    int slot_uids[3][36];
    fm08_uefa_rank_row phase_seed[3][36];
    unsigned int bracket_decisions[3];
    fm08_uefa_runtime_knockout knockout[3];
    fm08_uefa_card_ledger cards[3];
} fm08_uefa_runtime_snapshot;

int __cdecl fm08_uefa_runtime_export(fm08_uefa_runtime_snapshot *output, unsigned int capacity);
unsigned int __cdecl fm08_uefa_runtime_snapshot_size(void);
// Lifecycle controller ONLY, at the verified load boundary before native world
// consumers resume. The managed session must validate the exact .fm/.uefa pair
// and world identity BEFORE calling restore. No live process pointer persists.
int __cdecl fm08_uefa_runtime_begin_world(void *database, unsigned int epoch);
int __cdecl fm08_uefa_runtime_restore(const fm08_uefa_runtime_snapshot *input,
    unsigned int bytes, unsigned int expected_epoch);
// Preload independent mod state after the exact .fm companion is verified but
// BEFORE the native archive reconstructs its phases. No native object mutation.
int __cdecl fm08_uefa_runtime_prepare_restore(const fm08_uefa_runtime_snapshot *input,
    unsigned int bytes, unsigned int expected_epoch);
int __cdecl fm08_uefa_runtime_finish_load(unsigned int epoch, unsigned int watermark);
int __cdecl fm08_uefa_runtime_ready(void);
typedef struct {int season,winner,runner;unsigned int epoch;} fm08_uefa_runtime_final_pair;
int __cdecl fm08_uefa_runtime_read_final_pair(const void *,fm08_uefa_runtime_final_pair *);
// Read-only pre-allocation gate for native D7C950 stage construction. Returns
// 1 for an available modern stage,0 for a deferred stage,-1 for invalid modern
// state,2 for an untouched other/classic competition. Does not draw, adopt
// native objects, change diagnostics or consume RNG. Installer wiring separate.
int __cdecl fm08_uefa_runtime_stage_ready(const void *comp,int stage);
// Readonly size of an ACTUALLY RESOLVED ready qualifying field. No draw,
// allocation, forecast placeholders or output writes on refusal/non-qualifier.
int __cdecl fm08_uefa_runtime_qualifying_round_size(const void *,int,int *,int *);
// Annual plan is staged only after all three old finals, before COMP years
// advance. Draw callback is game-thread native code using frozen coefficient /
// association metadata and game RNG; no external owner polling is required.
// It must not wait on worker threads or call UI/native competition callbacks.
typedef int (__cdecl *uefa_qualifying_draw_callback)(void *context,int season,int node,
    const int *field,int teams,int *pairs,int *extra_ties,int *extra_count);
// callback result:1 normal success,2 approved country-exception success,0
// failure. ABI2 fields/pairs may contain stable source-tie tokens, not UIDs.
int __cdecl fm08_uefa_runtime_draw_qualifying(int node);
// Managed owner first retains this exact completed annual book in its typed
// history. This receipt is lifecycle-local; loading a world revokes it.
int __cdecl fm08_uefa_runtime_acknowledge_qualifying(const fm08_uefa_qualifying_state *history,
    unsigned int bytes,unsigned int epoch,unsigned int watermark);
int __cdecl fm08_uefa_runtime_prepare_qualifying(const fm08_uefa_qualifying_state *plan,
    uefa_qualifying_draw_callback draw,void *context);
// Production-capable seeded adapter: owns a copy of the authenticated annual
// metadata. The supplied native RNG/logger run on the caller's game thread.
int __cdecl fm08_uefa_runtime_prepare_seeded_qualifying(const fm08_uefa_qualifying_state *plan,
    const fm08_uefa_qualifier_metadata *metadata,compdraw_rnd_t random,void *context,complg_log_t log);
// Trusted NEW-career owner only, default OFF. Arm after configure and BEFORE
// setup/entries/consumers. This is not a loaded-world or renewal escape hatch.
// Placeholder startup108 remain technical seeds, never earned phase entrants.
int __cdecl fm08_uefa_runtime_enable_initial_qualifying(void);
// Narrow initial pre-allocation adoption, before a phase0 collector can run.
// Preflight all canonical cups/years before binding; no collector or RNG.
//1 bound,0 not yet ready/not initial,-1 invalid canonical/year agreement.
int __cdecl fm08_uefa_runtime_bind_initial_cups(void);
// Fresh, unspent initial owner ONLY. entry_date is native 01B1EE1C+4,
// populated by 46AE00 before competition setup; it is NOT the simulation clock.
// Select the approved 2006/07 or 2007/08 initial season. Atomically changes
// only the three canonical COMP+D8 words, never history, fixtures or dates.
// 1 unchanged,2 aligned to2006,0 not fresh,-1 invalid input/canonical state.
int __cdecl fm08_uefa_runtime_select_initial_season(unsigned int current_date,unsigned int entry_date);
// Native COMP+D8 must equal plan.season, with zero phase sporting state. The
// authenticated CL titleholder must have a direct CL league-phase place. It is
// supplied by the trusted annual input owner, not guessed from placeholder108.
int __cdecl fm08_uefa_runtime_prepare_initial_qualifying(const fm08_uefa_qualifying_state *plan,
    const fm08_uefa_qualifier_metadata *metadata,int cl_holder_uid,
    compdraw_rnd_t random,void *context,complg_log_t log);
int __cdecl fm08_uefa_runtime_read_qualifying(fm08_uefa_qualifying_state *output,unsigned int bytes);
// Request-local actual initial allocation only. No phase-survivor counting,
// year prediction, sporting events or native object changes. Refuses loading.
int __cdecl fm08_uefa_runtime_read_allocation(fm08_uefa_allocation_view *,unsigned int *epoch);
int __cdecl fm08_uefa_runtime_read_club_info(int team,int nation,fm08_uefa_club_info_value *);
// Exact untouched NEW-career window before the first sporting plan. Native
// constructor objects may already have been replaced: do not dereference them.
// Does not authorize any modern participants, load or dirty-world fallback.
int __cdecl fm08_uefa_runtime_initial_source_pending(void);
typedef struct { int uid,nation,coefficient_milli,tie_order; } fm08_uefa_phase_seed_team;
typedef struct {
    unsigned int abi;
    int season;
    fm08_uefa_phase_seed_team teams[3][36];
    unsigned int bracket_decisions[3];
} fm08_uefa_phase_reseed;
// ABI2 is a separate opt-in transport, NOT an enlarged ABI1 packet. The
// legacy save/load channel stays blocked while annual data exists. No process
// pointers/callbacks are serialized; a trusted draw callback is supplied anew.
typedef struct {
    unsigned int abi, bytes;
    int phase_season;
    unsigned int retired_events, annual_flags, event_sequence; // flags:active1,attempted2,initial_provenance4; pending iff(flags&5)==4
    fm08_uefa_runtime_snapshot phase;
    fm08_uefa_qualifying_state annual;
    fm08_uefa_phase_reseed proposal;
    complg_draw_t plans[3];
} fm08_uefa_runtime_full_snapshot;
// Post-load identity only: native restore resets observational counters. Keep
// every sporting byte, ABI/header, active gate, epoch and watermark EXACT.
// This is not a replacement for validation or same-operation source guards.
static __inline int fm08_uefa_loaded_state_equal(const fm08_uefa_runtime_full_snapshot *a,
    const fm08_uefa_runtime_full_snapshot *b)
{
    fm08_uefa_runtime_status x,y;
    const size_t at=offsetof(fm08_uefa_runtime_full_snapshot,phase)+offsetof(fm08_uefa_runtime_snapshot,status);
    const size_t end=at+sizeof x;
    if(!a||!b||a->abi!=2||b->abi!=2||a->bytes!=sizeof *a||b->bytes!=sizeof *b
        ||a->phase.abi!=1||b->phase.abi!=1||a->phase.bytes!=sizeof a->phase||b->phase.bytes!=sizeof b->phase
        ||!a->phase.status.configured||!b->phase.status.configured
        ||a->phase.status.setup_status<1||b->phase.status.setup_status<1
        ||a->phase.status.world_mode!=2||b->phase.status.world_mode!=2
        ||!a->phase.status.world_epoch||!b->phase.status.world_epoch)return 0;
    x=a->phase.status;y=b->phase.status;
    x.setup_calls=y.setup_calls=0;x.entry_calls=y.entry_calls=0;
    x.last_uid=y.last_uid=0;x.last_stage=y.last_stage=0;x.last_error=y.last_error=0;
    memset(x.entries,0,sizeof x.entries);memset(y.entries,0,sizeof y.entries);
    x.completion_calls=y.completion_calls=0;x.result_calls=y.result_calls=0;x.duplicate_results=y.duplicate_results=0;
    return !memcmp(a,b,at)&&!memcmp(&x,&y,sizeof x)
        &&!memcmp((const unsigned char *)a+end,(const unsigned char *)b+end,sizeof *a-end);
}
int __cdecl fm08_uefa_runtime_loaded_state_equal(const fm08_uefa_runtime_full_snapshot *,
    const fm08_uefa_runtime_full_snapshot *);
int __cdecl fm08_uefa_runtime_export_full(fm08_uefa_runtime_full_snapshot *output,unsigned int bytes);
unsigned int __cdecl fm08_uefa_runtime_full_snapshot_size(void);
int __cdecl fm08_uefa_runtime_prepare_restore_full(const fm08_uefa_runtime_full_snapshot *input,
    unsigned int bytes,unsigned int expected_epoch,uefa_qualifying_draw_callback draw,void *context);
int __cdecl fm08_uefa_runtime_prepare_restore_seeded(const fm08_uefa_runtime_full_snapshot *input,
    unsigned int bytes,unsigned int expected_epoch,const fm08_uefa_qualifier_metadata *metadata,
    compdraw_rnd_t random,void *context,complg_log_t log);
// Explicit World3-only initial-mode restore. Ordinary Full2 restore APIs
// reject flags4/6/7. No automatic installation/channel wiring is implied here.
// flags4 with no annual has zero proposal/plans; with annual, minimal proposal
// ABI1/season/teams[0][0].uid=holder, all other proposal bytes/plans zero.
// flags6 retains the attempted full proposal with holder at teams[0][0].uid.
// flags7 is active with this provenance and the actual retained titleholder at
// proposal.teams[0][0]; holder-first pot sorting does NOT force native slot0.
// Selected mode persists in this private configuration; future activations use
// holder-first proposal rows/flags7, while intervening renewal uses flags0.
int __cdecl fm08_uefa_runtime_prepare_restore_initial(const fm08_uefa_runtime_full_snapshot *input,
    unsigned int bytes,unsigned int expected_epoch,const fm08_uefa_qualifier_metadata *metadata,
    compdraw_rnd_t random,void *context,complg_log_t log);
// Game-thread boundary before ANY new phase0 exists. Uses the compiled pinned
// XML slot matrix and fresh constrained placements, then commits all3 cups.
// Numeric tie_order is a complete frozen coefficient order, not a name/UID tie.
int __cdecl fm08_uefa_runtime_activate_phases(const fm08_uefa_phase_reseed *input,
    const complg_draw_t *plans,compdraw_rnd_t random,void *random_context,complg_log_t log);
// Production annual input comes from completed qualifiers and their OWN frozen
// metadata. Compiled solver templates are the same records as private XML.
// Draws bracket coins after full preflight, in the once-only attempted event.
int __cdecl fm08_uefa_runtime_activate_seeded_phases(compdraw_rnd_t random,
    void *random_context,complg_log_t log);
// Narrow compatibility predicate for stock86FE90: the modern single-table CL
// has no subgroup label. This does not set match detail or fabricate a group.
int __cdecl fm08_uefa_runtime_single_table_match(const void *fixture);

int __cdecl fm08_uefa_runtime_configure(const fm08_uefa_runtime_config *config);
void __cdecl fm08_uefa_runtime_setup(void *group);
int __fastcall fm08_uefa_runtime_collect(void *comp, void *unused, void *node, void *array);
void __fastcall fm08_uefa_runtime_complete(void *comp, void *unused, void *stage);
void __fastcall fm08_uefa_runtime_result(void *comp, void *unused, void *stats);
// Explicit-caller variant for owned fixture execution; production uses the
// wrapper above's intrinsic return address, never a claimed caller from a file.
void __cdecl fm08_uefa_runtime_result_from_caller(void *comp, void *stats, unsigned int caller);
int __cdecl fm08_uefa_runtime_read_cards(int uid, fm08_uefa_card_ledger *output);
int __cdecl fm08_uefa_runtime_discipline(void *comp, int team_uid, int *points);
void __cdecl fm08_uefa_runtime_read_status(fm08_uefa_runtime_status *status);
// The native table/result observers supply these only at completed-stage
// boundaries. No provisional table, inferred winner, or pointer is persisted.
int __cdecl fm08_uefa_runtime_table(int uid, const int *ranked_uids, unsigned int pair_decisions);
int __cdecl fm08_uefa_runtime_winners(int uid, const int *winners, int count);
int __cdecl fm08_uefa_runtime_read_knockout(int uid, fm08_uefa_runtime_knockout *output);
