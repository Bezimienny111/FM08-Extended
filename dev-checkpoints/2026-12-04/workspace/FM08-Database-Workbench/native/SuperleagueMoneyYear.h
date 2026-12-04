#pragma once
#include "SuperleagueMoneyNative.h"
/* Pointer-free season block. Container must retain ALL seasons and authenticate
   this block against the matching native save; not a standalone .fm replacement. */
typedef struct {
    unsigned int magic,abi,byte_size;
    int season,competition_uid;
    unsigned char world_key[32],policy[32],schedule[32];
    int team_uids[20];
    unsigned int frozen,returned_credits;
    unsigned int due_day[13]; /* YYYYMMDD,groups0..11 monthly;12 final merit. */
    unsigned char facts[13][32];
    sg_money_row rows[13][20];
} sg_money_year;

int sg_year_valid(const sg_money_year *);
int sg_year_init(sg_money_year *,int,int,const int[20],const unsigned char[32],const unsigned char[32],const unsigned char[32]);
/* Owner authenticates facts/FX/final table first. Frozen quote/paid flags never repriced. */
int sg_year_freeze(sg_money_year *,int,unsigned int,const unsigned char[32],const sg_money_row[20]);
/* Owner must prove native date/bootstrap and game-thread lock. No credits before due_day. */
int sg_year_apply(sg_money_year *,int,unsigned int,const sg_money_api *,unsigned int,unsigned int,int *);
/* Export refuses while ANY ledger call/credit is in flight,even same-thread callback. */
int sg_year_export(const sg_money_year *,void *,unsigned int);
/* Full validation,expected stable world/policy/schedule; destination unchanged on refusal.
   Caller must additionally authenticate payload checksum and native-save binding. */
int sg_year_import(sg_money_year *,const void *,unsigned int,const unsigned char[32],const unsigned char[32],const unsigned char[32]);
