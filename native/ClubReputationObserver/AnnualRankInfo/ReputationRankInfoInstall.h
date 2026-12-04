#pragma once
#include "ReputationRankInfoDispatch.h"
#include <windows.h>

extern volatile LONG fm08_reputation_rankinfo_install_result;
int __cdecl fm08_reputation_rankinfo_preflight(const unsigned char *,unsigned int);
/* Prepare before the parent installs its YEAR guard. Its existing original
 * YEAR trampoline is supplied here; no second branch is installed at D648F0. */
int __cdecl fm08_reputation_rankinfo_install_prepare(const fm08_reputation_rankinfo_dispatch_api *,fm08_rep_call_year);
/* Called only at suspended fresh startup, after successful parent install. */
int __cdecl fm08_reputation_rankinfo_install_commit(void);
/* Pure relocation of whole,verified non-relative prefix instructions. */
int __cdecl fm08_reputation_rankinfo_build_trampoline(unsigned int,unsigned int,unsigned char *,unsigned int);
