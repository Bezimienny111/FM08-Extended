#pragma once
#include "Fm08UefaPickerTransport.h"

/* Read-only native layout binding. Snapshot resolves ONLY the current COMP or
 * an already loaded archive cache; it must never call D80AA0/load/construct. */
typedef struct {
    unsigned int epoch,token;
    const void *current,*archive,*names;
} fm08_uefa_picker_binding_snapshot;
typedef struct {
    unsigned int abi;void *context;
    /*1 selected modern world ready,0 stock, -1 invalid/loading modern world. */
    int (__cdecl *snapshot)(void *,int,fm08_uefa_picker_binding_snapshot *);
    const void *competition_vtable,*stage_array_vtable,*league_vtable,*cup_vtable;
    const void *name_array_vtable,*name_vtable;
} fm08_uefa_picker_binding_api;
int __cdecl fm08_uefa_picker_binding_prepare(void *,const void *,fm08_uefa_picker_prepared *);
int __cdecl fm08_uefa_picker_binding_prepare_stage(void *,const void *,fm08_uefa_picker_prepared *);
int __cdecl fm08_uefa_picker_binding_check(void *,const fm08_uefa_picker_prepared *);
