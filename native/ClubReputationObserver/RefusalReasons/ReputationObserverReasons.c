/* Include the unchanged reviewed observer;instrument ONLY existing refusal
 * counter sites. The setter ABI,accepted ring and every admission guard stay. */
#include "RefusalReasons.h"
#include <intrin.h>
#include <limits.h>
#include <string.h>
#include "RefusalReasonSites.h"
static LONG fm08_reason_increment(volatile LONG *,const uint32_t *,unsigned);
#undef InterlockedIncrement
#define InterlockedIncrement(p) fm08_reason_increment((p),frame,__LINE__)
#define fm08_rep_initialize fm08_rep_initialize_before_reasons
#include "../ReputationObserver.c"
#undef fm08_rep_initialize
#undef InterlockedIncrement

fm08_rep_refusals fm08_reputation_refusals;
void fm08_rep_initialize(fm08_rep_observer *state,uint32_t generation)
{
    fm08_rep_initialize_before_reasons(state,generation);
    if(!state)return;
    memset(&fm08_reputation_refusals,0,sizeof(fm08_reputation_refusals));
    fm08_reputation_refusals.abi=1;fm08_reputation_refusals.bytes=sizeof(fm08_reputation_refusals);
    fm08_reputation_refusals.generation=generation;
}
static LONG fm08_reason_increment(volatile LONG *counter,const uint32_t *frame,unsigned line)
{
    LONG value=_InterlockedIncrement(counter),serial;unsigned reason=0,i;
    fm08_rep_refusals *d=&fm08_reputation_refusals;fm08_rep_refusal e;
    if(!binding.observer || counter!=&binding.observer->refused)return value;
    /* Original observe() owns its nonblocking lock throughout every refusal. */
    for(i=0;i<5;++i)if(line==refusal_lines[i]){reason=i+1;break;}
    _InterlockedIncrement(&d->reasons[reason]);
    if(d->count==LONG_MAX){_InterlockedIncrement(&d->exhausted);return value;}
    memset(&e,0,sizeof e);e.reason=reason;e.source_line=line;e.thread=__readfsdword(0x24);
    __try{
        e.generation=binding.generation?*binding.generation:0;e.packed_date=binding.packed_date?*binding.packed_date:0;
        if(frame){e.team=frame[6];e.caller=frame[9];e.fields|=1;}
    }__except(EXCEPTION_EXECUTE_HANDLER){/* Diagnostic metadata remains optional. */}
    __try{if(e.team){e.vtable=*(const uint32_t *)e.team;e.fields|=2;}}
    __except(EXCEPTION_EXECUTE_HANDLER){/* Invalid receiver was already refused. */}
    __try{if(e.team){e.uid=*(const uint32_t *)(e.team+0x14);e.fields|=4;}}
    __except(EXCEPTION_EXECUTE_HANDLER){/* Do not invent a UID when unreadable. */}
    __try{if(frame)for(i=0;i<8;++i){e.stack[i]=frame[9+i];++e.stack_words;}}
    __except(EXCEPTION_EXECUTE_HANDLER){/* Exact number of readable words retained. */}
    serial=d->count+1;
    {
        fm08_rep_refusal *out=&d->samples[((unsigned)serial-1)%FM08_REP_REFUSAL_CAPACITY];
        _InterlockedExchange(&out->sequence,0);
        memcpy((unsigned char *)out+sizeof(LONG),(const unsigned char *)&e+sizeof(LONG),sizeof(e)-sizeof(LONG));
        MemoryBarrier();_InterlockedExchange(&out->sequence,serial);
        _InterlockedExchange(&d->count,serial);
        _InterlockedExchange(&d->overwritten,(unsigned)serial>FM08_REP_REFUSAL_CAPACITY?serial-(LONG)FM08_REP_REFUSAL_CAPACITY:0);
    }
    return value;
}
