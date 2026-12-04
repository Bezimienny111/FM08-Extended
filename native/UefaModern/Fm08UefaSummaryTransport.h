#pragma once
#include "Fm08UefaSummaryImage.h"
#define FM08_UEFA_SUMMARY_ENTRIES 512
#define FM08_UEFA_SUMMARY_NOTICES 128
typedef struct {
    fm08_uefa_summary_country country;
    int entry_count,notice_count,polish;
    unsigned int epoch,token,generation;
    fm08_uefa_summary_entry entries[FM08_UEFA_SUMMARY_ENTRIES];
    fm08_uefa_summary_notice notices[FM08_UEFA_SUMMARY_NOTICES];
} fm08_uefa_summary_prepared;
typedef void (__fastcall *fm08_summary_render_fn)(const void *,void *);
typedef void *(__fastcall *fm08_summary_text_fn)(void *,void *,const char *);
typedef struct {
    unsigned int abi;void *context;
    const void *panel_vtable,*nation_vtable,*source_array_vtable;
    int (__cdecl *mode)(void *);
    /*1 exact frozen modern allocation,0 untouched non-UEFA/pre-mod history,
     * -1 unavailable/inconsistent modern data. Copy records, no borrowed cache. */
    int (__cdecl *prepare)(void *,int,int,fm08_uefa_summary_prepared *);
    int (__cdecl *check)(void *,const fm08_uefa_summary_prepared *);
    const void *(__cdecl *team)(void *,int);
    const void *(__cdecl *competition)(void *,int);
    fm08_summary_render_fn render;fm08_summary_text_fn text;
} fm08_uefa_summary_transport_api;
int __cdecl fm08_uefa_summary_transport_configure(const fm08_uefa_summary_transport_api *);
int __fastcall fm08_uefa_summary_transport_render(const void *,void *);
void *__fastcall fm08_uefa_summary_transport_text(void *,void *,const char *);
