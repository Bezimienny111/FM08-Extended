#ifndef FM08_NEWGEN_INTAKE_TRIAL_H
#define FM08_NEWGEN_INTAKE_TRIAL_H

#include <stdint.h>

/* Private trial. The caller has already matched a fresh seasonal registration. */
int fm08_newgen_trial_matrix_matches(void);
int fm08_newgen_trial_propose(const unsigned char original[80], int ca, int pa,
    uint32_t uid, uint32_t club_uid, uint32_t packed_date, unsigned char proposed[80]);
uint32_t fm08_newgen_trial_profile_hash(const unsigned char profile[80]);

#endif
