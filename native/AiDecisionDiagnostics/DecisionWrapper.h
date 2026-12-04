#ifndef FM08_AI_DECISION_WRAPPER_H
#define FM08_AI_DECISION_WRAPPER_H
#include "DecisionCollector.h"
typedef const void *(__fastcall *fm08_ai_lookup)(void *,void *,int);
typedef void (__cdecl *fm08_ai_raw_target)(void);
typedef int (__cdecl *fm08_ai_observation_enter)(void);
typedef void (__cdecl *fm08_ai_observation_leave)(void);
typedef struct fm08_ai_wrapper_binding {
    fm08_ai_collector *collector;
    const uint32_t *packed_date, *generation;
    void *database;
    fm08_ai_lookup person_by_index,team_by_uid;
    fm08_ai_raw_target screen_target,pending_target;
    fm08_ai_observation_enter enter;
    fm08_ai_observation_leave leave;
} fm08_ai_wrapper_binding;
/* Binding is not installation. Call only while no wrapper can execute. */
void fm08_ai_wrapper_bind(const fm08_ai_wrapper_binding *binding);
int fm08_ai_resolve_context(const fm08_ai_wrapper_binding *binding,
    uint32_t kind,const void *person,const void *context,const void *screen_team,
    fm08_ai_context *out);
void fm08_ai_screen_wrapper(void);
void fm08_ai_pending_wrapper(void);
#endif
