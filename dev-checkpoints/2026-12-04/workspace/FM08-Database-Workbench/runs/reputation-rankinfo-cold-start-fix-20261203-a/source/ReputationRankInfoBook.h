#pragma once
#include "ReputationRankInfoOwner.h"

#define FM08_REP_BOOK_MAGIC 0x4B424B52u
#define FM08_REP_BOOK_HEADER 32u
/* Header DWORDs: magic,ABI1,total bytes,epoch,token,years,first year,last year.
 * Followed by complete consecutive qualifying graphs, never current-only rows.
 * Caller holds this authenticated staged image immutable for the entire call.
 * A failure must use the existing hold/abort transport; never stock fallback. */
int __cdecl fm08_reputation_rankinfo_book_publish(fm08_reputation_rankinfo_owner *,
    unsigned int,unsigned int,const void *,unsigned int);
