#pragma once
#include "Fm08UefaQualifierDraw.h"

/* DISPLAY-only current participation. Never run a selection/draw, update a
 * TEAM field or consume a future-season plan as current participation. */
int __cdecl fm08_uefa_club_info_project(const fm08_uefa_qualifying_state *,
    const fm08_uefa_qualifier_metadata *,int team,int nation,int *cup_uid);

typedef struct {
    int team,nation,season,cup_uid;
    unsigned int epoch,events,token;
} fm08_uefa_club_info_value;
typedef const void *(__fastcall *fm08_club_info_getter)(void *,void *);
typedef struct {
    unsigned int abi;void *context;
    int (__cdecl *mode)(void *);
    const void *(__cdecl *team)(void *,void *);
    int (__cdecl *prepare)(void *,const void *,fm08_uefa_club_info_value *);
    int (__cdecl *check)(void *,const fm08_uefa_club_info_value *);
    const void *(__cdecl *competition)(void *,int,int);
    fm08_club_info_getter original;
} fm08_uefa_club_info_api;
int __cdecl fm08_uefa_club_info_configure(const fm08_uefa_club_info_api *);
const void *__fastcall fm08_uefa_club_info_current(void *,void *);
int __cdecl fm08_uefa_club_info_native_configure(void);
/* requests, stock, modern, no participation, refused, reserved... */
extern volatile long fm08_uefa_club_info_events[8];
