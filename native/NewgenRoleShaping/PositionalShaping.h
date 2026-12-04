#ifndef FM08_POSITIONAL_SHAPING_H
#define FM08_POSITIONAL_SHAPING_H
#include <stdint.h>

/* Pure proposal engine: owned input/output buffers, no process/player access.
 * Caller supplies the pinned native15x80 matrix,15 position indices, explicit
 * Genie role weights and a PRIVATE random stream. Never use engine RNG here.
 * No input buffer may alias output. A reject returns the complete original.
 * Tuning matches the existing experimental Python model, not public defaults. */
typedef int (*fm08_newgen_private_random)(void *,uint32_t *);
typedef struct {
    double before_q,after_q,error;
    uint32_t selected_count,donor_count,random_calls;
    int status;
} fm08_newgen_shaping_result;
enum { FM08_SHAPE_INVALID=-1,FM08_SHAPE_UNCHANGED=0,FM08_SHAPE_PROPOSED=1 };
int fm08_newgen_propose(const unsigned char raw[80],int ca,int pa,
    const unsigned char matrix[15][80],const unsigned char positions[15],
    const unsigned char importance[80],const unsigned char *natural_positions,uint32_t natural_count,
    fm08_newgen_private_random random,void *context,unsigned char output[80],fm08_newgen_shaping_result *result);
#endif
