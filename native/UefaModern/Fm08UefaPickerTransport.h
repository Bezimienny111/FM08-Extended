#pragma once
#include "Fm08UefaPickerView.h"

/* UI request/view scope, not saved native state. A prepared layout contains
 * only already allocated, authenticated stages and loaded presentation NAMEs.
 * prepare/check must not construct, mutate or lazily initialize game objects.
 * All original procedures are supplied together; no FM07 addresses/ABI. */
typedef struct {
    fm08_uefa_picker_view view;
    const void *competition;
    const void *stages[FM08_UEFA_PICKER_MAX]; /* VIEW order */
    const void *originals[FM08_UEFA_PICKER_MAX];
    const void *labels[FM08_UEFA_PICKER_MAX];
    unsigned int epoch,token;
    /* Request-local binding guards, never serialized into .fm/.uefa. */
    const void *native_current,*native_archive,*native_names,*native_name_data,*native_stage_data;
    const void *stage_owner;
    int native_stage_slots,native_name_count,native_name_capacity,native_year,current_year;
} fm08_uefa_picker_prepared;
typedef unsigned char (__cdecl *fm08_picker_info_fn)(void *,unsigned int,const void *,int,int,int,int,int);
typedef unsigned char (__cdecl *fm08_picker_stream_fn)(void *,const void *,int,int,signed char *);
typedef unsigned char (__cdecl *fm08_picker_stage_fn)(void *,unsigned int,const void *,signed char *);
typedef unsigned char (__cdecl *fm08_picker_one_fn)(void *,unsigned int,const void *,signed char *,signed char *);
typedef unsigned char (__cdecl *fm08_picker_label_fn)(void *,unsigned int,const void *,const void *);
typedef unsigned char (__fastcall *fm08_picker_name_fn)(void *,void *,const void *,void *);
typedef unsigned char (__fastcall *fm08_picker_byte_fn)(void *,void *,int);
typedef void *(__fastcall *fm08_picker_rules_fn)(const void *,void *,int,int,int);
typedef struct {
    unsigned int abi;void *context;
    /*1 modern+ready,0 untouched stock,-1 selected modern state inconsistent. */
    int (__cdecl *prepare)(void *,const void *,fm08_uefa_picker_prepared *);
    int (__cdecl *check)(void *,const fm08_uefa_picker_prepared *);
    int (__cdecl *default_stage)(void *,const void *);
    fm08_picker_info_fn info;fm08_picker_stream_fn stream;
    fm08_picker_stage_fn stage;fm08_picker_one_fn one;
    fm08_picker_label_fn label;fm08_picker_name_fn name;
    fm08_picker_byte_fn byte;fm08_picker_rules_fn rules;
} fm08_uefa_picker_transport_api;
/* Configure ONCE before any hook can run in a fresh process. Does not patch. */
int __cdecl fm08_uefa_picker_transport_configure(const fm08_uefa_picker_transport_api *);
unsigned char __cdecl fm08_uefa_picker_transport_info(void *,unsigned int,const void *,int,int,int,int,int);
unsigned char __cdecl fm08_uefa_picker_transport_stream(void *,const void *,int,int,signed char *);
unsigned char __cdecl fm08_uefa_picker_transport_stage(void *,unsigned int,const void *,signed char *);
unsigned char __cdecl fm08_uefa_picker_transport_one(void *,unsigned int,const void *,signed char *,signed char *);
unsigned char __cdecl fm08_uefa_picker_transport_label(void *,unsigned int,const void *,const void *);
unsigned char __fastcall fm08_uefa_picker_transport_name(void *,void *,const void *,void *);
unsigned char __fastcall fm08_uefa_picker_transport_echo(void *,void *,int);
void *__fastcall fm08_uefa_picker_transport_rules(const void *,void *,int,int,int);
