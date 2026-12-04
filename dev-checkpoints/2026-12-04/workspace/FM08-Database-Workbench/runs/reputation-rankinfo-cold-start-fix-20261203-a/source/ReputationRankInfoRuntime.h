#pragma once
#include "ReputationRankInfoBook.h"

#define FM08_REP_BOOK_MAX_BYTES (FM08_REP_BOOK_HEADER+FM08_REP_RANK_YEARS*sizeof(fm08_uefa_qualifying_state))
typedef struct {
    unsigned int abi,bytes;volatile long phase;int result;
    unsigned int serial;volatile long decision;
    unsigned int epoch,token,generation,kind,image_bytes,thread,years,first,last;
    volatile long writing;
    unsigned char image[FM08_REP_BOOK_MAX_BYTES];
} fm08_reputation_rankinfo_control_state;
extern fm08_reputation_rankinfo_control_state fm08_reputation_rankinfo_control;
int __cdecl fm08_reputation_rankinfo_runtime_configure(void);
fm08_reputation_rankinfo_owner *__cdecl fm08_reputation_rankinfo_runtime_owner(void);
/* Cold native load-thread operations,not exports callable by the monitor.
 * Begin drains BEFORE actual deserialization/reset; prepare exposes a request
 * only after the actual native token/date exist. Complete requires the managed
 * authenticated stage ACK before publication; failure keeps gameplay held. */
int __cdecl fm08_reputation_rankinfo_load_begin(unsigned int,unsigned int,void (__cdecl *)(void));
int __cdecl fm08_reputation_rankinfo_load_prepare(unsigned int,unsigned int,unsigned int);
int __cdecl fm08_reputation_rankinfo_load_complete(unsigned int,unsigned int,unsigned int);
int __cdecl fm08_reputation_rankinfo_load_classic(unsigned int,unsigned int);
/* Close before native preparation; request only after actual preparation. */
int __cdecl fm08_reputation_rankinfo_plan_begin(unsigned int,unsigned int,unsigned int,int,void (__cdecl *)(void));
int __cdecl fm08_reputation_rankinfo_plan_prepare(unsigned int,unsigned int,unsigned int,int);
int __cdecl fm08_reputation_rankinfo_plan_complete(unsigned int,unsigned int,unsigned int,int);
int __cdecl fm08_reputation_rankinfo_plan_cancel(unsigned int,unsigned int,unsigned int);
