#include "IntakeTrial.h"
#include "PositionalShaping.h"
#include "IntakeTrialTables.h"
#include <windows.h>
#include <string.h>

static int next_random(void *context,uint32_t *out)
{
    uint64_t *seed=(uint64_t *)context;
    uint64_t bits;
    *seed+=0x9E3779B97F4A7C15ULL;
    bits=*seed;
    bits=(bits^(bits>>30))*0xBF58476D1CE4E5B9ULL;
    bits=(bits^(bits>>27))*0x94D049BB133111EBULL;
    *out=(uint32_t)((bits^(bits>>31))>>32);
    return 1;
}

int fm08_newgen_trial_matrix_matches(void)
{
    const unsigned char *object=(const unsigned char *)0x01B1EE84;
    const uint32_t *vtable;
    const unsigned char *const *rows;
    int i;
    __try {
        if(*(const uint32_t *)(object+8)!=15 || *(const uint32_t *)(object+12)<15) return 0;
        vtable=*(const uint32_t *const *)object;
        if(!vtable || vtable[11]!=0x0050E1A0u) return 0;
        if(memcmp((const void *)0x018CAF04,trial_positions,sizeof(trial_positions))) return 0;
        rows=*(const unsigned char *const *const *)(object+4);
        if(!rows) return 0;
        for(i=0;i<15;++i)
            if(!rows[i] || memcmp(rows[i],trial_matrix[i],80)) return 0;
        return 1;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

int fm08_newgen_trial_propose(const unsigned char original[80],int ca,int pa,
    uint32_t uid,uint32_t club_uid,uint32_t packed_date,unsigned char proposed[80])
{
    unsigned int i;
    uint32_t natural=0, count=0, selected=0;
    const trial_role *eligible[sizeof(trial_roles)/sizeof(trial_roles[0])];
    const trial_role *role;
    fm08_newgen_shaping_result result;
    uint64_t seed=((uint64_t)uid<<32)|club_uid;
    seed^=(uint64_t)packed_date*0xD1B54A32D192ED03ULL;
    for(i=0;i<25;++i) if(original[i]==20) natural|=1u<<i;
    for(i=0;i<sizeof(trial_roles)/sizeof(trial_roles[0]);++i) {
        if(trial_roles[i].mask&natural) eligible[count++]=&trial_roles[i];
    }
    if(!count) {
        memcpy(proposed,original,80);
        return FM08_SHAPE_UNCHANGED;
    }
    if(count>1) {
        /* Keep role selection independent of the attribute proposal stream. */
        uint64_t role_seed=seed^0x8D58AC26AFE12E47ULL;
        uint64_t limit=0x100000000ULL-0x100000000ULL%count;
        uint32_t word;
        do {next_random(&role_seed,&word);} while((uint64_t)word>=limit);
        selected=word%count;
    }
    role=eligible[selected];
    return fm08_newgen_propose(original,ca,pa,trial_matrix,trial_positions,role->weights,
        role->positions,role->count,next_random,&seed,proposed,&result);
}

uint32_t fm08_newgen_trial_profile_hash(const unsigned char profile[80])
{
    uint32_t hash=2166136261u, i;
    for(i=0;i<80;++i) hash=(hash^profile[i])*16777619u;
    return hash;
}
