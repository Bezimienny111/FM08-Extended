#pragma once
#include "Fm08UefaDomesticRulesImage.h"
#include "Fm08UefaPhaseDisplay.h"
#define FM08_UEFA_RULE_TEXT_TYPE 125
#define FM08_UEFA_RULE_BASE_MARKER 126
#define FM08_UEFA_RULE_CONDITIONS_MARKER 127
typedef struct {
    fm08_uefa_rules_prepared source;const void *stage,*competition,*cups[3];int teams;
} fm08_uefa_domestic_rules_prepared;
typedef unsigned char (__fastcall *fm08_domestic_seed_fn)(const void *,void *,void *,const void *);
typedef unsigned int (__fastcall *fm08_domestic_format_fn)(const void *,void *,void *);
typedef void *(__fastcall *fm08_domestic_text_fn)(void *,void *,const char *);
typedef void (__fastcall *fm08_domestic_ref_fn)(void *,void *,int,const void *,int,int,int);
typedef struct {
    unsigned int abi;void *context;
    int (__cdecl *prepare)(void *,const void *,fm08_uefa_domestic_rules_prepared *);
    int (__cdecl *check)(void *,const fm08_uefa_domestic_rules_prepared *);
    int (__cdecl *text_ready)(void *,const void *,int *);
    fm08_phase_rules_fn rules;fm08_domestic_seed_fn seed;
    fm08_phase_line_fn line;fm08_domestic_format_fn format;
    fm08_domestic_text_fn text;fm08_domestic_ref_fn ref;
} fm08_uefa_domestic_rules_api;
int __cdecl fm08_uefa_domestic_rules_configure(const fm08_uefa_domestic_rules_api *);
unsigned char __fastcall fm08_uefa_domestic_rules(const void *,void *,void *,int);
unsigned char __fastcall fm08_uefa_domestic_seed_rules(const void *,void *,void *,const void *);
unsigned int __fastcall fm08_uefa_domestic_rule_text(const void *,void *,void *);
