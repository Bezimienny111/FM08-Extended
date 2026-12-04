#ifndef FM08_REPUTATION_INSTALL_H
#define FM08_REPUTATION_INSTALL_H
#include "ReputationObserver.h"
extern fm08_rep_observer fm08_reputation_events;
extern volatile LONG fm08_reputation_install_result;
int fm08_rep_preflight(const unsigned char *image,uint32_t size);
/* Private host only: exact EXE hash and suspended-before-entry ownership are
 * mandatory outside this function. Never call it in an already running game. */
int fm08_rep_install_at_startup(void);
#endif
