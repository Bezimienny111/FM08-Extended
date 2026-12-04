#include "ReputationRankInfoConstructor.h"
#include "ReputationRankInfoDispatch.h"
#include "ReputationRankInfoBook.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks,failures,clears,getters,stops,snapshots;static int which,published;
static fm08_reputation_rankinfo_owner *owner;static unsigned char objects[2][32];
static HANDLE entered,release_worker;static unsigned int token;
typedef unsigned int (__fastcall *clear_fn)(void *,void *);
typedef unsigned char (__fastcall *getter_fn)(const void *,void *,int,void *,signed char *);
static clear_fn clear_stub,year_clear_stub;static getter_fn getter_stub;
static void check(int v){++checks;if(!v)++failures;}
static void __cdecl stop(int reason,int kind)
{check((reason==-241&&kind==0)||(reason==-249&&kind==6));++stops;RaiseException(0xE2345678,0,0,NULL);}
static int __cdecl frame(void *unused,fm08_reputation_rankinfo_gate_frame *f)
{(void)unused;if(!published)return -1;f->mode=1;f->epoch=7;f->token=token;return 1;}
static void __cdecl wait_reader(void *unused){(void)unused;check(0);}
static int __cdecl snapshot(void *unused,int uid,fm08_uefa_picker_binding_snapshot *s)
{(void)unused;(void)uid;(void)s;++snapshots;return -1;}
static unsigned int __fastcall one(void *self,void *unused,unsigned int value)
{(void)self;(void)unused;return value;}
static unsigned int __fastcall year(void *self,void *unused,void *comp,unsigned int a,unsigned int b,unsigned int c)
{
    (void)unused;check(self==(void *)0x1234&&a==11&&b==22&&c==33);
    if(comp==objects[1]){SetLastError(0xF04);return 66;}
    check(comp==objects[0]&&fm08_reputation_rankinfo_constructor_clear(comp,0xD64998));
    check(!fm08_reputation_rankinfo_constructor_clear(comp,0xD80949));
    check(fm08_reputation_rankinfo_constructor_warm(comp,0xD6C976));
    SetLastError(0xABC);check(year_clear_stub(comp,NULL)==0xF01E&&GetLastError()==0xC1E);
    if(which==5){SetLastError(0xE70);RaiseException(0xE1234567,0,0,NULL);}
    SetLastError(0x7EA);return 0xBEEF;
}
static unsigned int __fastcall clear(void *self,void *unused)
{(void)unused;check(self==objects[0]||self==objects[1]);check(GetLastError()==0xABC);++clears;SetLastError(0xC1E);return 0xF01E;}
static unsigned char __fastcall get(const void *self,void *unused,int index,void *row,signed char *maximum)
{(void)unused;check(self==objects[0]||self==objects[1]);check(index==0x12340A&&GetLastError()==0xABC);++getters;
 if(row){memset(row,0x77,16);*(short *)row=6;}if(maximum)*maximum=11;SetLastError(0xAB1);return 1;}
static unsigned int __fastcall ctor(void *self,void *unused,unsigned int a,unsigned int b,unsigned int c)
{
    unsigned char row[16];signed char maximum=-7;unsigned before;int caught=0;(void)unused;
    check(a==11&&b==22&&c==33);check(GetLastError()==0xF00D);
    check(fm08_reputation_rankinfo_constructor_clear(self,0xD80949)==!published);
    check(!fm08_reputation_rankinfo_constructor_clear((void *)1,0xD80949));
    check(!fm08_reputation_rankinfo_constructor_clear(self,0xD80948));
    SetLastError(0xABC);check(clear_stub(self,NULL)==0xF01E&&GetLastError()==0xC1E);
    if(!published){
        check(fm08_reputation_rankinfo_constructor_warm(self,0xD6C94F));
        check(!fm08_reputation_rankinfo_constructor_warm(self,0xD6B978));
        SetLastError(0xABC);check(getter_stub(self,NULL,0x12340A,row,&maximum)==1&&maximum==11&&*(short *)row==6&&GetLastError()==0xAB1);
        before=getters;
        __try{(void)fm08_reputation_rankinfo_dispatch((void *)1,NULL,10,row,&maximum);}
        __except(GetExceptionCode()==0xE2345678?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=1;}
        check(caught&&getters==before&&snapshots==0);
    }
    if(which==1&&self==objects[0]){
        SetEvent(entered);check(WaitForSingleObject(release_worker,10000)==WAIT_OBJECT_0);
        SetLastError(0xF00D);check(fm08_reputation_rankinfo_constructor(objects[1],NULL,11,22,33)==(unsigned int)objects[1]&&GetLastError()==0xC70);
    }
    if(which==2){SetLastError(0xE70);RaiseException(0xE1234567,0,0,NULL);}
    SetLastError(0xC70);return (unsigned int)self;
}
static DWORD WINAPI worker(void *unused)
{(void)unused;SetLastError(0xF00D);return fm08_reputation_rankinfo_constructor(objects[0],NULL,11,22,33)==(unsigned int)objects[0]&&GetLastError()==0xC70?0:1;}
static void jump(unsigned char *p,const void *target)
{unsigned int rel=(unsigned int)target-(unsigned int)(p+5);p[0]=0xE8;memcpy(p+1,&rel,4);}
int main(int argc,char **argv)
{
    fm08_reputation_rankinfo_calls_api calls={0};fm08_reputation_rankinfo_dispatch_api dispatch={0};
    fm08_reputation_rankinfo_lease pin={0};MEMORY_BASIC_INFORMATION region;unsigned char *code,*book;
    unsigned bytes=32+3*sizeof(fm08_uefa_qualifying_state),value=0;DWORD old,exitcode;FILE *f;int caught=0;
    if(argc!=3)return 2;which=atoi(argv[2]);check(which>=0&&which<=5);
    *(int *)(objects[0]+0x14)=1301396;*(int *)(objects[1]+0x14)=which>=4?77:1301396;
    /* These addresses are allocated by THIS owned EXE,never patched in FM. */
    check(VirtualQuery((void *)0xD80000,&region,sizeof region)&&region.State==MEM_FREE);
    code=VirtualAlloc((void *)0xD80000,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(code!=(void *)0xD80000){fprintf(stderr,"Owned D80000 address unavailable\n");return 4;}
    jump(code+0x944,(void *)fm08_reputation_rankinfo_clear);code[0x949]=0xC3;clear_stub=(clear_fn)(code+0x944);
    check(VirtualProtect(code,0x10000,PAGE_EXECUTE_READ,&old)&&FlushInstructionCache(GetCurrentProcess(),code,0x10000));
    check(VirtualQuery((void *)0xD60000,&region,sizeof region)&&region.State==MEM_FREE);
    code=VirtualAlloc((void *)0xD60000,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(code!=(void *)0xD60000){fprintf(stderr,"Owned D60000 address unavailable\n");return 4;}
    memcpy(code+0xC965,"\xFF\x74\x24\x0C\xFF\x74\x24\x0C\xFF\x74\x24\x0C",12);
    jump(code+0xC971,(void *)fm08_reputation_rankinfo_dispatch);memcpy(code+0xC976,"\xC2\x0C\0",3);getter_stub=(getter_fn)(code+0xC965);
    jump(code+0x4993,(void *)fm08_reputation_rankinfo_clear);code[0x4998]=0xC3;year_clear_stub=(clear_fn)(code+0x4993);
    check(VirtualProtect(code,0x10000,PAGE_EXECUTE_READ,&old)&&FlushInstructionCache(GetCurrentProcess(),code,0x10000));
    f=fopen(argv[1],"rb");if(!f)return 3;book=malloc(bytes);if(!book){fclose(f);return 3;}
    check(fread(book,1,bytes,f)==bytes&&fgetc(f)==EOF);fclose(f);token=((unsigned *)book)[4];
    owner=fm08_reputation_rankinfo_owner_create();check(owner!=NULL);
    calls.abi=1;calls.gate.abi=1;calls.gate.owner=owner;calls.gate.frame=frame;calls.gate.yield=wait_reader;
    calls.lookup=one;calls.replace=one;calls.clear=clear;calls.teardown=clear;calls.year=year;calls.hold=stop;
    check(fm08_reputation_rankinfo_calls_configure(&calls)==1);
    dispatch.abi=1;dispatch.owner=owner;dispatch.competition_vtable=(void *)0x1234;dispatch.frame=frame;dispatch.snapshot=snapshot;dispatch.original=get;dispatch.hold=stop;
    check(fm08_reputation_rankinfo_dispatch_configure(&dispatch)==1);
    check(!fm08_reputation_rankinfo_constructor_configure(NULL,ctor,stop));
    check(fm08_reputation_rankinfo_constructor_configure(owner,ctor,stop)==1&&!fm08_reputation_rankinfo_constructor_configure(owner,ctor,stop));
    if(which==3){check(fm08_reputation_rankinfo_owner_begin_world(owner,7)==1&&fm08_reputation_rankinfo_book_publish(owner,7,token,book,bytes)==1);published=1;}
    if(which>=4){
        check(fm08_reputation_rankinfo_initial_year_arm((void *)0x1234,objects[1],11,22,33)==0);
        check(fm08_reputation_rankinfo_year((void *)0x1234,NULL,objects[1],11,22,33)==66&&GetLastError()==0xF04);
        check(fm08_reputation_rankinfo_initial_year_arm((void *)0x1234,objects[0],11,22,33)==1);
        check(fm08_reputation_rankinfo_owner_begin_world(owner,7)==FM08_REP_RANK_REENTRANT);
        __try{value=fm08_reputation_rankinfo_year((void *)0x1234,NULL,objects[0],11,22,33);}
        __except(GetExceptionCode()==0xE1234567?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=1;}
        check(which==5?caught&&GetLastError()==0xE70:!caught&&value==0xBEEF&&GetLastError()==0x7EA);
    }else if(which==1){
        HANDLE thread;entered=CreateEventW(NULL,TRUE,FALSE,NULL);release_worker=CreateEventW(NULL,TRUE,FALSE,NULL);
        thread=CreateThread(NULL,0,worker,NULL,0,NULL);check(thread&&WaitForSingleObject(entered,10000)==WAIT_OBJECT_0);
        check(fm08_reputation_rankinfo_owner_begin_world(owner,7)==FM08_REP_RANK_DRAINING);
        check(fm08_reputation_rankinfo_book_publish(owner,7,token,book,bytes)==-1);
        SetEvent(release_worker);check(WaitForSingleObject(thread,10000)==WAIT_OBJECT_0&&GetExitCodeThread(thread,&exitcode)&&exitcode==0);
        CloseHandle(thread);CloseHandle(entered);CloseHandle(release_worker);
    }else{
        SetLastError(0xF00D);
        __try{value=fm08_reputation_rankinfo_constructor(objects[0],NULL,11,22,33);}
        __except(GetExceptionCode()==0xE1234567?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=1;}
        check(which==2?caught&&GetLastError()==0xE70:!caught&&value==(unsigned int)objects[0]&&GetLastError()==0xC70);
    }
    check(!fm08_reputation_rankinfo_constructor_clear(objects[0],0xD80949)&&!fm08_reputation_rankinfo_constructor_warm(objects[0],0xD6C976));
    if(which!=3)check(fm08_reputation_rankinfo_owner_begin_world(owner,7)==1&&fm08_reputation_rankinfo_book_publish(owner,7,token,book,bytes)==1);
    check(fm08_reputation_rankinfo_owner_acquire(owner,1301396,2009,&pin)==1&&pin.counts[10]==5);
    check(fm08_reputation_rankinfo_owner_release(owner,pin.lease)==1);
    printf("{\"Status\":\"%s\",\"Case\":%d,\"Checks\":%u,\"ClearCalls\":%u,\"WarmCalls\":%u,\"RefusedOrdinaryQueries\":%u,\"Failures\":%u}\n",
        failures?"FAIL":"PASS_UNPUBLISHED_CONSTRUCTOR_LEASE_EXACT_CALLS_ABI_AND_DRAIN_NOT_INSTALLED",which,checks,clears,getters,stops,failures);
    free(book);return failures?1:0;
}
