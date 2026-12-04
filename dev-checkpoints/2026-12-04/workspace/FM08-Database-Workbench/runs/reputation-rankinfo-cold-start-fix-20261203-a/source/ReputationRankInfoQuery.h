#pragma once

/* A future lifecycle owner must acquire a real lease across original native
 * execution. A before/after epoch comparison alone is NOT such a lease. */
typedef struct {
    unsigned int epoch,token;
    unsigned __int64 lease;
    const void *current,*archive;
    int competition_uid,season;
    short counts[11];
} fm08_reputation_rankinfo_lease;
typedef struct {
    unsigned int abi;void *context;
    const void *competition_vtable;
    /* ABI2: acquire the world read guard BEFORE reading receiver UID/year,
     * then select its year and resolve current/already-loaded archive.
     * 1: held modern scope;0: untouched stock;-1: refuse. Any returned lease
     * is released even when admission/check/native execution fails. */
    int (__cdecl *acquire)(void *,const void *,fm08_reputation_rankinfo_lease *);
    int (__cdecl *check)(void *,const fm08_reputation_rankinfo_lease *);
    void (__cdecl *release)(void *,unsigned __int64);
    unsigned char (__fastcall *original)(const void *,void *,int,void *,signed char *);
} fm08_reputation_rankinfo_query_api;

/* 1: original succeeded and caller outputs published;0: passthrough (original
 * not called);-1: invalid modern scope, installer MUST hold/abort. Native
 * exceptions propagate after releasing the lease. No hook is installed here. */
int __cdecl fm08_reputation_rankinfo_query(const fm08_reputation_rankinfo_query_api *,
    const void *,int,void *,signed char *);
