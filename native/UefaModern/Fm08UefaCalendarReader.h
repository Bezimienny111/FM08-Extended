#pragma once
#include "Fm08UefaRuntime.h"
#include "Fm08UefaScore.h"

typedef struct {int competition_uid,season,home_uid,away_uid;unsigned int native_date;} fm08_uefa_calendar_record;
typedef struct {
    unsigned int abi,bytes;int season,count;
    fm08_uefa_calendar_record records[396];
} fm08_uefa_calendar_snapshot;
typedef struct {
    unsigned int abi;
    const void *manager;
    int categories; // signed byte at01B1FB38, copied by DA8CF0 at allocation
    const void *fixture_array_vtable,*year_array_vtable;
    const void *fixture_vtable,*past_fixture_vtable,*short_date_vtable;
    void *database;
    uefa_team_lookup team_lookup,competition_lookup;
    const void *competitions[3]; // freshly resolved canonical CL/EL/Conference
} fm08_uefa_calendar_api;
// Trusted game-thread safe point AFTER all three native phase fixtures exist.
// STATIC pinned157f484b: DB6EB0 calls DA9950 on its SAME receiver; the root
// is [global01B1FAB8] itself. D521A0/DAEAD0 return a DIFFERENT service at
// owner+5F0 and must NOT supply this calendar. RUNTIME FM12296 confirms
// root year2007/flag1/history VT015FC470 and actual UEFA fixture buckets.
// Manager day[366] -> category[c] -> SHORT_POINTER_ARRAY(+4data,+8count).
// Calendar year+5CA, root flag+5CC, existing year managers atroot+5E0.
// Never calls DA9A80(year,1): that getter can allocate and load fixture files.
// Pinned vtables: fixture-array015FC378, year-array015FC470,
// current fixture0152CFD0, past fixture0152CC74, SI_SHORT_DATE0121A5BC.
// Source must be the authenticated current Full ABI2 active-phase export.
// Returns1 complete396,0 not yet available,-1 invalid input/native object.
// All failures leave output byte-identical; no native writes/calls/RNG/IO.
// native_date = year<<16 | ZERO-BASED day of year; caller converts directly
// to DateOnly(year,1,1).AddDays(day), with no shift/rebase/XML replacement.
int __cdecl fm08_uefa_read_phase_calendar(const fm08_uefa_runtime_full_snapshot *source,
    const fm08_uefa_calendar_api *api,fm08_uefa_calendar_snapshot *output,unsigned int bytes);

enum { FM08_UEFA_SCORE_ARCHIVE_ABI=1,FM08_UEFA_SCORE_ARCHIVE_MAX=1800,
    FM08_UEFA_SCORE_ARCHIVE_BYTES=50416,
    UEFA_ARCHIVE_MISSING_YEAR=1,UEFA_ARCHIVE_MISSING_FIXTURE=2,UEFA_ARCHIVE_PENDING_SCORE=3,
    UEFA_ARCHIVE_INVALID=4,UEFA_ARCHIVE_CAPACITY=5 };
typedef struct {
    int competition_uid,season,stage,home_uid,away_uid;
    unsigned int native_date,packed_goals; // home bits0..7,away8..15,upper16 zero
} fm08_uefa_score_archive_record;
typedef struct {
    unsigned int abi,bytes;int season,count;
    fm08_uefa_score_archive_record records[FM08_UEFA_SCORE_ARCHIVE_MAX];
} fm08_uefa_score_archive;
typedef struct {
    int reason,missing_year,expected,found,missing_index;
} fm08_uefa_score_archive_progress;
typedef const void *(__cdecl *fm08_uefa_load_existing_calendar_year)(void *,int);
typedef struct {
    const fm08_uefa_calendar_api *calendar;
    const fm08_uefa_score_api *score;
    // Optional trusted operation, defaultNULL. Must return stable retained year
    // objects without evicting the other requested year. Native DA9A80(year,1)
    // is NOT bound: its DA83F0 path can SAVE existing fixture files.
    fm08_uefa_load_existing_calendar_year load_existing_year;
    void *load_context;
} fm08_uefa_score_archive_api;
// Held season end BEFORE reset: activeFull3/7,19qualrounds+all3finals complete.
// Exact expected oriented coverage: resolved annual pairs(2legs),LPmatrix396,
// native bracket23ties/45games per cup. No guessed results, dates or BYE games.
//1 complete,0 pending(missing year/fixture/current score),-1 invalid/unsupported.
// Output stays unchanged on0/-1; progress is diagnostic. Packet is50416<=51928.
// Caller binds capturedFull/token/date/epoch to the SAME held native world;
// packet carries no independent world identity. No native setter/RNG/implicit
// file IO; an optional caller-provided loader is an explicitly separate trusted
// operation whose effects/lifetime the caller owns. DA9A80 is never called here.
int __cdecl fm08_uefa_read_score_archive(const fm08_uefa_runtime_full_snapshot *source,
    const fm08_uefa_score_archive_api *api,fm08_uefa_score_archive *output,unsigned int bytes,
    fm08_uefa_score_archive_progress *progress);
// One completed league phase, BEFORE knockout finals. Same exact score packet,
// but only its144/108 matrix-defined matches. Full-season archive guards above
// stay unchanged; native identities/completed stage/card rows remain required.
int __cdecl fm08_uefa_read_phase_scores(const fm08_uefa_runtime_full_snapshot *,int,
    const fm08_uefa_score_archive_api *,fm08_uefa_score_archive *,unsigned int,fm08_uefa_score_archive_progress *);
