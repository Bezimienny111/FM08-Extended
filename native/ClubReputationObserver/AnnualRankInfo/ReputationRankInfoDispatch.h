#pragma once
#include "ReputationRankInfoCalls.h"
#include "ReputationRankInfoBinding.h"

typedef unsigned char (__fastcall *fm08_rep_original_query)(const void *,void *,int,void *,signed char *);
typedef struct {
    unsigned int abi;void *context;fm08_reputation_rankinfo_owner *owner;
    const void *competition_vtable;
    int (__cdecl *frame)(void *,fm08_reputation_rankinfo_gate_frame *);
    int (__cdecl *snapshot)(void *,int,fm08_uefa_picker_binding_snapshot *);
    fm08_rep_original_query original;
    void (__cdecl *hold)(int,int);
} fm08_reputation_rankinfo_dispatch_api;
int __cdecl fm08_reputation_rankinfo_dispatch_configure(const fm08_reputation_rankinfo_dispatch_api *);
/* Actual entry captures its own caller; explicit caller is only the shared
 * core seam for owned tests,not an exported attach/remote-control endpoint. */
unsigned char __fastcall fm08_reputation_rankinfo_dispatch(const void *,void *,int,void *,signed char *);
unsigned char __cdecl fm08_reputation_rankinfo_dispatch_with_caller(const void *,int,void *,signed char *,unsigned int);
