#ifndef FM08_NEWGEN_FACTORY_OBSERVER_INSTALL_H
#define FM08_NEWGEN_FACTORY_OBSERVER_INSTALL_H
#include "FactoryObserver.h"

/* PRIVATE observation-only build. Caller is the existing hash-pinned owner,
 * before game entry is released; never attach/install in an existing game.
 * This adds no attribute writer, RNG consumption, file I/O or save extension. */
extern fm08_newgen_factory_observer fm08_newgen_factory_events;
int fm08_newgen_factory_observer_preflight(const unsigned char *image, uint32_t size);
int fm08_newgen_factory_observer_install_before_entry(void);
#endif
