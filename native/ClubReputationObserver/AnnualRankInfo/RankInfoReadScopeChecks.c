#define main retained_mock_main
#include "RankInfoQueryChecks.c"
#undef main
#include "ReputationRankInfoBinding.h"

static fm08_uefa_qualifying_state book[3];
static fm08_reputation_rankinfo_owner *scope_owner;
static fm08_reputation_rankinfo_binding scope_binding;
static unsigned snap_calls,scope_original_calls;
static int scope_mode=1,snapshot_bad,reentrant,worker_pause;
static HANDLE snapshot_entered,snapshot_finish;
static int __cdecl read_mode(void *unused){(void)unused;return scope_mode;}
static int __cdecl snap(void *unused,int id,fm08_uefa_picker_binding_snapshot *p)
{
    (void)unused;++snap_calls;check(id==uid());
    if(snapshot_bad==1)RaiseException(0xE1234567,0,0,NULL);
    if(worker_pause){SetEvent(snapshot_entered);check(WaitForSingleObject(snapshot_finish,10000)==WAIT_OBJECT_0);}
    p->epoch=7;p->token=19;p->current=hosts[1];p->archive=snapshot_bad==2?NULL:hosts[0];return 1;
}
static unsigned char __fastcall scope_original(const void *self,void *unused,int index,void *out,signed char *maximum)
{
    ++scope_original_calls;
    if(reentrant)check(fm08_reputation_rankinfo_owner_begin_archive(scope_owner,7,19)==FM08_REP_RANK_REENTRANT);
    return original(self,unused,index,out,maximum);
}
static void graph(const char *path,fm08_uefa_qualifying_state *g)
{
    FILE *f=fopen(path,"rb");check(f!=NULL);if(!f)exit(3);
    check(fread(g,1,sizeof *g,f)==sizeof *g&&fgetc(f)==EOF);fclose(f);check(fm08_uefa_qualifying_validate(g)==1);
}
typedef struct {fm08_reputation_rankinfo_query_api api;int result,raised;unsigned char row[16];} worker_query;
static DWORD WINAPI held_query(void *raw)
{
    worker_query *w=raw;signed char maximum=-7;
    w->result=run(&w->api,hosts[0],10,w->row,&maximum,&w->raised);return 0;
}
static DWORD WINAPI foreign_writer(void *unused)
{
    (void)unused;
    check(fm08_reputation_rankinfo_owner_begin_archive(scope_owner,7,19)==-1);
    check(fm08_reputation_rankinfo_owner_finish_archive(scope_owner,7,19)==-1);
    check(fm08_reputation_rankinfo_owner_begin_world(scope_owner,8)==-1);
    check(fm08_reputation_rankinfo_owner_begin_annual(scope_owner,7,19)==-1);
    check(fm08_reputation_rankinfo_owner_publish(scope_owner,7,19,book,sizeof book,3)==-1);return 0;
}
static int propagated_access_violation(const fm08_reputation_rankinfo_query_api *a,const void *receiver)
{
    int observed=0;unsigned char row[16];signed char maximum=-7;
    __try{(void)fm08_reputation_rankinfo_query(a,receiver,9,row,&maximum);}
    __except(GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){observed=1;}
    return observed;
}
int main(int argc,char **argv)
{
    static const unsigned char miss_tail[]={0x30,0xC0,0x5E,0x5F,0x5D,0x5B,0x83,0xC4,0x20,0xC2,0x0C,0};
    fm08_reputation_rankinfo_query_api a={2,&scope_binding,host_vtable,fm08_reputation_rankinfo_binding_acquire,
        fm08_reputation_rankinfo_binding_check,fm08_reputation_rankinfo_binding_release,scope_original};
    fm08_reputation_rankinfo_lease pin,stale,expected;unsigned y,c,l,before,baseline;
    unsigned char output[16];signed char maximum;int decision,raised;void *unreadable;HANDLE worker;worker_query w;DWORD exitcode;
    if(argc!=4)return 2;
    for(y=0;y<3;++y)graph(argv[y+1],&book[y]);check(book[0].season==2007&&book[1].season==2008&&book[2].season==2009);
    query=(query_fn)code(query_raw,sizeof query_raw,miss_tail,sizeof miss_tail);
    writer=(writer_fn)code(writer_raw,sizeof writer_raw,miss_tail,0);
    scope_owner=fm08_reputation_rankinfo_owner_create();check(scope_owner!=NULL);
    scope_binding.abi=1;scope_binding.owner=scope_owner;scope_binding.mode=read_mode;scope_binding.snapshot=snap;
    unreadable=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_NOACCESS);check(unreadable!=NULL);
    /* A closed owner rejects BEFORE touching even the first receiver byte. */
    before=snap_calls;maximum=-7;
    check(run(&a,unreadable,9,output,&maximum,&raised)==-1&&!raised&&maximum==-7&&snap_calls==before);
    scope_mode=0;check(run(&a,unreadable,9,output,&maximum,&raised)==0&&!raised);scope_mode=1;
    scope_mode=-1;check(run(&a,unreadable,9,output,&maximum,&raised)==-1&&!raised);scope_mode=1;
    a.abi=1;check(run(&a,unreadable,9,output,&maximum,&raised)==-1&&!raised);a.abi=2;
    check(fm08_reputation_rankinfo_owner_begin_world(scope_owner,7)==1);
    check(fm08_reputation_rankinfo_owner_publish(scope_owner,7,19,book,2*sizeof book[0],2)==1);
    check(fm08_reputation_rankinfo_owner_enter(scope_owner,&pin)==1);stale=pin;
    check(fm08_reputation_rankinfo_owner_check_read(scope_owner,&pin)==1);
    check(fm08_reputation_rankinfo_owner_begin_annual(scope_owner,7,19)==-2);
    check(fm08_reputation_rankinfo_owner_select(scope_owner,1301396,2008,&pin)==1&&pin.counts[10]==8);
    check(fm08_reputation_rankinfo_owner_select(scope_owner,1301396,2008,&pin)==-1);
    check(fm08_reputation_rankinfo_owner_check_read(scope_owner,&pin)==1);
    check(fm08_reputation_rankinfo_owner_release(scope_owner,pin.lease)==1);
    check(fm08_reputation_rankinfo_owner_publish(scope_owner,7,19,book,sizeof book,3)==1);
    check(fm08_reputation_rankinfo_owner_check_read(scope_owner,&stale)==-1);
    check(propagated_access_violation(&a,unreadable));
    /* A propagated fault still released the guard; a writer can now enter. */
    check(fm08_reputation_rankinfo_owner_begin_archive(scope_owner,7,19)==1);
    check(fm08_reputation_rankinfo_owner_finish_archive(scope_owner,7,19)==1);
    for(c=0;c<3;++c){cup=(int)c;reset();*(unsigned short *)(hosts[1]+0xD8)=2009;
        for(y=0;y<3;++y){const void *receiver=y==2?hosts[1]:hosts[0];
            *(unsigned short *)(hosts[0]+0xD8)=(unsigned short)(2007+y);
            for(l=0;l<11;++l){maximum=-7;
                check(fm08_reputation_rankinfo_owner_acquire(scope_owner,uid(),(int)(2007+y),&expected)==1);
                check(fm08_reputation_rankinfo_owner_release(scope_owner,expected.lease)==1);
                check(run(&a,receiver,(int)l,output,&maximum,&raised)==1&&!raised&&maximum==11);
                check(*(short *)output==expected.counts[l]);
            }
        }
    }
    cup=1;reset();*(unsigned short *)(hosts[1]+0xD8)=2009;
    reentrant=1;check(run(&a,hosts[0],10,output,&maximum,&raised)==1&&!raised);reentrant=0;
    check(fm08_reputation_rankinfo_owner_finish_archive(scope_owner,7,19)==1);
    snapshot_bad=1;check(run(&a,hosts[0],10,output,&maximum,&raised)==-99&&raised);snapshot_bad=0;
    check(fm08_reputation_rankinfo_owner_begin_archive(scope_owner,7,19)==1);
    baseline=scope_original_calls;before=snap_calls;
    check(run(&a,unreadable,10,output,&maximum,&raised)==-1&&!raised&&snap_calls==before&&scope_original_calls==baseline);
    check(fm08_reputation_rankinfo_owner_publish(scope_owner,7,19,book,sizeof book,3)==-1);
    worker=CreateThread(NULL,0,foreign_writer,NULL,0,NULL);check(worker!=NULL);
    check(WaitForSingleObject(worker,10000)==WAIT_OBJECT_0);CloseHandle(worker);
    check(fm08_reputation_rankinfo_owner_finish_archive(scope_owner,7,19)==1);
    snapshot_bad=2;check(run(&a,hosts[0],10,output,&maximum,&raised)==-1&&!raised);snapshot_bad=0;
    /* An admitted reader remains valid; a different thread must drain it. */
    snapshot_entered=CreateEventW(NULL,TRUE,FALSE,NULL);snapshot_finish=CreateEventW(NULL,TRUE,FALSE,NULL);
    check(snapshot_entered&&snapshot_finish);memset(&w,0,sizeof w);w.api=a;worker_pause=1;
    worker=CreateThread(NULL,0,held_query,&w,0,NULL);check(worker!=NULL);
    check(WaitForSingleObject(snapshot_entered,10000)==WAIT_OBJECT_0);
    check(fm08_reputation_rankinfo_owner_begin_archive(scope_owner,7,19)==2);
    check(fm08_reputation_rankinfo_owner_finish_archive(scope_owner,7,19)==-1);
    check(fm08_reputation_rankinfo_owner_begin_world(scope_owner,8)==-1);
    SetEvent(snapshot_finish);check(WaitForSingleObject(worker,10000)==WAIT_OBJECT_0);
    check(GetExitCodeThread(worker,&exitcode)&&exitcode==0&&w.result==1&&!w.raised&&*(short *)w.row==6);
    worker_pause=0;CloseHandle(worker);CloseHandle(snapshot_entered);CloseHandle(snapshot_finish);
    check(fm08_reputation_rankinfo_owner_begin_archive(scope_owner,7,19)==1);
    check(fm08_reputation_rankinfo_owner_finish_archive(scope_owner,7,19)==1);
    check(fm08_reputation_rankinfo_owner_begin_world(scope_owner,8)==1);
    check(fm08_reputation_rankinfo_owner_publish(scope_owner,8,19,book,sizeof book,3)==1);
    check(fm08_reputation_rankinfo_owner_check_read(scope_owner,&stale)==-1);
    check(fm08_reputation_rankinfo_owner_begin_world(scope_owner,9)==1);
    check(fm08_reputation_rankinfo_owner_destroy(scope_owner)==1);
    VirtualFree(unreadable,0,MEM_RELEASE);VirtualFree((void *)query,0,MEM_RELEASE);VirtualFree((void *)writer,0,MEM_RELEASE);
    decision=failures?1:0;
    printf("{\"Status\":\"%s\",\"Checks\":%u,\"YearRows\":99,\"UnreadableReceiverGate\":true,\"ArchiveDrain\":true,\"Failures\":%u}\n",
        failures?"FAIL":"PASS_READ_SCOPE_BEFORE_COMP_ACCESS_AND_ARCHIVE_DRAIN_NOT_INSTALLED",checks,failures);
    return decision;
}
