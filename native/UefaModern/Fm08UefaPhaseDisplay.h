#pragma once
#include "Fm08UefaPickerTransport.h"

/* Request-local presentation only. No canonical league settings/rows/fates are
 * written. Native thiscall methods use fastcall bridges with unused EDX. */
typedef unsigned char (__fastcall *fm08_phase_table_fn)(const void *,void *,void *);
typedef unsigned char (__fastcall *fm08_phase_rules_fn)(const void *,void *,void *,int);
typedef unsigned char (__fastcall *fm08_phase_scalar_fn)(void *,void *,unsigned int);
typedef unsigned char (__cdecl *fm08_phase_line_fn)(void *,int,int,int,int,const void *,const void *,int,int,int,int,int);
typedef struct {
    unsigned int abi;void *context;
    int (__cdecl *prepare)(void *,const void *,fm08_uefa_picker_prepared *);
    int (__cdecl *prepare_stage)(void *,const void *,fm08_uefa_picker_prepared *);
    int (__cdecl *check)(void *,const fm08_uefa_picker_prepared *);
    fm08_phase_table_fn table,settings;
    fm08_phase_rules_fn rules;
    fm08_phase_scalar_fn byte,dword;
    fm08_phase_line_fn line;
} fm08_uefa_phase_display_api;
int __cdecl fm08_uefa_phase_display_configure(const fm08_uefa_phase_display_api *);
unsigned char __fastcall fm08_uefa_phase_display_table(const void *,void *,void *);
unsigned char __fastcall fm08_uefa_phase_display_settings(const void *,void *,void *);
unsigned char __fastcall fm08_uefa_phase_display_zone(void *,void *,unsigned int);
unsigned char __fastcall fm08_uefa_phase_display_flags(void *,void *,unsigned int);
unsigned char __fastcall fm08_uefa_phase_display_rules(const void *,void *,void *,int);
unsigned int __fastcall fm08_uefa_phase_display_style_key(const void *,void *,unsigned int);
/* Exact two property-get call sites in966BE0; preserves the following MOV EDX,[ESI]. */
void fm08_uefa_phase_display_style(void);
