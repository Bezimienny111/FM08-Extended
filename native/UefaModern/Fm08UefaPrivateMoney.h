#pragma once
#include "Fm08UefaFinancialWorld2.h"
#include "Fm08UefaCalendarReader.h"

enum {FM08_UEFA_MONEY_ABI=1,FM08_UEFA_MONEY_BYTES=131348};
// Native identities/source remain fixed while held. Host commands are copied
// privately before invoking the owner. All state is pointer-free/shared-memory.
typedef struct {
    unsigned int abi,bytes;volatile long enabled,active,phase;
    unsigned int generation,epoch,events;int season;
    unsigned int world_token,date;int kind,cup,count;volatile long decision;
    int result;unsigned int financial_events,credits,command_serial,reserved;
    unsigned char policy[32],facts[32],retention_ack[32];
    fm08_uefa_runtime_full_snapshot source;
    fm08_uefa_award2 rows[512];
    fm08_uefa_score_archive scores;
} fm08_uefa_private_money_control;
typedef struct {
    void *context;
    int (__cdecl *ready)(void *,unsigned int,unsigned int,unsigned int);
    int (__cdecl *begin)(void *,unsigned int,fm08_uefa_financial_delta *);
    int (__cdecl *capture)(void *,unsigned int,fm08_uefa_runtime_full_snapshot *,unsigned int);
    int (__cdecl *propose)(void *,unsigned int,int,int,const unsigned char *,const fm08_uefa_award2 *,int,fm08_uefa_award2 *,int);
    int (__cdecl *commit)(void *,unsigned int,int,int,const unsigned char *,const fm08_uefa_award2 *,int,fm08_uefa_financial_delta *);
    int (__cdecl *cancel)(void *,unsigned int,const unsigned char *);
    int (__cdecl *pay)(void *,unsigned int,int,int,fm08_uefa_financial_delta *);
    int (__cdecl *retain)(void *,unsigned int);
    int (__cdecl *scores)(void *,const fm08_uefa_runtime_full_snapshot *,int,fm08_uefa_score_archive *,unsigned int,fm08_uefa_score_archive_progress *);
    void (__cdecl *yield)(void *);
} fm08_uefa_private_money_api;
extern fm08_uefa_private_money_control fm08_uefa_private_money;
// Held game-thread runtime reservation required. Commands:1finish,2propose,
//3commit retained quote,4retain captured native result,5pay,6scores,7scoresACK.
int fm08_uefa_private_money_run_with_api(unsigned int,unsigned int,unsigned int,const unsigned char[32],const fm08_uefa_private_money_api *);
// FinancialWorld2's trusted callback, legal ONLY during the exact commit above.
int __cdecl fm08_uefa_private_money_facts_retained(void *,unsigned int,int,int,int,
    const unsigned char[32],const unsigned char[32],const fm08_uefa_award2 *,int);
