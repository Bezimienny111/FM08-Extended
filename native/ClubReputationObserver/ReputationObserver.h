#ifndef FM08_REPUTATION_OBSERVER_H
#define FM08_REPUTATION_OBSERVER_H
#include <windows.h>
#include <stdint.h>
#define FM08_REP_ABI 1u
#define FM08_REP_CAPACITY 8192u
#define FM08_REP_TEAM_VTABLE 0x015A9E0Cu
/* Entry attempts, NOT proof the following native store completed. Raw stack
 * words are diagnostic values, not an unwound or authenticated call chain. */
typedef struct fm08_rep_event {
    volatile LONG sequence;
    uint32_t generation, packed_date, thread, caller, team, uid, kind;
    uint32_t raw54, raw5c;
    int32_t signed60;
    uint32_t old_reputation, requested_word, raw_argument;
    uint32_t stack_words, stack[8];
} fm08_rep_event;
typedef struct fm08_rep_observer {
    uint32_t abi, bytes, enabled, generation;
    volatile LONG lock, count, busy_drops, refused, exhausted;
    fm08_rep_event events[FM08_REP_CAPACITY];
} fm08_rep_observer;
typedef struct fm08_rep_binding {
    fm08_rep_observer *observer;
    const volatile uint32_t *packed_date, *generation;
    const volatile LONG *load_phase, *load_active;
} fm08_rep_binding;
/* Initialize/bind only while the entry cannot execute. No installer, native
 * accessor, process access, game write, allocation, file I/O or engine call. */
void fm08_rep_initialize(fm08_rep_observer *state, uint32_t generation);
void fm08_rep_bind(const fm08_rep_binding *binding, uint32_t continuation);
void __cdecl fm08_rep_observe(const uint32_t *pushad_frame);
void fm08_rep_entry(void);
#endif
