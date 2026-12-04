#include "ReputationRankInfoNative.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>

fm08_uefa_private_modern_load_state fm08_uefa_private_modern_load_control;
static fm08_reputation_rankinfo_control_state control;
static fm08_reputation_rankinfo_native_context context;
static fm08_reputation_rankinfo_owner *owner;
static unsigned token=5856874,checks,failures,originals,holds;
static int world=2,behavior;
static unsigned char comp[256];static const void *table[0xA2];
static HANDLE entered,finish;
static void check(int v){++checks;if(!v)++failures;}
int __cdecl fm08_uefa_private_world_mode(void){return world;}
static void *__fastcall lookup(void *db,void *unused,int uid)
{(void)db;(void)unused;(void)uid;check(0);return NULL;}
static void __cdecl stop(int reason,int kind)
{check(reason==-241&&kind==0);++holds;RaiseException(0xE2345678,0,0,NULL);}
static unsigned int __fastcall one(void *self,void *unused,unsigned value)
{(void)self;(void)unused;return value;}
static unsigned int __fastcall clear(void *self,void *unused)
{(void)self;(void)unused;check(0);return 0;}
static unsigned int __fastcall year(void *self,void *unused,void *receiver,unsigned a,unsigned b,unsigned c)
{(void)self;(void)unused;(void)receiver;(void)a;(void)b;(void)c;check(0);return 0;}
static void __cdecl yield(void *unused){(void)unused;check(0);}
static unsigned char __fastcall original(const void *self,void *unused,int index,void *out,signed char *max)
{
    (void)unused;check(self==comp&&GetLastError()==0xABC);check(index==-1||index==0x12340A);++originals;
    if(behavior==2){SetLastError(0xE70);RaiseException(0xE1234567,0,0,NULL);}
    if(behavior==3){SetEvent(entered);check(WaitForSingleObject(finish,10000)==WAIT_OBJECT_0);}
    if(out)memset(out,0x77,16);if(max)*max=11;SetLastError(0xAB1);return behavior==1?0:1;
}
static int call(const void *self,unsigned caller,unsigned expected_exception,int row)
{
    unsigned char out[16];signed char max=-7;int caught=0,result=-99;
    memset(out,0xA7,sizeof out);SetLastError(0xABC);
    __try{result=fm08_reputation_rankinfo_dispatch_with_caller(self,row?0x12340A:-1,row?out:NULL,&max,caller);}
    __except(GetExceptionCode()==(unsigned)expected_exception?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=1;}
    check(caught==(expected_exception!=0));
    if(!caught){check(result==(behavior==1?0:1)&&max==11&&GetLastError()==0xAB1);if(row){unsigned i;for(i=0;i<16;++i)check(out[i]==0x77);}}
    else check(GetLastError()==(expected_exception==0xE1234567?0xE70u:0xABCu));
    return result;
}
static DWORD WINAPI worker(void *unused)
{(void)unused;call(comp,0xD6C976,0,1);return 0;}
int main(void)
{
    fm08_reputation_rankinfo_dispatch_api dispatch={0};fm08_reputation_rankinfo_calls_api calls={0};
    fm08_reputation_rankinfo_gate_frame frame={0};fm08_reputation_rankinfo_lease pin={0};
    unsigned i,before;const unsigned char *root=NULL;DWORD code;HANDLE thread;
    owner=fm08_reputation_rankinfo_owner_create();check(owner!=NULL);
    control.abi=1;control.bytes=sizeof control;
    fm08_uefa_private_modern_load_control.abi=5;fm08_uefa_private_modern_load_control.bytes=sizeof fm08_uefa_private_modern_load_control;
    context.owner=owner;context.control=&control;context.load=&fm08_uefa_private_modern_load_control;
    context.token=&token;context.root=&root;context.database=(void *)0x1234;context.lookup=lookup;context.world_mode=fm08_uefa_private_world_mode;
    calls.abi=1;calls.gate.abi=1;calls.gate.owner=owner;calls.gate.context=&context;calls.gate.frame=fm08_reputation_rankinfo_native_frame;calls.gate.yield=yield;
    calls.lookup=one;calls.replace=one;calls.clear=clear;calls.teardown=clear;calls.year=year;calls.hold=stop;
    check(fm08_reputation_rankinfo_calls_configure(&calls)==1);
    dispatch.abi=1;dispatch.context=&context;dispatch.owner=owner;dispatch.competition_vtable=table;
    dispatch.frame=fm08_reputation_rankinfo_native_frame;dispatch.snapshot=fm08_reputation_rankinfo_native_snapshot;dispatch.original=original;dispatch.hold=stop;
    check(fm08_reputation_rankinfo_dispatch_configure(&dispatch)==1);
    table[0x284/4]=(const void *)0xD73AE0;*(const void ***)comp=table;*(int *)(comp+0x14)=157097;
    check(fm08_reputation_rankinfo_native_frame(&context,&frame)==1&&frame.mode==4);
    call(comp,0xD6C94F,0,0);call(comp,0xD6C976,0,1);
    behavior=1;call(comp,0xD6C976,0,1);behavior=2;call(comp,0xD6C976,0xE1234567,1);behavior=0;
    check(fm08_reputation_rankinfo_owner_enter_fresh(owner,&pin)==1&&fm08_reputation_rankinfo_owner_release(owner,pin.lease)==1);
    before=originals;
    /* Both observed native template classes use D70BF0 -> D6C930. Selected
     * templates keep stock XML counts only while pristine and stage-empty. */
    *(unsigned short *)(comp+0xD8)=2007;
    for(i=0;i<3;++i){
        *(int *)(comp+0x14)=i==0?1301394:i==1?1301396:99000001;
        call(comp,0xD6C94F,0,0);call(comp,0xD6C976,0,1);
        comp[0xD4]=1;call(comp,0xD6C976,0xE2345678,1);comp[0xD4]=0;
        *(unsigned short *)(comp+0xD8)=0;call(comp,0xD6C976,0xE2345678,1);
        *(unsigned short *)(comp+0xD8)=2201;call(comp,0xD6C976,0xE2345678,1);
        *(unsigned short *)(comp+0xD8)=2007;
        call(comp,0xD6C8DC,0,0);call(comp,0xD6C906,0,1);
        call(comp,0xD7BF68,0,1);call(comp,0x12345678,0,1);
    }
    check(originals==before+18);before=originals;
    {const void *foreign_table[0xA2]={0};foreign_table[0x284/4]=(const void *)0xD73AE0;
     *(const void ***)comp=foreign_table;call(comp,0xD6C976,0xE2345678,1);*(const void ***)comp=table;}
    *(int *)(comp+0x14)=157097;call(comp,0xD6C975,0,1);before=originals;
    call(NULL,0xD6C976,0xE2345678,1);call((void *)1,0xD6C8DC,0xE2345678,1);
    table[0x284/4]=(const void *)0xD73AE1;call(comp,0xD6C976,0xE2345678,1);table[0x284/4]=(const void *)0xD73AE0;
    check(originals==before);
    /* A partially begun load/count request must refuse BEFORE touching COMP. */
    for(i=0;i<16;++i){unsigned *p=(unsigned *)&control;unsigned old=p[i];p[i]=old?old+1:1;call((void *)1,0xD6C976,0xE2345678,1);p[i]=old;}
    for(i=0;i<16;++i){unsigned *p=(unsigned *)&fm08_uefa_private_modern_load_control;unsigned old=p[i];p[i]=old?old+1:1;call((void *)1,0xD6C976,0xE2345678,1);p[i]=old;}
    token=0;call((void *)1,0xD6C976,0xE2345678,1);token=5856874;
    world=-1;call((void *)1,0xD6C976,0xE2345678,1);world=2;
    /* Owner admission is CLOSED even if a stale external header remains pristine. */
    entered=CreateEventW(NULL,TRUE,FALSE,NULL);finish=CreateEventW(NULL,TRUE,FALSE,NULL);behavior=3;
    thread=CreateThread(NULL,0,worker,NULL,0,NULL);check(thread&&WaitForSingleObject(entered,10000)==WAIT_OBJECT_0);
    check(fm08_reputation_rankinfo_owner_begin_world(owner,1)==FM08_REP_RANK_DRAINING);
    call((void *)1,0xD6C976,0xE2345678,1);SetEvent(finish);
    check(WaitForSingleObject(thread,10000)==WAIT_OBJECT_0&&GetExitCodeThread(thread,&code)&&code==0);
    CloseHandle(thread);CloseHandle(entered);CloseHandle(finish);
    check(fm08_reputation_rankinfo_owner_begin_world(owner,1)==1);
    check(fm08_reputation_rankinfo_owner_finish_classic(owner,1)==1);
    check(fm08_reputation_rankinfo_owner_enter_fresh(owner,&pin)==-1);
    check(fm08_reputation_rankinfo_owner_destroy(owner)==1);
    printf("{\"Status\":\"%s\",\"Checks\":%u,\"OriginalCalls\":%u,\"Refusals\":%u,\"Failures\":%u}\n",failures?"FAIL":"PASS_COLD_STOCK_QUERY_ALL_CALLERS_FRESH_LEASE_AND_CLOSED_LOAD",checks,originals,holds,failures);
    return failures?1:0;
}
