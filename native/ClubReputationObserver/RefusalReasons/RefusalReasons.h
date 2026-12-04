#ifndef FM08_REPUTATION_REFUSAL_REASONS_H
#define FM08_REPUTATION_REFUSAL_REASONS_H
#include "../ReputationObserver.h"
#define FM08_REP_REFUSAL_CAPACITY 128u
typedef struct {
    volatile LONG sequence;
    uint32_t reason,source_line,generation,packed_date,thread,caller,team,vtable,uid;
    uint32_t fields,stack_words,stack[8];
} fm08_rep_refusal;
typedef struct {
    uint32_t abi,bytes,generation;
    volatile LONG count,overwritten,exhausted,reasons[6];
    fm08_rep_refusal samples[FM08_REP_REFUSAL_CAPACITY];
} fm08_rep_refusals;
extern fm08_rep_refusals fm08_reputation_refusals;
#endif
