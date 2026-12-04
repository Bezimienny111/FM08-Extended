#pragma once
#include "Fm08UefaSuperCup.h"
typedef struct {
    fm08_uefa_supercup_pair pair;
    const void *champions,*europe;
    unsigned int token;
} fm08_uefa_supercup_binding;
typedef struct {
    unsigned int abi;void *context;
    int (__cdecl *prepare)(void *,const void *,fm08_uefa_supercup_binding *);
    int (__cdecl *check)(void *,const void *,const fm08_uefa_supercup_binding *);
    void (__fastcall *build)(void *,void *);
    unsigned int (__fastcall *add)(void *,void *,const void **);
    /* 1=already correct,0=unplayed mismatch,2=played/preserve,-1=invalid. */
    int (__cdecl *inspect)(void *,const void *,const fm08_uefa_supercup_binding *);
    int (__cdecl *refresh)(void *,void *,const fm08_uefa_supercup_binding *);
    void (__cdecl *failure)(void *,int);
} fm08_uefa_supercup_api;
int __cdecl fm08_uefa_supercup_configure(const fm08_uefa_supercup_api *);
void __fastcall fm08_uefa_supercup_build(void *,void *);
unsigned int __fastcall fm08_uefa_supercup_add_europe(void *,void *,const void **);
unsigned int __fastcall fm08_uefa_supercup_add_champions(void *,void *,const void **);
int __cdecl fm08_uefa_supercup_sync(void *);
int __cdecl fm08_uefa_supercup_native_configure(void);
int __cdecl fm08_uefa_supercup_native_sync(void);
extern volatile long fm08_uefa_supercup_events[8];
