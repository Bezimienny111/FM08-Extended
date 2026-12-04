#pragma once
#include "ReputationRankInfoOwner.h"
typedef unsigned int (__fastcall *fm08_rep_original_constructor)(void *,void *,unsigned int,unsigned int,unsigned int);
int __cdecl fm08_reputation_rankinfo_constructor_configure(fm08_reputation_rankinfo_owner *,fm08_rep_original_constructor,void (__cdecl *)(int,int));
unsigned int __fastcall fm08_reputation_rankinfo_constructor(void *,void *,unsigned int,unsigned int,unsigned int);
int __cdecl fm08_reputation_rankinfo_constructor_clear(const void *,unsigned int);
int __cdecl fm08_reputation_rankinfo_constructor_warm(const void *,unsigned int);
typedef unsigned int (__fastcall *fm08_rep_original_initial_year)(void *,void *,void *,unsigned int,unsigned int,unsigned int);
/* Armed ONLY by the existing native annual predicate's proven initialization
 * branches; receiver+manager+all arguments are consumed once on that thread. */
int __cdecl fm08_reputation_rankinfo_initial_year_arm(void *,void *,unsigned int,unsigned int,unsigned int);
int __cdecl fm08_reputation_rankinfo_initial_year_call(void *,void *,unsigned int,unsigned int,unsigned int,fm08_rep_original_initial_year,unsigned int *);
