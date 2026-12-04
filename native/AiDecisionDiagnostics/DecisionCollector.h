#ifndef FM08_AI_DECISION_COLLECTOR_H
#define FM08_AI_DECISION_COLLECTOR_H
#include <windows.h>
#include <stdint.h>
#ifndef FM08_AI_EVENTS
#define FM08_AI_EVENTS 4096u
#endif
#ifndef FM08_AI_ATTEMPTS
#define FM08_AI_ATTEMPTS 128u
#endif
#define FM08_AI_ABI 1u
#define FM08_AI_SCREEN 1u
#define FM08_AI_PENDING 2u
#define FM08_AI_BEGIN 1u
#define FM08_AI_RETURN 2u
/* Observer storage only. The caller must independently resolve canonical UIDs
 * synchronously; neither a pointer nor a list index is accepted as a UID proof.
 * No installer, process access, player write, native call or offer grant. */
typedef struct fm08_ai_context {
    /* club_uid is the canonical destination TEAM UID (public club identity),
     * not the distinct technical CLUB-record UID. */
    uint32_t generation, thread, packed_date, person_uid, club_uid;
    uint32_t person_pointer, context_pointer, verified_uids;
} fm08_ai_context;
typedef struct fm08_ai_event {
    uint32_t sequence, attempt, kind, stage, raw_result;
    fm08_ai_context context;
} fm08_ai_event;
typedef struct fm08_ai_attempt {
    uint32_t id, kind;
    fm08_ai_context context;
} fm08_ai_attempt;
typedef struct fm08_ai_collector {
    uint32_t abi, bytes, enabled, generation, next_attempt, count;
    volatile LONG lock, busy_drops, exhausted, invalid, overwritten;
    fm08_ai_attempt active[FM08_AI_ATTEMPTS];
    fm08_ai_event events[FM08_AI_EVENTS];
} fm08_ai_collector;
/* Initialize/reset only when the diagnostic hook cannot be executing. */
void fm08_ai_initialize(fm08_ai_collector *state, uint32_t generation);
uint32_t fm08_ai_begin(fm08_ai_collector *state, uint32_t kind,
    const fm08_ai_context *context);
int fm08_ai_return(fm08_ai_collector *state, uint32_t attempt, uint32_t kind,
    const fm08_ai_context *context, uint32_t raw_eax);
#endif
