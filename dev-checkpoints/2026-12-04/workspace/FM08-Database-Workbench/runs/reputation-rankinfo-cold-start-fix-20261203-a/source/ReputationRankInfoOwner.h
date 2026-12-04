#pragma once
#include "ReputationRankInfoQuery.h"
#include "Fm08UefaQualifying.h"

typedef struct fm08_reputation_rankinfo_owner fm08_reputation_rankinfo_owner;
enum { FM08_REP_RANK_REFUSE=-1,FM08_REP_RANK_REENTRANT=-2,
    FM08_REP_RANK_READY=1,FM08_REP_RANK_DRAINING=2 };
#define FM08_REP_RANK_YEARS 301
#define FM08_REP_RANK_LEASES 256

fm08_reputation_rankinfo_owner *__cdecl fm08_reputation_rankinfo_owner_create(void);
/* Destruction requires external unpublication and joined callers,not just an
 * empty lease count. Production may retain this small owner until process exit. */
int __cdecl fm08_reputation_rankinfo_owner_destroy(fm08_reputation_rankinfo_owner *);
/* Close admission BEFORE native reset/free/year changes. No spin/wait/native
 * call. READY permits reset/publication;DRAINING requires retry after readers
 * finish;REENTRANT must abort/unwind rather than wait on this thread itself. */
int __cdecl fm08_reputation_rankinfo_owner_begin_world(fm08_reputation_rankinfo_owner *,unsigned int);
int __cdecl fm08_reputation_rankinfo_owner_begin_annual(fm08_reputation_rankinfo_owner *,unsigned int,unsigned int);
/* No reset/new plan occurred: the native owner returned ALREADY_PREPARED. */
int __cdecl fm08_reputation_rankinfo_owner_resume_annual(fm08_reputation_rankinfo_owner *,unsigned int,unsigned int);
/* A confirmed classic load has no modern book. Retire the pending writer
 * without opening read admission; a later load may use a different thread. */
int __cdecl fm08_reputation_rankinfo_owner_finish_classic(fm08_reputation_rankinfo_owner *,unsigned int);
/* Same-world native archive replacement: close/drain, mutate only on READY,
 * then reopen the unchanged count book. Publication is prohibited here. */
int __cdecl fm08_reputation_rankinfo_owner_begin_archive(fm08_reputation_rankinfo_owner *,unsigned int,unsigned int);
int __cdecl fm08_reputation_rankinfo_owner_finish_archive(fm08_reputation_rankinfo_owner *,unsigned int,unsigned int);
/* Mark READY archive mutation as actively executing. Only its owning thread
 * may acquire nested getter reads; other readers/writers stay excluded. */
int __cdecl fm08_reputation_rankinfo_owner_start_archive(fm08_reputation_rankinfo_owner *,unsigned int,unsigned int);
int __cdecl fm08_reputation_rankinfo_owner_retire_archive(fm08_reputation_rankinfo_owner *,unsigned int,unsigned int);
/* A partially executed native mutation cannot be reopened/reloaded in place. */
int __cdecl fm08_reputation_rankinfo_owner_abort_archive(fm08_reputation_rankinfo_owner *,unsigned int,unsigned int);
/* Borrow an already held WORLD(kind0)/ANNUAL(kind1) mutation on this thread.
 * WORLD token may change during deserialization; epoch/thread/readers still
 * must match. This does not start/reopen or grant a native mutation itself. */
int __cdecl fm08_reputation_rankinfo_owner_mutation_ready(fm08_reputation_rankinfo_owner *,unsigned int,unsigned int,unsigned int);
/* Caller holds immutable,authenticated complete graphs throughout this call.
 * Cold publication only;copies counts,not process pointers. A same-world update
 * preserves every historical count and may append one consecutive season. */
int __cdecl fm08_reputation_rankinfo_owner_publish(fm08_reputation_rankinfo_owner *,unsigned int,unsigned int,
    const fm08_uefa_qualifying_state *,unsigned int,unsigned int);
/* Query adapter fills current/archive from its canonical resolver AFTER this
 * lease is acquired. These functions do not establish native COMP identity. */
int __cdecl fm08_reputation_rankinfo_owner_acquire(fm08_reputation_rankinfo_owner *,int,int,fm08_reputation_rankinfo_lease *);
/* Enter without reading any COMP. Select converts that same held lease to a
 * particular year; an already admitted reader may finish while closing. */
int __cdecl fm08_reputation_rankinfo_owner_enter(fm08_reputation_rankinfo_owner *,fm08_reputation_rankinfo_lease *);
int __cdecl fm08_reputation_rankinfo_owner_enter_writer(fm08_reputation_rankinfo_owner *,fm08_reputation_rankinfo_lease *);
/* Actual constructor only: pin a fresh/retired world with NO count book.
 * 1 granted,0 use existing published/load lifecycle,-1 refuse. Never selectable
 * as a year/count lease; a pending new world must drain this pin first. */
int __cdecl fm08_reputation_rankinfo_owner_enter_unpublished(fm08_reputation_rankinfo_owner *,fm08_reputation_rankinfo_lease *);
/* Foreign stock warmer only: never published, loaded, retired or draining. */
int __cdecl fm08_reputation_rankinfo_owner_enter_fresh(fm08_reputation_rankinfo_owner *,fm08_reputation_rankinfo_lease *);
int __cdecl fm08_reputation_rankinfo_owner_check_unpublished(fm08_reputation_rankinfo_owner *,const fm08_reputation_rankinfo_lease *);
int __cdecl fm08_reputation_rankinfo_owner_select(fm08_reputation_rankinfo_owner *,int,int,fm08_reputation_rankinfo_lease *);
int __cdecl fm08_reputation_rankinfo_owner_check_read(fm08_reputation_rankinfo_owner *,const fm08_reputation_rankinfo_lease *);
int __cdecl fm08_reputation_rankinfo_owner_check(fm08_reputation_rankinfo_owner *,const fm08_reputation_rankinfo_lease *);
int __cdecl fm08_reputation_rankinfo_owner_release(fm08_reputation_rankinfo_owner *,unsigned __int64);
