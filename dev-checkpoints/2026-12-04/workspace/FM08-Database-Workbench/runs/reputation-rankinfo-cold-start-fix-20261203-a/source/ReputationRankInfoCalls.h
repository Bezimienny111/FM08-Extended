#pragma once
#include "ReputationRankInfoGate.h"

typedef unsigned int (__fastcall *fm08_rep_call_zero)(void *,void *);
typedef unsigned int (__fastcall *fm08_rep_call_one)(void *,void *,unsigned int);
typedef unsigned int (__fastcall *fm08_rep_call_year)(void *,void *,void *,unsigned int,unsigned int,unsigned int);
typedef struct {
    unsigned int abi;fm08_reputation_rankinfo_gate_api gate;
    fm08_rep_call_one lookup,replace;
    fm08_rep_call_zero clear,teardown;
    fm08_rep_call_year year;
    /* Must not return: use the existing native hold/abort transport. */
    void (__cdecl *hold)(int,int);
} fm08_reputation_rankinfo_calls_api;
/* Configure once at fresh startup BEFORE patch installation. No attach path. */
int __cdecl fm08_reputation_rankinfo_calls_configure(const fm08_reputation_rankinfo_calls_api *);
unsigned int __fastcall fm08_reputation_rankinfo_lookup(void *,void *,unsigned int);
unsigned int __fastcall fm08_reputation_rankinfo_replace(void *,void *,unsigned int);
unsigned int __fastcall fm08_reputation_rankinfo_clear(void *,void *);
unsigned int __fastcall fm08_reputation_rankinfo_teardown(void *,void *);
unsigned int __fastcall fm08_reputation_rankinfo_year(void *,void *,void *,unsigned int,unsigned int,unsigned int);
int __cdecl fm08_reputation_rankinfo_calls_warm(unsigned int);
int __cdecl fm08_reputation_rankinfo_calls_reader(void);
fm08_reputation_rankinfo_owner *__cdecl fm08_reputation_rankinfo_calls_owner(void);
