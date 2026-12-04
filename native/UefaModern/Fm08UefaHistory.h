#pragma once

typedef unsigned char (__fastcall *fm08_history_original)(const void *,void *,const void **,const void **,const void **);
typedef struct {const void *winner,*runner;int season;unsigned int epoch,token;} fm08_uefa_history_pair;
typedef struct {
    unsigned int abi;void *context;
    int (__cdecl *prepare)(void *,const void *,fm08_uefa_history_pair *);
    int (__cdecl *check)(void *,const void *,const fm08_uefa_history_pair *);
    fm08_history_original stock;
    int (__cdecl *current)(void *,const void *,const fm08_uefa_history_pair *);
    void (__cdecl *commit)(void *,const void *);
} fm08_uefa_history_api;
int __cdecl fm08_uefa_history_configure(const fm08_uefa_history_api *);
int __cdecl fm08_uefa_history_native_configure(void);
unsigned char __fastcall fm08_uefa_history_winners(const void *,void *,const void **,const void **,const void **);
/* Game-thread only, after a NEW verified native final completion, never load
 * repair or replay. Original D74EF0/DB37E0 owns all history mutation. */
int __cdecl fm08_uefa_history_finish(const void *);
extern volatile long fm08_uefa_history_events[8];
