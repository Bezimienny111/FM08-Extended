#pragma once
#include "Fm08UefaSummaryTransport.h"
#include "Fm08UefaDomesticRulesImage.h"
#include <windows.h>
/* Derived display publication, not a save format. Single managed writer uses
 * odd generation while writing and even generation only after readback. */
typedef struct {
    unsigned int abi,bytes;volatile LONG generation;
    unsigned int epoch,token,payload_bytes,polish,reserved;
    unsigned char payload[FM08_UEFA_SUMMARY_MAX_BYTES];
} fm08_uefa_summary_publication_state;
extern fm08_uefa_summary_publication_state fm08_uefa_summary_publication;
int __cdecl fm08_uefa_summary_cache_prepare(int,int,unsigned int,unsigned int,fm08_uefa_summary_prepared *);
int __cdecl fm08_uefa_summary_cache_check(const fm08_uefa_summary_prepared *);
int __cdecl fm08_uefa_summary_cache_generation_check(unsigned int,unsigned int,unsigned int);
int __cdecl fm08_uefa_rules_cache_prepare(int,int,unsigned int,unsigned int,fm08_uefa_rules_prepared *);
