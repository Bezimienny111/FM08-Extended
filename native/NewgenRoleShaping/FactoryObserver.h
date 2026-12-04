#ifndef FM08_NEWGEN_FACTORY_OBSERVER_H
#define FM08_NEWGEN_FACTORY_OBSERVER_H

#include <windows.h>
#include <stdint.h>

/* Diagnostic only. No installer or attribute writer is part of this module.
 * Frame offsets are a STATIC hypothesis until an actual factory observation.
 * The bounded ring overwrites oldest records and reports every overwrite;
 * callers must never treat a partial capture as exhaustive intake evidence. */
#if defined(FM08_PRIVATE_NEWGEN_SHAPING)
#define FM08_NEWGEN_OBSERVER_ABI 4u
#else
#define FM08_NEWGEN_OBSERVER_ABI 3u
#endif
#define FM08_NEWGEN_OBSERVER_CAPACITY 4096u
#define FM08_NEWGEN_STARTUP 1u
#define FM08_NEWGEN_SEASONAL 2u
#define FM08_NEWGEN_TYPED 1u
#define FM08_NEWGEN_VALID_ABILITY 2u
#define FM08_NEWGEN_VALID_RAW 4u
#define FM08_NEWGEN_REG_FULL_CONTRACT 1u
#define FM08_NEWGEN_REG_SAME_ABILITY 2u
#define FM08_NEWGEN_REG_SAME_PROFILE 4u
#define FM08_NEWGEN_REG_TRIAL_CHECKED 8u
#define FM08_NEWGEN_REG_TRIAL_APPLIED 16u
#define FM08_NEWGEN_REG_TRIAL_REFUSED 32u

typedef struct fm08_newgen_factory_event {
    uint32_t sequence, thread_id, packed_date;
    uint32_t player, person, uid, person_index;
    uint32_t caller, family, flags;
    uint32_t raw_arguments[7]; /* Tail stack scratch, not original call arguments. */
    int16_t ca, pa;
    uint16_t x87_control, donor_present;
    unsigned char attributes[80];
    uint32_t registration_site, club_uid, registration_flags;
#if defined(FM08_PRIVATE_NEWGEN_SHAPING)
    uint32_t applied_profile_hash;
#endif
} fm08_newgen_factory_event;

typedef struct fm08_newgen_factory_observer {
    uint32_t abi, bytes, enabled;
    volatile LONG lock, count, overwritten, busy_drops, invalid_reads;
    fm08_newgen_factory_event events[FM08_NEWGEN_OBSERVER_CAPACITY];
    volatile LONG registration_seen, registration_matched, registration_unmatched;
} fm08_newgen_factory_observer;

uint32_t fm08_newgen_factory_family(uint32_t caller);
/* Returns 1 only for a copied diagnostic event; never implies mutation approval.
 * tail_stack points to the ORIGINAL ESP at 882523, before any trampoline pushes.
 * A future trampoline must preserve GPRs, flags, FPU/SSE state and replay bytes.
 * State is owned diagnostic storage, not a PLAYER or native world structure. */
int fm08_newgen_factory_observe(fm08_newgen_factory_observer *state,
    const void *player, const void *tail_stack, uint32_t packed_date, uint32_t donor_candidate);
void fm08_newgen_factory_registered(fm08_newgen_factory_observer *state,
    uint32_t site, const void *person, const void *club, uint32_t packed_date);

#endif
