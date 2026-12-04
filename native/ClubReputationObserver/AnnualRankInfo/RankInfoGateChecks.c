#define main retained_query_main
#include "RankInfoQueryChecks.c"
#undef main
#include "ReputationRankInfoCalls.h"
#include "ReputationRankInfoBinding.h"
#include "ReputationRankInfoBook.h"
#include "RankInfoArchiveFixture.h"

static fm08_reputation_rankinfo_owner *gate_owner;
static fm08_reputation_rankinfo_gate_frame gate_frame;
static fm08_reputation_rankinfo_binding binding;
static fm08_reputation_rankinfo_query_api query_api;
static unsigned char *root;static unsigned char objects[2][8];static UINT_PTR object_vtable[1];
static fm08_rep_call_one native_replace;static unsigned char *book;static unsigned book_bytes;
static unsigned lookup_calls,clear_calls,destroy_calls,inside_reads,nesting,yields;
static int selected_case,normal_frame_changed;
static volatile LONG hold_calls;
static HANDLE held_event,release_event,reader;
static int __cdecl query_mode(void *unused){(void)unused;return gate_frame.mode==0?0:fm08_reputation_rankinfo_calls_reader()?1:-1;}
static int __cdecl query_snapshot(void *unused,int id,fm08_uefa_picker_binding_snapshot *s)
{(void)unused;check(id==uid());s->epoch=gate_frame.epoch;s->token=gate_frame.token;s->current=hosts[1];s->archive=hosts[0];return 1;}
static int __cdecl frame(void *unused,fm08_reputation_rankinfo_gate_frame *out)
{(void)unused;*out=gate_frame;SetLastError(0xBAD);return 1;}
static DWORD WINAPI hold_reader(void *unused)
{
    fm08_reputation_rankinfo_lease pin;(void)unused;
    if(fm08_reputation_rankinfo_owner_enter(gate_owner,&pin)!=1)return 1;
    SetEvent(held_event);if(WaitForSingleObject(release_event,10000)!=WAIT_OBJECT_0)return 2;
    return fm08_reputation_rankinfo_owner_release(gate_owner,pin.lease)==1?0:3;
}
static void __cdecl gate_yield(void *unused)
{(void)unused;++yields;SetEvent(release_event);check(WaitForSingleObject(reader,10000)==WAIT_OBJECT_0);}
static void __cdecl native_hold(int reason,int kind)
{(void)kind;if(reason!=-240)ExitProcess(7);InterlockedIncrement(&hold_calls);RaiseException(0xE2345678,0,0,NULL);}
static void inside(void)
{
    fm08_reputation_rankinfo_lease s;unsigned char row[16];signed char maximum=-7;int raised;
    check(fm08_reputation_rankinfo_calls_warm(0xD6C94F)&&fm08_reputation_rankinfo_calls_warm(0xD6C976));
    check(!fm08_reputation_rankinfo_calls_warm(0xD6B978));
    if(gate_frame.mode==1){
        check(fm08_reputation_rankinfo_owner_enter(gate_owner,&s)==-1);
        if(fm08_reputation_rankinfo_calls_reader()){
            check(run(&query_api,hosts[1],10,row,&maximum,&raised)==1&&!raised&&maximum==11&&*(short *)row==5);++inside_reads;
        }else{
            unsigned before=originals;
            check(run(&query_api,(void *)1,10,row,&maximum,&raised)==-1&&!raised&&originals==before);
        }
        check(fm08_reputation_rankinfo_owner_begin_world(gate_owner,gate_frame.epoch+1)==-1);
        check(fm08_reputation_rankinfo_owner_destroy(gate_owner)==-1);
    }else if(gate_frame.mode==2||gate_frame.mode==3)check(fm08_reputation_rankinfo_owner_enter_writer(gate_owner,&s)==-1);
}
static unsigned int __fastcall destroyed(void *self,void *unused,unsigned int flag)
{
    (void)unused;check(flag==1&&*(void **)(root+0x3514)==self);++destroy_calls;
    if(gate_frame.mode)inside();SetLastError(0x456);return 0x1234ABCD;
}
static unsigned int __fastcall clear(void *self,void *unused)
{(void)unused;check(self==hosts[1]);++clear_calls;if(gate_frame.mode)inside();SetLastError(0x321);return 0xC1EAF1A6;}
static unsigned int __fastcall lookup(void *self,void *unused,unsigned int year)
{
    unsigned int value;(void)unused;check(self==hosts[1]&&year==2008);++lookup_calls;
    if(selected_case==8){++nesting;return fm08_reputation_rankinfo_lookup(self,NULL,year);}
    check(GetLastError()==0xF00D);
    value=fm08_reputation_rankinfo_clear(self,NULL);check(value==0xC1EAF1A6&&GetLastError()==0x321);
    value=fm08_reputation_rankinfo_replace(root,NULL,(unsigned int)objects[1]);check(value==0x1234ABCD&&GetLastError()==0x456);
    if(selected_case==2)RaiseException(0xE1234567,0,0,NULL);
    if(selected_case==6){++gate_frame.token;normal_frame_changed=1;}
    SetLastError(0x789);return 0xBEEF8765;
}
static unsigned int __fastcall teardown(void *self,void *unused)
{(void)unused;check(self==root);(void)fm08_reputation_rankinfo_replace(root,NULL,0);SetLastError(0x777);return 0xD1ED;}
static unsigned int __fastcall year(void *self,void *unused,void *comp,unsigned int a,unsigned int b,unsigned int c)
{(void)unused;check(self==(void *)0x1234&&comp==hosts[1]&&a==1&&b==2&&c==3);return fm08_reputation_rankinfo_lookup(comp,NULL,2008);}
static int call_lookup(unsigned int *value)
{
    int observed=0;__try{*value=fm08_reputation_rankinfo_year((void *)0x1234,NULL,hosts[1],1,2,3);}
    __except((GetExceptionCode()==0xE1234567||GetExceptionCode()==0xE2345678)?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){observed=(GetExceptionCode()==0xE1234567)?1:2;}
    return observed;
}
#ifndef RANKINFO_GATE_MAIN
#define RANKINFO_GATE_MAIN main
#endif
int RANKINFO_GATE_MAIN(int argc,char **argv)
{
    static const unsigned char miss_tail[]={0x30,0xC0,0x5E,0x5F,0x5D,0x5B,0x83,0xC4,0x20,0xC2,0x0C,0};
    fm08_reputation_rankinfo_calls_api calls={0};fm08_reputation_rankinfo_lease pin={0};FILE *f;long length=0;
    unsigned int value=0;int observed;DWORD exitcode,observed_error;
    if(argc!=3)return 2;selected_case=atoi(argv[2]);check(selected_case>=0&&selected_case<=8);
    f=fopen(argv[1],"rb");check(f!=NULL);if(!f)return 3;
    if(fseek(f,0,SEEK_END)||(length=ftell(f))<=32||(unsigned long)length>32u+FM08_REP_RANK_YEARS*sizeof(fm08_uefa_qualifying_state)||fseek(f,0,SEEK_SET)){fclose(f);return 3;}
    book_bytes=(unsigned)length;
    book=malloc(book_bytes);check(book!=NULL);if(!book)return 3;check(fread(book,1,book_bytes,f)==book_bytes&&fgetc(f)==EOF);fclose(f);
    gate_frame.mode=1;gate_frame.epoch=7;gate_frame.token=((unsigned int *)book)[4];
    gate_owner=fm08_reputation_rankinfo_owner_create();check(gate_owner!=NULL);
    check(fm08_reputation_rankinfo_owner_begin_world(gate_owner,7)==1);
    check(fm08_reputation_rankinfo_book_publish(gate_owner,7,gate_frame.token,book,book_bytes)==1);
    query=(query_fn)code(query_raw,sizeof query_raw,miss_tail,sizeof miss_tail);
    writer=(writer_fn)code(writer_raw,sizeof writer_raw,miss_tail,0);native_replace=(fm08_rep_call_one)code(archive_replace_raw,sizeof archive_replace_raw,miss_tail,0);
    cup=1;reset();*(unsigned short *)(hosts[1]+0xD8)=2009;
    binding.abi=1;binding.owner=gate_owner;binding.mode=query_mode;binding.snapshot=query_snapshot;
    query_api.abi=2;query_api.context=&binding;query_api.competition_vtable=host_vtable;
    query_api.acquire=fm08_reputation_rankinfo_binding_acquire;query_api.check=fm08_reputation_rankinfo_binding_check;
    query_api.release=fm08_reputation_rankinfo_binding_release;query_api.original=original;
    root=calloc(1,0x3518);check(root!=NULL);object_vtable[0]=(UINT_PTR)destroyed;
    *(void **)objects[0]=object_vtable;*(void **)objects[1]=object_vtable;*(void **)(root+0x3514)=objects[0];
    calls.abi=1;calls.gate.abi=1;calls.gate.owner=gate_owner;calls.gate.frame=frame;calls.gate.yield=gate_yield;
    calls.lookup=lookup;calls.replace=native_replace;calls.clear=clear;calls.teardown=teardown;calls.year=year;calls.hold=native_hold;
    check(fm08_reputation_rankinfo_calls_configure(&calls)==1&&fm08_reputation_rankinfo_calls_configure(&calls)==0);
    check(!fm08_reputation_rankinfo_calls_warm(0xD6C94F));
    if(selected_case==1){held_event=CreateEventW(NULL,TRUE,FALSE,NULL);release_event=CreateEventW(NULL,TRUE,FALSE,NULL);
        check(held_event&&release_event);reader=CreateThread(NULL,0,hold_reader,NULL,0,NULL);check(reader&&WaitForSingleObject(held_event,10000)==WAIT_OBJECT_0);}
    if(selected_case==3)check(fm08_reputation_rankinfo_owner_enter(gate_owner,&pin)==1);
    if(selected_case==4){gate_frame.mode=2;gate_frame.epoch=8;check(fm08_reputation_rankinfo_owner_begin_world(gate_owner,8)==1);}
    if(selected_case==5){gate_frame.mode=3;check(fm08_reputation_rankinfo_owner_begin_annual(gate_owner,7,gate_frame.token)==1);}
    if(selected_case==7)gate_frame.mode=0;
    SetLastError(0xF00D);observed=call_lookup(&value);observed_error=GetLastError();
    if(selected_case==2||selected_case==6||selected_case==8){
        check(observed==(selected_case==2?1:2));check(fm08_reputation_rankinfo_owner_enter(gate_owner,&pin)==-1);
        check(fm08_reputation_rankinfo_owner_enter_writer(gate_owner,&pin)==-1);
        check(fm08_reputation_rankinfo_owner_begin_world(gate_owner,9)==-1);
        check(!fm08_reputation_rankinfo_calls_warm(0xD6C94F));
        if(selected_case==6)check(normal_frame_changed&&observed_error==0x789);
        if(selected_case==8)check(nesting==63&&hold_calls==1);
    }else if(selected_case==3){
        check(observed==2&&lookup_calls==0&&clear_calls==0&&destroy_calls==0&&yields==0);
        check(fm08_reputation_rankinfo_owner_release(gate_owner,pin.lease)==1);
        check(fm08_reputation_rankinfo_owner_finish_archive(gate_owner,7,gate_frame.token)==1);
    }else{
        check(!observed&&value==0xBEEF8765&&GetLastError()==0x789&&lookup_calls==1&&clear_calls==1&&destroy_calls==1);
        check(*(void **)(root+0x3514)==objects[1]);
        if(selected_case==4||selected_case==5){
            check(fm08_reputation_rankinfo_owner_enter(gate_owner,&pin)==-1);
            check(fm08_reputation_rankinfo_calls_warm(0xD6C976));
            ((unsigned int *)book)[3]=gate_frame.epoch;
            check(fm08_reputation_rankinfo_book_publish(gate_owner,gate_frame.epoch,gate_frame.token,book,book_bytes)==1);gate_frame.mode=1;
        }
        check(fm08_reputation_rankinfo_owner_enter(gate_owner,&pin)==1&&fm08_reputation_rankinfo_owner_release(gate_owner,pin.lease)==1);
        if(selected_case!=7){
            value=fm08_reputation_rankinfo_teardown(root,NULL);check(value==0xD1ED&&GetLastError()==0x777&&*(void **)(root+0x3514)==NULL);
            check(fm08_reputation_rankinfo_owner_enter(gate_owner,&pin)==-1&&fm08_reputation_rankinfo_owner_enter_writer(gate_owner,&pin)==-1);
            check(fm08_reputation_rankinfo_owner_begin_world(gate_owner,gate_frame.epoch+1)==1);
        }
    }
    if(reader){check(yields==1&&GetExitCodeThread(reader,&exitcode)&&exitcode==0);CloseHandle(reader);CloseHandle(held_event);CloseHandle(release_event);}
    printf("{\"Status\":\"%s\",\"Case\":%d,\"Checks\":%u,\"NativeDestructors\":%u,\"NestedYearReads\":%u,\"Drains\":%u,\"Holds\":%ld,\"Failures\":%u}\n",
        failures?"FAIL":"PASS_TYPED_NATIVE_MUTATION_GATE_ORIGINAL_ARCHIVE_SETTER_NOT_INSTALLED",selected_case,checks,destroy_calls,inside_reads,yields,hold_calls,failures);
    return failures?1:0;
}
