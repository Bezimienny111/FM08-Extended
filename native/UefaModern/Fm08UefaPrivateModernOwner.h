#pragma once
#include "Fm08UefaPrivateTransport.h"
#include "Fm08UefaPrivateLoad.h"
#include "Fm08UefaPrivateMoney.h"

typedef struct {
    unsigned int abi,bytes,configured,reserved;
    unsigned char policy[32];
} fm08_uefa_private_modern_policy_state;
extern fm08_uefa_private_modern_policy_state fm08_uefa_private_modern_policy;
int __cdecl fm08_uefa_private_modern_policy_ready(void);

// Explicit selector2 only. Legacy selection remains unchanged until stage,
// annual, load and managed dispatch are all switched together.
int __cdecl fm08_uefa_private_modern_before_setup(void);
int __cdecl fm08_uefa_private_modern_after_setup(void);
int __cdecl fm08_uefa_private_modern_begin_load(unsigned int);
int __cdecl fm08_uefa_private_modern_capture_now(void *);
int __cdecl fm08_uefa_private_modern_export_full(fm08_uefa_runtime_full_snapshot *,unsigned int);
int __cdecl fm08_uefa_private_modern_capture_full(fm08_uefa_runtime_full_snapshot *,unsigned int);
int __cdecl fm08_uefa_private_modern_retain_full(const fm08_uefa_runtime_full_snapshot *,unsigned int,unsigned int,unsigned int);
int __cdecl fm08_uefa_private_modern_ack_qualifying(const fm08_uefa_qualifying_state *,unsigned int,unsigned int,unsigned int);
int __cdecl fm08_uefa_private_modern_can_advance(unsigned int);
const fm08_uefa_private_modern_load_owner *__cdecl fm08_uefa_private_modern_load_bind(void);
// Called only by an already verified owning game-thread stage wrapper.
// Not an attach/export endpoint and never invoked by a worker query.
int __cdecl fm08_uefa_private_modern_money(unsigned int,unsigned int,unsigned int);
