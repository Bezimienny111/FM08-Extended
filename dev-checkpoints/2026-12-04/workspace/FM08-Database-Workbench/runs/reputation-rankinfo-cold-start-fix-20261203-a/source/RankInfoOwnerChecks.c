#include <windows.h>
#include <stdlib.h>
#include <string.h>
static volatile LONG owner_allocations;
static void *counted_calloc(size_t count,size_t bytes)
{InterlockedIncrement(&owner_allocations);return calloc(count,bytes);}
#define calloc counted_calloc
#include "ReputationRankInfoOwner.c"
#undef calloc
#define main retained_mock_query_main
#include "RankInfoQueryChecks.c"
#undef main

static volatile LONG owner_release_errors,real_releases,worker_checks,worker_errors;
static fm08_uefa_qualifying_state graphs[3],unchanged[2],badgraphs[3];
static int __cdecl real_acquire(void *ctx,const void *receiver,fm08_reputation_rankinfo_lease *scope)
{
    int result=fm08_reputation_rankinfo_owner_enter(ctx,scope),id,year;
    if(result!=1)return result;
    id=*(const int *)((const unsigned char *)receiver+0x14);
    year=*(const unsigned short *)((const unsigned char *)receiver+0xD8);
    result=fm08_reputation_rankinfo_owner_select(ctx,id,year,scope);
    if(result==1){scope->current=hosts[1];scope->archive=hosts[0];}return result;
}
static int __cdecl real_check(void *ctx,const fm08_reputation_rankinfo_lease *scope)
{return fm08_reputation_rankinfo_owner_check(ctx,scope);}
static void __cdecl real_release(void *ctx,unsigned __int64 cookie)
{
    if(fm08_reputation_rankinfo_owner_release(ctx,cookie)!=1)InterlockedIncrement(&owner_release_errors);
    InterlockedIncrement(&real_releases);
}
static void wc(int ok){InterlockedIncrement(&worker_checks);if(!ok)InterlockedIncrement(&worker_errors);}
typedef struct {
    fm08_reputation_rankinfo_owner *owner;HANDLE held,finish;
    fm08_reputation_rankinfo_lease scope;
} held_worker;
static DWORD WINAPI hold_one(void *raw)
{
    held_worker *w=raw;
    wc(fm08_reputation_rankinfo_owner_acquire(w->owner,1301394,2008,&w->scope)==1);
    SetEvent(w->held);wc(WaitForSingleObject(w->finish,10000)==WAIT_OBJECT_0);
    wc(fm08_reputation_rankinfo_owner_check(w->owner,&w->scope)==1);
    wc(fm08_reputation_rankinfo_owner_release(w->owner,w->scope.lease)==1);return 0;
}
static DWORD WINAPI stress(void *raw)
{
    fm08_reputation_rankinfo_owner *o=raw;fm08_reputation_rankinfo_lease s;unsigned i;
    for(i=0;i<2000;++i){
        memset(&s,0,sizeof s);wc(fm08_reputation_rankinfo_owner_acquire(o,1301394,2008,&s)==1);
        wc(fm08_reputation_rankinfo_owner_check(o,&s)==1);
        wc(fm08_reputation_rankinfo_owner_release(o,s.lease)==1);
    }return 0;
}
static void read_graph(const char *path,fm08_uefa_qualifying_state *s)
{
    FILE *f=fopen(path,"rb");check(f!=NULL);if(!f)exit(3);
    check(fread(s,1,sizeof *s,f)==sizeof *s&&fgetc(f)==EOF);fclose(f);
    check(fm08_uefa_qualifying_validate(s)==1);
}
int main(int argc,char **argv)
{
    static const unsigned char miss_tail[]={0x30,0xC0,0x5E,0x5F,0x5D,0x5B,0x83,0xC4,0x20,0xC2,0x0C,0};
    fm08_reputation_rankinfo_owner *o,*other;fm08_reputation_rankinfo_lease s,t,stale,sentinel,many[256];
    fm08_reputation_rankinfo_query_api api={2,NULL,host_vtable,real_acquire,real_check,real_release,original};
    unsigned baseline,i,y,l,before,changed=0,real_rows=0;unsigned char out[16],expected[16],book_before[sizeof o->book];
    signed char maximum;int raised,decision;LONGLONG serial_before;unsigned __int64 pub_before;
    held_worker held;HANDLE threads[8],one;LONG allocations_before;DWORD exitcode;
    if(argc!=3)return 2;
    if(retained_mock_query_main()!=0)return 1;baseline=checks;
    query=(query_fn)code(query_raw,sizeof query_raw,miss_tail,sizeof miss_tail);
    writer=(writer_fn)code(writer_raw,sizeof writer_raw,miss_tail,0);
    read_graph(argv[1],&graphs[0]);read_graph(argv[2],&graphs[1]);
    check(graphs[0].season==2007&&graphs[1].season==2008);memcpy(unchanged,graphs,sizeof unchanged);
    o=fm08_reputation_rankinfo_owner_create();other=fm08_reputation_rankinfo_owner_create();check(o&&other);
    api.context=o;memset(&sentinel,0x5B,sizeof sentinel);s=sentinel;
    check(fm08_reputation_rankinfo_owner_acquire(o,1301394,2007,&s)==-1&&!memcmp(&s,&sentinel,sizeof s));
    check(fm08_reputation_rankinfo_owner_begin_world(o,1)==1);
    check(fm08_reputation_rankinfo_owner_publish(o,1,17,graphs,sizeof graphs[0],1)==1);
    check(fm08_reputation_rankinfo_owner_destroy(o)==-1);
    check(fm08_reputation_rankinfo_owner_acquire(o,1301394,2007,&s)==1);stale=s;
    check(fm08_reputation_rankinfo_owner_begin_annual(o,1,17)==-2);
    check(fm08_reputation_rankinfo_owner_check(o,&s)==1);
    t=sentinel;check(fm08_reputation_rankinfo_owner_acquire(o,1301394,2007,&t)==-1&&!memcmp(&t,&sentinel,sizeof t));
    check(fm08_reputation_rankinfo_owner_publish(o,1,17,graphs,2*sizeof graphs[0],2)==-1);
    check(fm08_reputation_rankinfo_owner_release(o,s.lease)==1);
    check(fm08_reputation_rankinfo_owner_release(o,s.lease)==-1);
    check(fm08_reputation_rankinfo_owner_begin_annual(o,1,17)==1);
    check(fm08_reputation_rankinfo_owner_publish(o,1,17,graphs,2*sizeof graphs[0],2)==1);
    check(fm08_reputation_rankinfo_owner_check(o,&stale)==-1);
    allocations_before=owner_allocations;
    for(cup=0;cup<3;++cup){reset();for(y=0;y<2;++y)for(l=0;l<11;++l){
        memcpy(expected,rows[y][l],16);memcpy(expected,&historical_counts[y][cup][l],2);maximum=-7;
        decision=run(&api,hosts[y],(int)l,out,&maximum,&raised);
        check(decision==1&&!raised&&maximum==11&&!memcmp(out,expected,16));
        if(memcmp(expected,rows[y][l],2))++changed;++real_rows;
    }}
    check(real_rows==66&&changed==5&&real_releases==66&&!owner_release_errors&&owner_allocations==allocations_before);
    /* Exceptions in the real query adapter release a real owner lease. */
    cup=0;reset();bad=16;before=(unsigned)real_releases;maximum=-7;
    check(run(&api,hosts[1],9,out,&maximum,&raised)==-99&&raised&&real_releases==(LONG)before+1&&!o->live);
    bad=0;
    /* The same numeric epoch/token/counts in another owner cannot forge a lease. */
    check(fm08_reputation_rankinfo_owner_begin_world(other,1)==1);
    check(fm08_reputation_rankinfo_owner_publish(other,1,17,graphs,2*sizeof graphs[0],2)==1);
    check(fm08_reputation_rankinfo_owner_acquire(o,1301394,2008,&s)==1);
    check(fm08_reputation_rankinfo_owner_acquire(other,1301394,2008,&t)==1);
    check(s.lease!=t.lease&&fm08_reputation_rankinfo_owner_check(other,&s)==-1);
    check(fm08_reputation_rankinfo_owner_release(other,s.lease)==-1);
    check(fm08_reputation_rankinfo_owner_release(o,s.lease)==1&&fm08_reputation_rankinfo_owner_release(other,t.lease)==1);
    check(fm08_reputation_rankinfo_owner_begin_annual(other,1,17)==1&&fm08_reputation_rankinfo_owner_destroy(other)==1);
    /* Native resets cannot proceed while a different thread reads old metadata. */
    memset(&held,0,sizeof held);held.owner=o;held.held=CreateEventW(NULL,TRUE,FALSE,NULL);held.finish=CreateEventW(NULL,TRUE,FALSE,NULL);
    one=CreateThread(NULL,0,hold_one,&held,0,NULL);check(one&&held.held&&held.finish);
    check(WaitForSingleObject(held.held,10000)==WAIT_OBJECT_0);
    check(fm08_reputation_rankinfo_owner_begin_world(o,2)==2);
    check(fm08_reputation_rankinfo_owner_check(o,&held.scope)==-1&&fm08_reputation_rankinfo_owner_release(o,held.scope.lease)==-1);
    check(fm08_reputation_rankinfo_owner_publish(o,2,17,graphs,2*sizeof graphs[0],2)==-1);
    t=sentinel;check(fm08_reputation_rankinfo_owner_acquire(o,1301394,2008,&t)==-1&&!memcmp(&t,&sentinel,sizeof t));
    SetEvent(held.finish);check(WaitForSingleObject(one,10000)==WAIT_OBJECT_0);
    check(GetExitCodeThread(one,&exitcode)&&exitcode==0);CloseHandle(one);CloseHandle(held.held);CloseHandle(held.finish);
    check(fm08_reputation_rankinfo_owner_begin_world(o,2)==1);
    check(fm08_reputation_rankinfo_owner_publish(o,2,17,graphs,2*sizeof graphs[0],2)==1);
    check(fm08_reputation_rankinfo_owner_begin_world(o,1)==-1&&fm08_reputation_rankinfo_owner_begin_world(o,2)==-1);
    check(fm08_reputation_rankinfo_owner_check(o,&held.scope)==-1);
    allocations_before=owner_allocations;
    for(i=0;i<8;++i){threads[i]=CreateThread(NULL,0,stress,o,0,NULL);check(threads[i]!=NULL);}
    check(WaitForMultipleObjects(8,threads,TRUE,10000)==WAIT_OBJECT_0);
    for(i=0;i<8;++i){check(GetExitCodeThread(threads[i],&exitcode)&&exitcode==0);CloseHandle(threads[i]);}
    check(!worker_errors&&worker_checks==48004&&!o->live&&owner_allocations==allocations_before);
    /* Invalid annual replacement cannot erase or rewrite old count years. */
    memcpy(book_before,o->book,sizeof book_before);
    check(fm08_reputation_rankinfo_owner_begin_annual(o,2,18)==-1&&o->phase==1);
    check(fm08_reputation_rankinfo_owner_begin_annual(o,2,17)==1);
    memcpy(badgraphs,graphs,2*sizeof graphs[0]);badgraphs[0]=graphs[1];badgraphs[0].season=2007;
    check(fm08_uefa_qualifying_validate(&badgraphs[0])==1);
    check(fm08_reputation_rankinfo_owner_publish(o,2,17,badgraphs,2*sizeof graphs[0],2)==-1);
    check(fm08_reputation_rankinfo_owner_publish(o,2,17,graphs,sizeof graphs[0],1)==-1);
    badgraphs[0]=graphs[1];badgraphs[1]=graphs[0];
    check(fm08_reputation_rankinfo_owner_publish(o,2,17,badgraphs,2*sizeof graphs[0],2)==-1);
    memcpy(badgraphs,graphs,2*sizeof graphs[0]);badgraphs[2]=graphs[1];badgraphs[2].season=2010;
    check(fm08_reputation_rankinfo_owner_publish(o,2,17,badgraphs,sizeof badgraphs,3)==-1);
    check(!memcmp(book_before,o->book,sizeof book_before)&&o->phase==2);
    check(fm08_reputation_rankinfo_owner_publish(o,2,17,graphs,2*sizeof graphs[0],2)==1);
    /* Capacity and exhaustion refuse without publishing an output lease. */
    for(i=0;i<256;++i)check(fm08_reputation_rankinfo_owner_acquire(o,1301394,2008,&many[i])==1);
    s=sentinel;check(fm08_reputation_rankinfo_owner_acquire(o,1301394,2008,&s)==-1&&!memcmp(&s,&sentinel,sizeof s));
    check(fm08_reputation_rankinfo_owner_begin_world(o,3)==-2);
    for(i=0;i<256;++i)check(fm08_reputation_rankinfo_owner_release(o,many[i].lease)==1);
    check(fm08_reputation_rankinfo_owner_begin_world(o,3)==1);
    check(fm08_reputation_rankinfo_owner_publish(o,3,17,graphs,2*sizeof graphs[0],2)==1);
    serial_before=lease_serial;lease_serial=(LONGLONG)(ULLONG_MAX>>9);s=sentinel;
    check(fm08_reputation_rankinfo_owner_acquire(o,1301394,2008,&s)==-1&&!memcmp(&s,&sentinel,sizeof s));lease_serial=serial_before;
    pub_before=o->publication;o->publication=ULLONG_MAX;
    check(fm08_reputation_rankinfo_owner_begin_annual(o,3,17)==1);
    check(fm08_reputation_rankinfo_owner_publish(o,3,17,graphs,2*sizeof graphs[0],2)==-1);o->publication=pub_before;
    check(fm08_reputation_rankinfo_owner_publish(o,3,17,graphs,2*sizeof graphs[0],2)==1);
    check(fm08_reputation_rankinfo_owner_begin_world(o,UINT_MAX)==1);
    check(fm08_reputation_rankinfo_owner_publish(o,UINT_MAX,17,graphs,2*sizeof graphs[0],2)==1);
    check(fm08_reputation_rankinfo_owner_begin_world(o,0)==-1&&fm08_reputation_rankinfo_owner_begin_world(o,UINT_MAX)==-1);
    check(fm08_reputation_rankinfo_owner_begin_annual(o,UINT_MAX,17)==1);
    check(fm08_reputation_rankinfo_owner_destroy(o)==1);
    check(!memcmp(graphs,unchanged,sizeof unchanged)&&!owner_release_errors&&!worker_errors);
    printf("{\"Status\":\"%s\",\"OwnerChecks\":%u,\"OriginalQueryChecks\":%u,\"WorkerChecks\":%ld,\"StressLeases\":16000,\"Threads\":8,\"HeldResetBarrier\":true,\"RealOwnerQueryRows\":%u,\"ChangedCounts\":%u,\"OwnerBytes\":%u,\"HotAllocations\":0,\"Failures\":%u}\n",
        failures?"FAIL":"PASS_COUNT_OWNER_DRAIN_RESET_HISTORY_AND_ORIGINAL_QUERY_NOT_INSTALLED",checks-baseline,baseline,worker_checks,real_rows,changed,(unsigned)sizeof(fm08_reputation_rankinfo_owner),failures);
    VirtualFree((void *)query,0,MEM_RELEASE);VirtualFree((void *)writer,0,MEM_RELEASE);return failures?1:0;
}
