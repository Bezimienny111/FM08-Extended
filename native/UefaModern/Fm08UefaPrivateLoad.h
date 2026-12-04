#pragma once
#include "Fm08UefaRuntime.h"
#include <wchar.h>

typedef struct {
    unsigned int abi, bytes;
    volatile long phase;
    unsigned int generation;
    volatile long active;
    unsigned int thread, epoch, token, date;
    volatile long begin_decision, prestate_decision, finish_decision;
    unsigned int path_chars;
    int result;
    unsigned int expected_events, has_companion;
    wchar_t path[1024];
    fm08_uefa_runtime_full_snapshot restore;
    fm08_uefa_qualifier_metadata qualifying_metadata;
    volatile long log_writing;
    unsigned int log_serial;
    char log_messages[64][256];
} fm08_uefa_private_load_state;

typedef struct {
    void *database;
    unsigned int (__cdecl *token)(void);
    unsigned int (__cdecl *date)(void);
    void (__cdecl *yield)(void);
    uefa_qualifying_draw_callback qualifying_draw;
    void *qualifying_context;
    compdraw_rnd_t random;
    void *random_context;
    complg_log_t log;
    // Optional for legacy owned fixtures; production required-World binds it.
    // action0 polls the held phase7 coefficient owner; action1 proves readiness
    // immediately before managed ACK2 can release the native load thread.
    int (__cdecl *coefficient_load)(unsigned int);
} fm08_uefa_private_load_api;

extern fm08_uefa_private_load_state fm08_uefa_private_load_control;
// Shared game-thread diagnostics retained in the existing bounded owner ring.
// Internal source binding, not a new transport ABI or a filesystem logger.
void __cdecl fm08_uefa_private_log(const char *format,...);
void __cdecl fm08_uefa_private_load_begin(unsigned int mode);
void __cdecl fm08_uefa_private_load_open(const wchar_t *path,const wchar_t *mode,void *file);
void __cdecl fm08_uefa_private_load_end(void);
// Same implementation with explicit read/yield bindings for owned non-FM x86
// checks. These core helpers are not exported by the production DLL.
int fm08_uefa_load_begin_with_api(unsigned int mode,const fm08_uefa_private_load_api *api);
int fm08_uefa_load_open_with_api(const wchar_t *path,const wchar_t *mode,void *file,const fm08_uefa_private_load_api *api);
int fm08_uefa_load_end_with_api(const fm08_uefa_private_load_api *api);
#include "Fm08UefaWorld.h"
enum { FM08_UEFA_WORLD_LOAD_ABI=4,FM08_UEFA_WORLD_LOAD_BYTES=1099848 };
typedef struct {
    unsigned int abi,bytes;volatile long phase;unsigned int generation;
    volatile long active;unsigned int thread,epoch,token,date;
    volatile long begin_decision,prestate_decision,finish_decision;
    unsigned int path_chars;int result;unsigned int expected_events,has_companion;
    wchar_t path[1024];fm08_uefa_world_snapshot restore;
    fm08_uefa_qualifier_metadata qualifying_metadata;
    volatile long log_writing;unsigned int log_serial;char log_messages[64][256];
} fm08_uefa_private_world_load_state;
extern fm08_uefa_private_world_load_state fm08_uefa_private_world_load_control;
int fm08_uefa_world_load_begin_with_api(unsigned int,const fm08_uefa_private_load_api *);
int fm08_uefa_world_load_open_with_api(const wchar_t *,const wchar_t *,void *,const fm08_uefa_private_load_api *);
int fm08_uefa_world_load_end_with_api(const fm08_uefa_private_load_api *);
// Trusted FinancialWorld callbacks; metadata/context come from this held load.
int __cdecl fm08_uefa_private_world_load_ready(unsigned int);
int __cdecl fm08_uefa_private_world_prepare_raw(const fm08_uefa_runtime_full_snapshot *,unsigned int,unsigned int,int initial);
int __cdecl fm08_uefa_private_world_finish_raw(unsigned int,unsigned int);

// Explicit modern-money load channel, matching managed ModernAbi5. Defining
// this layout does not activate it: native owner callbacks/dispatch must be
// installed together before the policy2 deployment guard can be opened.
#include "Fm08UefaWorld4.h"
enum { FM08_UEFA_MODERN_LOAD_ABI=5,FM08_UEFA_MODERN_LOAD_BYTES=8262444 };
typedef struct {
    unsigned int abi,bytes;volatile long phase;unsigned int generation;
    volatile long active;unsigned int thread,epoch,token,date;
    volatile long begin_decision,prestate_decision,finish_decision;
    unsigned int path_chars;int result;unsigned int expected_events,has_companion;
    wchar_t path[1024];fm08_uefa_world4_snapshot restore;
    fm08_uefa_qualifier_metadata qualifying_metadata;
    volatile long log_writing;unsigned int log_serial;char log_messages[64][256];
} fm08_uefa_private_modern_load_state;
typedef struct {
    void *context;
    int (__cdecl *begin)(void *,unsigned int);
    int (__cdecl *restore)(void *,const fm08_uefa_world4_snapshot *,unsigned int,unsigned int);
    int (__cdecl *retry_finish)(void *,unsigned int);
    int (__cdecl *retain)(void *,const fm08_uefa_world4_snapshot *,unsigned int,unsigned int,unsigned int);
} fm08_uefa_private_modern_load_owner;
extern fm08_uefa_private_modern_load_state fm08_uefa_private_modern_load_control;
void __cdecl fm08_uefa_private_modern_log_message(const char *);
int __cdecl fm08_uefa_private_modern_load_ready(unsigned int);
int __cdecl fm08_uefa_private_modern_prepare_raw(const fm08_uefa_runtime_full_snapshot *,unsigned int,unsigned int,int);
int __cdecl fm08_uefa_private_modern_finish_raw(unsigned int,unsigned int);
int fm08_uefa_modern_load_begin_with_api(unsigned int,const fm08_uefa_private_load_api *,const fm08_uefa_private_modern_load_owner *);
int fm08_uefa_modern_load_open_with_api(const wchar_t *,const wchar_t *,void *,const fm08_uefa_private_load_api *);
int fm08_uefa_modern_load_end_with_api(const fm08_uefa_private_load_api *);
