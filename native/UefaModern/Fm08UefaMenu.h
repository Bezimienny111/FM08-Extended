#pragma once

typedef void *(__fastcall *fm08_menu_add_fn)(void *,void *,const void *,unsigned int,unsigned int,unsigned int);
typedef struct {
    unsigned int abi;
    void *context;
    const void *competition_vtable;
    int (__cdecl *hide)(void *,const void *);
    fm08_menu_add_fn add;
} fm08_uefa_menu_api;

int __cdecl fm08_uefa_menu_configure(const fm08_uefa_menu_api *);
int __cdecl fm08_uefa_menu_native_configure(void);
void *fm08_uefa_menu_single(void);
void *fm08_uefa_menu_grouped(void);
extern volatile long fm08_uefa_menu_events[8];
