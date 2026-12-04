#pragma once
#include "Fm08UefaPickerView.h"

/* Label selection only, NOT an installer/stream writer. Production caller must
 * pin EXE/ABI, validate a compatible new EXT client/server NAME dataset and own
 * the request/thread scope. Frozen X45/S/T/W lack aliases186..199.
 * DB+64 -> container+4 is the actual INT-count STAGE_NAME pointer array;
 * each record UID+14 and serialized index+18 were passively confirmed in FM.
 * STAGE virtual4 C1AE30 returns stage+30 PARENT COMP, not another NAME. */
typedef struct {
    unsigned int abi;
    const void *names; /* actual array object, NOT container wrapper */
    const void *name_vtable,*array_vtable,*stage_vtable;
    const void *competition;
    void *context;
    /* Narrow owner/request/lifecycle check. Required both before/after reads;
     * must not allocate, mutate or lazily initialize native objects. */
    int (__cdecl *ready)(void *,const void *,const void *);
} fm08_uefa_picker_label_api;
/*1 label resolved,0 aliases not loaded, -1 invalid/foreign context.
 * Output unchanged except on1. Does not mutate names/stages/COMP or their UID.
 * The caller keeps the existing parent COMP argument when serializing a label.
 * Does not create a NAME or guess an index when dataset/lifecycle mismatches. */
int __cdecl fm08_uefa_picker_label(const fm08_uefa_picker_view *,int view_row,
    const void *stage,const void *original_name,const void *serialized_parent,
    const fm08_uefa_picker_label_api *,const void **label);
