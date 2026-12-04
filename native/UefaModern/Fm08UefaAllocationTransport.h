#pragma once
#include "Fm08UefaAllocationView.h"

typedef struct {
    fm08_uefa_allocation_view view;
    unsigned int epoch,token;
    int row_count;
    const void *rows[FM08_UEFA_ALLOCATION_MAX_ASSOCIATIONS];
    int nations[FM08_UEFA_ALLOCATION_MAX_ASSOCIATIONS];
} fm08_uefa_allocation_prepared;
typedef unsigned char (__cdecl *fm08_allocation_stream_fn)(void *,int,const void *);
typedef unsigned char (__fastcall *fm08_allocation_count_fn)(const void *,void *,const void *);
typedef void *(__fastcall *fm08_allocation_text_fn)(void *,void *,const char *,int);
typedef void *(__fastcall *fm08_allocation_comp_fn)(void *,void *,int);
typedef struct {
    unsigned int abi;void *context;
    /* 1 authenticated modern world,0 untouched stock,-1 invalid/loading. */
    int (__cdecl *prepare)(void *,fm08_uefa_allocation_prepared *);
    int (__cdecl *check)(void *,const fm08_uefa_allocation_prepared *);
    int (__cdecl *mode)(void *);
    fm08_allocation_stream_fn stream;
    fm08_allocation_count_fn count;
    fm08_allocation_text_fn text;
    fm08_allocation_comp_fn competition;
} fm08_uefa_allocation_api;
int __cdecl fm08_uefa_allocation_configure(const fm08_uefa_allocation_api *);
unsigned char __cdecl fm08_uefa_allocation_stream(void *,int,const void *);
unsigned char __fastcall fm08_uefa_allocation_cl(const void *,void *,const void *);
unsigned char __fastcall fm08_uefa_allocation_el(const void *,void *,const void *);
unsigned char __fastcall fm08_uefa_allocation_cf(const void *,void *,const void *);
void *__fastcall fm08_uefa_allocation_header(void *,void *,const char *,int);
void *__fastcall fm08_uefa_allocation_hint_comp(void *,void *,int);
