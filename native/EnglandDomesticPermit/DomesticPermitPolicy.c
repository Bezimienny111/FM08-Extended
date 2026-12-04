#include "DomesticPermitPolicy.h"

int fm08_domestic_permit_policy(int enabled,const fm08_domestic_permit_view *v)
{
    if(!enabled)return FM08_PERMIT_DEFER_NATIVE;
    if(!v || v->abi!=FM08_DOMESTIC_PERMIT_ABI || v->bytes!=sizeof(*v))
        return FM08_PERMIT_UNRESOLVED;
    if(v->transaction_kind!=FM08_PERMIT_PERMANENT_PURCHASE ||
       v->cancelled_or_failed || v->contract_owner_uid==v->buyer_uid)
        return FM08_PERMIT_DEFER_NATIVE;
    if(v->person_uid<=0 || v->contract_owner_uid<=0 || v->buyer_uid<=0 ||
       v->canonical_person!=1 || v->canonical_owner!=1 || v->canonical_buyer!=1 ||
       v->unique_active_main_contract!=1 || v->buyer_matches_request!=1 ||
       !v->owner_rules_vtable || !v->buyer_rules_vtable)
        return FM08_PERMIT_UNRESOLVED;
    if(v->owner_rules_vtable!=FM08_ENG_TRANSFER_RULES_VTABLE ||
       v->buyer_rules_vtable!=FM08_ENG_TRANSFER_RULES_VTABLE)
        return FM08_PERMIT_DEFER_NATIVE;
    return FM08_PERMIT_APPROVE_DECISION;
}
