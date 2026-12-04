#ifndef FM08_DOMESTIC_PERMIT_WRAPPER_H
#define FM08_DOMESTIC_PERMIT_WRAPPER_H
#include "DomesticPermitResolver.h"
typedef void (__cdecl *fm08_permit_raw_target)(void);
typedef struct fm08_domestic_permit_counts {
    volatile LONG approved,deferred,unresolved;
    volatile LONG sample_lock;
    volatile uint32_t sample_serial;
    uint32_t generation,packed_date;
    int32_t person_uid,owner_uid,buyer_uid,decision;
} fm08_domestic_permit_counts;
__declspec(dllexport) extern fm08_domestic_permit_counts fm08_domestic_permit_diagnostics;
/* Bind only while no wrapper can execute. No installation or process API. */
int fm08_domestic_permit_wrapper_bind(const fm08_domestic_permit_binding *binding,
    fm08_permit_raw_target original,int enabled);
const fm08_domestic_permit_counts *fm08_domestic_permit_wrapper_counts(void);
void fm08_domestic_permit_decision_wrapper(void);
#endif
