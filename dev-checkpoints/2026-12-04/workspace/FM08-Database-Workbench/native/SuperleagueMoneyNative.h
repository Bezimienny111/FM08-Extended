#pragma once
/* Separate 20-club adapter. No installer, process IO, save owner or financial policy. */
typedef void *(__fastcall *sg_team_lookup)(void *,void *,int);
typedef void *(__fastcall *sg_club_lookup)(void *,void *);
typedef void *(__cdecl *sg_comp_lookup)(void *,int);
typedef __int64 (__cdecl *sg_cash_convert)(int,int,int,int);
typedef void (__fastcall *sg_cash_credit)(void *,void *,void *,int,int,void *);
typedef int (__cdecl *sg_scope_current)(void *,unsigned int,unsigned int,int,int);
typedef struct {
    void *database,*context;
    sg_team_lookup team;
    sg_club_lookup club;
    sg_comp_lookup comp;
    sg_cash_convert convert;
    sg_cash_credit credit;
    sg_scope_current current;
    const void *comp_vtable,*league_vtable,*full_finance_vtable,*base_finance_vtable;
} sg_money_api;
typedef struct { int team_uid,gbp,native_base,paid; } sg_money_row;
typedef struct {
    unsigned int magic,epoch,world;
    int season,competition_uid;
    sg_money_api api;
    sg_money_row rows[20];
    void *comp,*stage,*teams[20],*finances[20];
} sg_money_batch;
/* Caller supplies already-approved GBP obligations and binds this batch to its immutable plan.
   Whole output unchanged on refusal. Explicit GBP0->native-base0 conversion, never display FX. */
int sg_money_quote(const sg_money_api *,unsigned int,unsigned int,int,int,const sg_money_row[20],sg_money_batch *);
/* Rebind an authenticated saved quote to fresh native objects WITHOUT conversion.
   Matching native-save/world/paid-archive authentication belongs to the owning save protocol. */
int sg_money_rebind(const sg_money_api *,unsigned int,unsigned int,int,int,const sg_money_row[20],sg_money_batch *);
/* Game-thread/lifecycle/save lock is REQUIRED in the future owner. Returned credits retained
   even on partial refusal. This in-memory batch is NOT a persisted receipt/atomic-save protocol. */
int sg_money_apply(sg_money_batch *,int *returned_credits);
