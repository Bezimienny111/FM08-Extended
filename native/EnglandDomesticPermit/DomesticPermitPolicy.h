#ifndef FM08_DOMESTIC_PERMIT_POLICY_H
#define FM08_DOMESTIC_PERMIT_POLICY_H
#include <stdint.h>

/* A resolved transaction view, never a cast of a native FM object. */
#define FM08_DOMESTIC_PERMIT_ABI 1u
#define FM08_ENG_TRANSFER_RULES_VTABLE 0x0165CEF4u
enum fm08_permit_transaction_kind {
    FM08_PERMIT_PERMANENT_PURCHASE=1,
    FM08_PERMIT_LOAN=2,
    FM08_PERMIT_RENEWAL=3,
    FM08_PERMIT_FREE_AGENT=4
};
enum fm08_permit_scope_result {
    FM08_PERMIT_DEFER_NATIVE=0,
    FM08_PERMIT_APPROVE_DECISION=1,
    FM08_PERMIT_UNRESOLVED=-1
};
typedef struct fm08_domestic_permit_view {
    uint32_t abi, bytes;
    int32_t person_uid, contract_owner_uid, buyer_uid;
    uint32_t owner_rules_vtable, buyer_rules_vtable;
    uint32_t transaction_kind;
    /* Established by the native adapter, not inferred from country/name. */
    uint32_t canonical_person, canonical_owner, canonical_buyer;
    uint32_t unique_active_main_contract, buyer_matches_request;
    uint32_t cancelled_or_failed;
} fm08_domestic_permit_view;

/* Pure preflight/decision policy. Never inserts a permit or clears a status.
 * APPROVE means only approve this transaction's evaluator; normal successful
 * native transfer finalization remains responsible for the real registry. */
int fm08_domestic_permit_policy(int enabled,const fm08_domestic_permit_view *view);
#endif
