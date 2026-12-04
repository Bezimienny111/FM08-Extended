#pragma once
#include "Fm08UefaQualifying.h"

/* Candidate arithmetic only. Caller must supply a held,world-bound annual
 * graph;this helper does not establish lifecycle/canonical COMP admission. */
int __cdecl fm08_reputation_rankinfo_counts(const fm08_uefa_qualifying_state *,
    unsigned int bytes,short output[3][11]);
