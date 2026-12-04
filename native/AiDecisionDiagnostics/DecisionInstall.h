#ifndef FM08_AI_DECISION_INSTALL_H
#define FM08_AI_DECISION_INSTALL_H
#include "DecisionWrapper.h"
#define FM08_AI_CONTROL_ABI 1u
typedef struct fm08_ai_diagnostic_control {
    uint32_t abi,bytes;
    volatile LONG installed,gate,phase;
    volatile uint32_t generation,world_token;
    volatile LONG in_flight,admission_drops,invalid_transitions,transitions;
} fm08_ai_diagnostic_control;
__declspec(dllexport) extern fm08_ai_collector fm08_ai_events;
__declspec(dllexport) extern fm08_ai_diagnostic_control fm08_ai_control;
int fm08_ai_diagnostic_preflight(const unsigned char *image,uint32_t size);
/* PRIVATE, optional, default0. Caller is existing full-SHA-pinned owner while
 * original game entry is held. This function is never an attach/hotpatch API.
 * Failure disables observation, not native AI/gameplay. No files are changed. */
int fm08_ai_diagnostic_install_before_entry(int private_enabled,int owned_entry_held);
/* A single native host owner invokes these callbacks serially. Host calls begin
 * BEFORE any new/load-world transition and ready only AFTER
 * native load/new-world completion. Returns1=ready/drained,0=not ready,-1=bad
 * diagnostic request. Never wait or propagate a diagnostic refusal to FM. */
__declspec(dllexport) int __cdecl fm08_ai_generation_begin(uint32_t generation);
__declspec(dllexport) int __cdecl fm08_ai_generation_ready(uint32_t generation,uint32_t world_token,int native_world_stable);
__declspec(dllexport) void __cdecl fm08_ai_diagnostic_disable(void);
int __cdecl fm08_ai_observation_acquire(void);
void __cdecl fm08_ai_observation_release(void);
#ifdef FM08_PRIVATE_DOMESTIC_PERMIT
extern int fm08_private_domestic_permit_install_result;
#define FM08_PRIVATE_LEASE_ENABLED() (fm08_ai_control.installed==1 || fm08_private_domestic_permit_install_result==1)
#else
#define FM08_PRIVATE_LEASE_ENABLED() (fm08_ai_control.installed==1)
#endif
#endif
