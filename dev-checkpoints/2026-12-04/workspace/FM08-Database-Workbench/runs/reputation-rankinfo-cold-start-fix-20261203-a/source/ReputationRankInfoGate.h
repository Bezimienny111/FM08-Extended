#pragma once
#include "ReputationRankInfoOwner.h"

enum { FM08_REP_LOOKUP=1,FM08_REP_REPLACE=2,FM08_REP_CLEAR=3,FM08_REP_YEAR=4,FM08_REP_TEARDOWN=5 };
/* mode0 confirmed stock,1 stable modern,2 held native world load,3 held annual.
 * The native adapter must attest held epoch/thread BEFORE advertising2/3. */
typedef struct {unsigned int epoch,token;int mode;} fm08_reputation_rankinfo_gate_frame;
typedef struct {
    unsigned int abi;void *context;fm08_reputation_rankinfo_owner *owner;
    int (__cdecl *frame)(void *,fm08_reputation_rankinfo_gate_frame *);
    void (__cdecl *yield)(void *);
} fm08_reputation_rankinfo_gate_api;
/*1 guarded (finally leave required),0 original stock without leave,-1 HOLD.
 * No original/native function executes under an owner or Runtime lock. */
int __cdecl fm08_reputation_rankinfo_gate_enter(const fm08_reputation_rankinfo_gate_api *,int);
int __cdecl fm08_reputation_rankinfo_gate_leave(const fm08_reputation_rankinfo_gate_api *,int);
/* Only exact proven cache-warmer call sites, on the active writer/load thread.
 * The original getter is called unchanged; this never admits a modern read. */
int __cdecl fm08_reputation_rankinfo_gate_warm(const fm08_reputation_rankinfo_gate_api *,unsigned int);
/* A root destructor must not introduce a DATABASE lookup into callbacks.
 * Exact warmers remain separate; borrowed world/annual scopes never read. */
int __cdecl fm08_reputation_rankinfo_gate_reader(const fm08_reputation_rankinfo_gate_api *);
