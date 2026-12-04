// Actual DLL wrapper; callback counters prove no finance/RNG/export on a
// validated cross-cup notification. Runtime forwarding tested by Host dependency.
#include "Fm08UefaPrivateInstall.h"
#include "Fm08UefaStage.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char byte;
typedef int (__cdecl *notify_fn)(void *,void *,void *,const fm08_uefa_private_stage_api *);
static byte comps[3][0x240],stages[3][0x70];static void *slots[3][13];
static int cv,lv,kv,checks,complete_calls,raw_calls,owner_calls,activate_calls,selector_calls,holds,last_hold,bad_lookup,mutate_lookup,error_after;
static fm08_uefa_runtime_status status;
static fm08_uefa_private_stage_api api;
#define CHECK(v,n) do{++checks;if(!(v)){printf("FAIL %s line%d\n",n,__LINE__);return 1;}}while(0)
static void __fastcall complete(void *p,void *u,void *s){(void)p;(void)u;(void)s;++complete_calls;if(mutate_lookup)bad_lookup=1;status.last_error=error_after;}
static void __cdecl read_status(fm08_uefa_runtime_status *s){*s=status;}
static int __cdecl export_raw(fm08_uefa_runtime_full_snapshot *p,unsigned int n){(void)p;(void)n;++raw_calls;return 0;}
static int __cdecl yes(void){return 1;}static int __cdecl no(void){return 0;}
static void *__cdecl lookup(int uid){return uid==1301394?(bad_lookup?NULL:comps[0]):uid==1301396?comps[1]:uid==99000001?comps[2]:NULL;}
static int __cdecl ready_stage(const void *p,int i){(void)p;(void)i;return 0;}
static int __cdecl activate(void){++activate_calls;return 0;}
static void __fastcall selector(void *p,void *u,unsigned int i){(void)p;(void)u;(void)i;++selector_calls;}
static fm08_uefa_financial_world *__cdecl owner(void){++owner_calls;return NULL;}
static void __cdecl log_line(const char *f,...){(void)f;}
static void __cdecl hold(int r,int uid,int year){(void)uid;(void)year;++holds;last_hold=r;}
static void reset(void)
{
    static const int uids[3]={1301394,1301396,99000001};int i;
    memset(comps,0,sizeof comps);memset(stages,0,sizeof stages);memset(slots,0,sizeof slots);memset(&status,0,sizeof status);memset(&api,0,sizeof api);
    complete_calls=raw_calls=owner_calls=activate_calls=selector_calls=holds=last_hold=bad_lookup=mutate_lookup=error_after=0;
    status.configured=status.setup_status=1;status.world_mode=2;status.world_epoch=9;
    for(i=0;i<3;++i){*(void **)comps[i]=&cv;*(int *)(comps[i]+0x14)=uids[i];*(short *)(comps[i]+0xD8)=2007;
        comps[i][0xE9]=(byte)(i?22:21);comps[i][0xD4]=7;*(void **)(comps[i]+0xD0)=slots[i];
        *(void **)stages[i]=&kv;stages[i][0x18]=6;stages[i][0x20]=1;*(void **)(stages[i]+0x30)=comps[i];slots[i][6]=stages[i];}
    api.abi=1;api.complete=complete;api.status=read_status;api.export_raw=export_raw;api.ready=yes;api.mode=yes;api.loading=no;api.on_game_thread=yes;
    api.competition=lookup;api.stage_ready=ready_stage;api.activate=activate;api.selector=selector;api.owner=owner;api.capture_partial=no;api.log=log_line;api.hold=hold;
    api.comp_vtable=&cv;api.league_vtable=&lv;api.cup_vtable=&kv;
}
int main(int argc,char **argv)
{
    HMODULE dll;notify_fn run;fm08_uefa_runtime_status before;byte alias[0x70];int i;
    if(argc!=2||(dll=LoadLibraryA(argv[1]))==NULL)return 2;
    run=(notify_fn)GetProcAddress(dll,"fm08_uefa_private_stage_complete_with_api");CHECK(run!=NULL,"actual DLL completion wrapper");
    reset();before=status;
    CHECK(run(comps[2],NULL,stages[0],&api)==1&&complete_calls==1&&!holds,"native foreign CL completion forwarded to Conference");
    CHECK(!raw_calls&&!owner_calls&&!activate_calls&&!selector_calls&&!memcmp(&before,&status,sizeof status),"foreign notification performs no export/payment/activation/draw or status mutation");
    CHECK(run(comps[2],NULL,stages[0],&api)==1&&complete_calls==2&&!holds&&!raw_calls&&!owner_calls,"repeat foreign notification remains harmless");
    for(i=0;i<5;++i){reset();
        if(i==0)stages[0][0x20]=0;
        if(i==1)*(short *)(comps[0]+0xD8)=2008;
        if(i==2)bad_lookup=1;
        if(i==3){memcpy(alias,stages[0],sizeof alias);slots[0][6]=alias;}
        CHECK(!run(comps[2],NULL,i==4?stages[2]:stages[0],&api)&&holds==1&&last_hold==-70,"invalid foreign or genuine own completion cannot bypass normal financial validation");
        CHECK(raw_calls==1&&!owner_calls&&!activate_calls&&!selector_calls,"failed normal export cannot write/pay/activate");
    }
    reset();error_after=3;CHECK(!run(comps[2],NULL,stages[0],&api)&&last_hold==-112&&!raw_calls&&!owner_calls,"foreign callback error never silently ignored");
    reset();mutate_lookup=1;CHECK(!run(comps[2],NULL,stages[0],&api)&&last_hold==-112&&!raw_calls&&!owner_calls,"canonical source changed during callback explicitly holds");
    printf("PASS %d dependency notification wrapper assertions OWNED_X86_NOT_FM\n",checks);return 0;
}
