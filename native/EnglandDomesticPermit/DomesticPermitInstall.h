#ifndef FM08_DOMESTIC_PERMIT_INSTALL_H
#define FM08_DOMESTIC_PERMIT_INSTALL_H
#include "DomesticPermitWrapper.h"

/* Preconditions: parent's full-SHA-pinned private owner holds original EXE
 * entry before any game code can execute; no attach/hotpatch use is supported.
 * Diagnostic defaultOFF. Host owns generation/ready and transition leases.
 * No public feature/config/INI is installed by this private experiment. */
int fm08_domestic_permit_preflight(const unsigned char *image,uint32_t bytes);
int fm08_domestic_permit_install_before_entry(int private_enabled,int owned_entry_held,
    const uint32_t *generation,const unsigned char *world_ready,
    int (__cdecl *enter)(void),void (__cdecl *leave)(void));
#endif
