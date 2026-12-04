#include "../../native/EnglandDomesticPermit/DomesticPermitPolicy.h"
#include <stdio.h>
#include <string.h>

static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
static fm08_domestic_permit_view valid(void)
{
    fm08_domestic_permit_view v={0};
    v.abi=1;v.bytes=sizeof(v);v.person_uid=100;v.contract_owner_uid=200;v.buyer_uid=300;
    v.owner_rules_vtable=v.buyer_rules_vtable=FM08_ENG_TRANSFER_RULES_VTABLE;
    v.transaction_kind=FM08_PERMIT_PERMANENT_PURCHASE;
    v.canonical_person=v.canonical_owner=v.canonical_buyer=1;
    v.unique_active_main_contract=v.buyer_matches_request=1;
    return v;
}
int main(void)
{
    fm08_domestic_permit_view v,before;
    unsigned i;
    CHECK(fm08_domestic_permit_policy(0,0)==FM08_PERMIT_DEFER_NATIVE);
    CHECK(fm08_domestic_permit_policy(1,0)==FM08_PERMIT_UNRESOLVED);
    v=valid();before=v;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_APPROVE_DECISION);
    CHECK(memcmp(&before,&v,sizeof(v))==0);
    /* Welsh nationality is deliberately absent: resolved English rules decide.
     * English owner/foreign borrower is eligible; foreign owner/English borrower
     * is ineligible. The adapter must resolve the owner independently of loans. */
    v.contract_owner_uid=400;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_APPROVE_DECISION);
    v.owner_rules_vtable=0x12345678;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_DEFER_NATIVE);
    v=valid();v.buyer_rules_vtable=0x12345678;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_DEFER_NATIVE);
    for(i=2;i<=5;++i){v=valid();v.transaction_kind=i;CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_DEFER_NATIVE);}
    v=valid();v.cancelled_or_failed=1;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_DEFER_NATIVE);
    v=valid();v.buyer_uid=v.contract_owner_uid;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_DEFER_NATIVE);
    v=valid();v.unique_active_main_contract=0;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    v=valid();v.buyer_matches_request=0;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    v=valid();v.abi=2;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    v=valid();--v.bytes;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    v=valid();v.person_uid=-1;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    v=valid();v.contract_owner_uid=0;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    v=valid();v.buyer_uid=-1;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    v=valid();v.canonical_person=0;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    v=valid();v.canonical_owner=2;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    v=valid();v.canonical_buyer=0;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    v=valid();v.owner_rules_vtable=0;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    v=valid();v.buyer_rules_vtable=0;
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_UNRESOLVED);
    printf("PASS %u owned domestic-permit policy checks; no native adapter or FM integration\n",checks);
    return 0;
}
