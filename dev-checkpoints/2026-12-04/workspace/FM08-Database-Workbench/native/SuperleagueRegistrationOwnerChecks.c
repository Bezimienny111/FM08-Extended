#include "SuperleagueRegistrationOwner.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

static volatile LONG checks,callbacks;
static int group_storage[4];
static const char register_key[]="register",other_key[]="transfer";
typedef char sg_test_x86_only[sizeof(void *)==4?1:-1];
#define NEED(x) do{if(!(x)){fprintf(stderr,"Failure line%d\n",__LINE__);return 1;}InterlockedIncrement(&checks);}while(0)
static void callback(void){InterlockedIncrement(&callbacks);}

typedef struct worker_context {
    sg_registration_owner *owner;
    uint32_t generation;
    HANDLE ready,finish;
} worker_context;

static DWORD WINAPI worker(LPVOID argument)
{
    worker_context *c=(worker_context *)argument;sg_registration_ticket ticket,scope;unsigned i;
    for(i=0;i<1000;++i){
        NEED(sg_owner_enter_group(c->owner,c->generation,&group_storage[1],&scope)==SG_GROUP_OTHER);
        NEED(scope.owner==c->owner&&scope.serial&&!scope.callback);
        NEED(sg_owner_acquire(c->owner,c->generation,&group_storage[0],register_key,(void *)callback,&ticket)==SG_REGISTRATION_ORIGINAL);
        NEED(ticket.callback==(void *)callback&&ticket.owner==c->owner&&ticket.serial);
        ((void (*)(void))ticket.callback)();
        NEED(sg_owner_release(c->owner,&ticket)==SG_OWNER_READY);
        NEED(sg_owner_release(c->owner,&scope)==SG_OWNER_READY);
    }
    return 0;
}

static DWORD WINAPI held_worker(LPVOID argument)
{
    worker_context *c=(worker_context *)argument;sg_registration_ticket ticket,scope;
    NEED(sg_owner_enter_group(c->owner,c->generation,&group_storage[1],&scope)==SG_GROUP_OTHER);
    NEED(sg_owner_acquire(c->owner,c->generation,&group_storage[0],register_key,(void *)callback,&ticket)==SG_REGISTRATION_ORIGINAL);
    NEED(SetEvent(c->ready));NEED(WaitForSingleObject(c->finish,5000)==WAIT_OBJECT_0);
    ((void (*)(void))ticket.callback)();
    NEED(sg_owner_release(c->owner,&ticket)==SG_OWNER_READY);
    NEED(sg_owner_release(c->owner,&scope)==SG_OWNER_READY);return 0;
}

static int group_scope(void)
{
    sg_registration_owner o={0},off={0};sg_registration_ticket ticket,old,other,sentinel,slots[SG_OWNER_LEASES];
    const void *groups[]={&group_storage[0],&group_storage[1]};unsigned char a[32]={1},b[32]={2};
    uint32_t generation=0,next=777;unsigned i;
    NEED(sg_owner_initialize(&o,1,register_key)==SG_OWNER_READY);
    memset(&sentinel,0x55,sizeof(sentinel));ticket=sentinel;
    NEED(sg_owner_enter_group(&o,0,groups[0],&ticket)==SG_OWNER_REFUSE&&!memcmp(&ticket,&sentinel,sizeof(ticket)));
    NEED(sg_owner_enter_group(0,0,groups[0],&ticket)==SG_OWNER_REFUSE);
    NEED(sg_owner_begin_world(&o,a,&generation)==SG_OWNER_READY);
    NEED(sg_owner_publish(&o,generation,a,groups,2,groups[0])==SG_OWNER_READY);
    NEED(sg_owner_enter_group(&o,generation,groups[0],0)==SG_OWNER_REFUSE);
    NEED(sg_owner_enter_group(&o,generation,0,&ticket)==SG_OWNER_REFUSE);
    NEED(sg_owner_enter_group(&o,generation,&group_storage[3],&ticket)==SG_OWNER_REFUSE);
    NEED(sg_owner_enter_group(&o,generation+1,groups[0],&ticket)==SG_OWNER_REFUSE);
    NEED(!memcmp(&ticket,&sentinel,sizeof(ticket))&&o.leases==0);
    NEED(sg_owner_enter_group(&o,generation,groups[0],&old)==SG_GROUP_HOST);
    NEED(old.owner==&o&&old.serial&&!old.callback&&o.leases==1);
    NEED(sg_owner_enter_group(&o,generation,groups[1],&other)==SG_GROUP_OTHER&&o.leases==2);
    NEED(sg_owner_begin_world(&o,b,&next)==SG_OWNER_DRAINING&&next==777);
    NEED(sg_owner_enter_group(&o,generation,groups[1],&ticket)==SG_OWNER_REFUSE);
    NEED(sg_owner_release(&o,&old)==SG_OWNER_READY);
    NEED(sg_owner_begin_world(&o,b,&next)==SG_OWNER_DRAINING);
    NEED(sg_owner_release(&o,&other)==SG_OWNER_READY);
    NEED(sg_owner_begin_world(&o,b,&next)==SG_OWNER_READY&&next==generation+1);
    NEED(sg_owner_publish(&o,next,b,groups,2,groups[0])==SG_OWNER_READY);
    NEED(sg_owner_enter_group(&o,generation,groups[0],&ticket)==SG_OWNER_REFUSE);
    NEED(sg_owner_enter_group(&o,next,groups[0],&ticket)==SG_GROUP_HOST);
    NEED(sg_owner_release(&o,&old)==SG_OWNER_REFUSE&&o.leases==1);
    NEED(sg_owner_release(&o,&ticket)==SG_OWNER_READY);
    NEED(sg_owner_release(&o,&ticket)==SG_OWNER_REFUSE);
    for(i=0;i<SG_OWNER_LEASES;++i)NEED(sg_owner_enter_group(&o,next,groups[i&1],&slots[i])==((i&1)?SG_GROUP_OTHER:SG_GROUP_HOST));
    ticket=sentinel;
    NEED(sg_owner_enter_group(&o,next,groups[0],&ticket)==SG_OWNER_REFUSE&&!memcmp(&ticket,&sentinel,sizeof(ticket)));
    NEED(sg_owner_acquire(&o,next,groups[0],register_key,(void *)callback,&ticket)==SG_REGISTRATION_REFUSE);
    for(i=0;i<SG_OWNER_LEASES;++i)NEED(sg_owner_release(&o,&slots[i])==SG_OWNER_READY);
    o.serial=UINT_MAX;NEED(sg_owner_enter_group(&o,next,groups[0],&ticket)==SG_OWNER_REFUSE&&o.leases==0);
    sg_owner_hold(&o);NEED(sg_owner_enter_group(&o,next,groups[0],&ticket)==SG_OWNER_REFUSE);
    NEED(sg_owner_initialize(&off,0,0)==SG_OWNER_READY);
    NEED(sg_owner_enter_group(&off,0,0,&ticket)==SG_GROUP_OFF&&!ticket.serial&&!ticket.owner&&!ticket.callback);
    NEED(sg_owner_release(&off,&ticket)==SG_OWNER_REFUSE);
    DeleteCriticalSection(&o.lock);DeleteCriticalSection(&off.lock);return 0;
}

static int invalid_publications(void)
{
    unsigned mode;unsigned char world[32]={1};const void *good[]={&group_storage[0],&group_storage[1]};
    for(mode=0;mode<5;++mode){
        sg_registration_owner o={0};uint32_t gen=0;const void *bad[2];uint32_t count=2;const void *host=good[0];
        NEED(sg_owner_initialize(&o,1,register_key)==SG_OWNER_READY);
        NEED(sg_owner_begin_world(&o,world,&gen)==SG_OWNER_READY);
        bad[0]=good[0];bad[1]=good[1];
        if(mode==0)count=0;
        if(mode==1)count=SG_OWNER_GROUPS+1;
        if(mode==2)bad[1]=0;
        if(mode==3)bad[1]=bad[0];
        if(mode==4)host=&group_storage[3];
        NEED(sg_owner_publish(&o,gen,world,bad,count,host)==SG_OWNER_REFUSE&&o.phase==SG_OWNER_HELD);
        DeleteCriticalSection(&o.lock);
    }
    return 0;
}

int main(void)
{
    sg_registration_owner o={0},foreign={0},off={0},stress={0},invalid={0};
    sg_registration_ticket ticket,foreign_ticket,copy,empty={0},slots[SG_OWNER_LEASES],sentinel;
    unsigned char a[32]={1},b[32]={2},c[32]={3},zero[32]={0};
    const void *groups[]={&group_storage[0],&group_storage[1],&group_storage[2]};
    uint32_t gen=0,other_gen=0,next=777;unsigned i;HANDLE threads[8],held;DWORD code;
    worker_context context;
    NEED(group_scope()==0);
    NEED(invalid_publications()==0);
    NEED(sg_owner_initialize(&invalid,1,0)==SG_OWNER_REFUSE);
    NEED(sg_owner_initialize(&invalid,2,register_key)==SG_OWNER_REFUSE);
    NEED(sg_owner_initialize(&o,1,register_key)==SG_OWNER_READY);
    NEED(sg_owner_initialize(&o,1,register_key)==SG_OWNER_REFUSE);
    memset(&sentinel,0x55,sizeof(sentinel));ticket=sentinel;
    NEED(sg_owner_acquire(&o,0,groups[0],register_key,(void *)callback,&ticket)==SG_REGISTRATION_REFUSE&&!memcmp(&ticket,&sentinel,sizeof(ticket)));
    NEED(sg_owner_begin_world(&o,zero,&gen)==SG_OWNER_REFUSE&&gen==0);
    NEED(sg_owner_begin_world(&o,a,&gen)==SG_OWNER_READY&&gen==1&&o.phase==SG_OWNER_PREPARING);
    NEED(sg_owner_publish(&o,gen,b,groups,3,groups[0])==SG_OWNER_REFUSE&&o.phase==SG_OWNER_PREPARING);
    NEED(sg_owner_publish(&o,gen+1,a,groups,3,groups[0])==SG_OWNER_REFUSE);
    NEED(sg_owner_publish(&o,gen,a,groups,3,groups[0])==SG_OWNER_READY);
    groups[1]=0;
    NEED(sg_owner_acquire(&o,gen,&group_storage[1],register_key,(void *)callback,&ticket)==SG_REGISTRATION_SUPPRESSED&&!ticket.callback&&!ticket.serial);
    groups[1]=&group_storage[1];
    NEED(sg_owner_acquire(&o,gen,&group_storage[3],register_key,(void *)callback,&ticket)==SG_REGISTRATION_REFUSE);
    NEED(sg_owner_acquire(&o,gen,groups[0],register_key,(void *)callback,&ticket)==SG_REGISTRATION_ORIGINAL&&o.leases==1);
    copy=ticket;copy.slot=SG_OWNER_LEASES;
    NEED(sg_owner_release(&o,&copy)==SG_OWNER_REFUSE&&o.leases==1);
    copy=ticket;++copy.serial;
    NEED(sg_owner_release(&o,&copy)==SG_OWNER_REFUSE&&o.leases==1);
    copy=ticket;
    NEED(sg_owner_begin_world(&o,b,&next)==SG_OWNER_DRAINING&&next==777&&o.generation==gen);
    NEED(sg_owner_acquire(&o,gen,groups[0],register_key,(void *)callback,&foreign_ticket)==SG_REGISTRATION_REFUSE);
    NEED(sg_owner_begin_world(&o,c,&next)==SG_OWNER_REFUSE);
    NEED(sg_owner_acquire(&o,gen,groups[0],other_key,(void *)callback,&foreign_ticket)==SG_REGISTRATION_ORIGINAL&&!foreign_ticket.serial);
    NEED(sg_owner_initialize(&foreign,1,register_key)==SG_OWNER_READY);
    NEED(sg_owner_begin_world(&foreign,a,&other_gen)==SG_OWNER_READY);
    NEED(sg_owner_publish(&foreign,other_gen,a,groups,3,groups[0])==SG_OWNER_READY);
    NEED(sg_owner_acquire(&foreign,other_gen,groups[0],register_key,(void *)callback,&foreign_ticket)==SG_REGISTRATION_ORIGINAL);
    NEED(sg_owner_release(&o,&foreign_ticket)==SG_OWNER_REFUSE&&o.leases==1);
    NEED(sg_owner_release(&foreign,&foreign_ticket)==SG_OWNER_READY);
    NEED(sg_owner_release(&o,&empty)==SG_OWNER_REFUSE);
    NEED(sg_owner_release(&o,&ticket)==SG_OWNER_READY&&o.leases==0);
    NEED(sg_owner_release(&o,&copy)==SG_OWNER_REFUSE);
    NEED(sg_owner_begin_world(&o,b,&next)==SG_OWNER_READY&&next==2);
    NEED(sg_owner_publish(&o,next,b,groups,3,groups[0])==SG_OWNER_READY);
    NEED(sg_owner_acquire(&o,gen,groups[0],register_key,(void *)callback,&ticket)==SG_REGISTRATION_REFUSE);
    NEED(sg_owner_acquire(&o,next,groups[0],register_key,0,&ticket)==SG_REGISTRATION_ORIGINAL&&!ticket.serial);
    NEED(sg_owner_acquire(&o,next,groups[0],register_key,(void *)callback,&ticket)==SG_REGISTRATION_ORIGINAL);
    NEED(ticket.serial==copy.serial&&ticket.generation!=copy.generation);
    NEED(sg_owner_release(&o,&copy)==SG_OWNER_REFUSE&&o.leases==1);
    sg_owner_hold(&o);
    NEED(sg_owner_acquire(&o,next,groups[0],register_key,(void *)callback,&foreign_ticket)==SG_REGISTRATION_REFUSE);
    NEED(sg_owner_begin_world(&o,c,&gen)==SG_OWNER_DRAINING);
    NEED(sg_owner_release(&o,&ticket)==SG_OWNER_READY);
    NEED(sg_owner_begin_world(&o,c,&gen)==SG_OWNER_READY&&gen==3);
    NEED(sg_owner_publish(&o,gen,c,groups,3,groups[0])==SG_OWNER_READY);
    for(i=0;i<SG_OWNER_LEASES;++i)NEED(sg_owner_acquire(&o,gen,groups[0],register_key,(void *)callback,&slots[i])==SG_REGISTRATION_ORIGINAL);
    ticket=sentinel;
    NEED(sg_owner_acquire(&o,gen,groups[0],register_key,(void *)callback,&ticket)==SG_REGISTRATION_REFUSE&&!memcmp(&ticket,&sentinel,sizeof(ticket)));
    NEED(sg_owner_begin_world(&o,a,&next)==SG_OWNER_DRAINING);
    for(i=0;i<SG_OWNER_LEASES;++i)NEED(sg_owner_release(&o,&slots[i])==SG_OWNER_READY);
    NEED(sg_owner_begin_world(&o,a,&next)==SG_OWNER_READY&&next==4);
    NEED(sg_owner_publish(&o,next,a,groups,3,groups[0])==SG_OWNER_READY);
    o.serial=UINT_MAX;
    NEED(sg_owner_acquire(&o,next,groups[0],register_key,(void *)callback,&ticket)==SG_REGISTRATION_REFUSE);
    o.generation=UINT_MAX;
    NEED(sg_owner_begin_world(&o,a,&next)==SG_OWNER_REFUSE&&o.phase==SG_OWNER_HELD);
    NEED(sg_owner_initialize(&off,0,0)==SG_OWNER_READY);
    NEED(sg_owner_acquire(&off,0,0,0,(void *)callback,&ticket)==SG_REGISTRATION_ORIGINAL&&!ticket.serial);
    NEED(sg_owner_initialize(&stress,1,register_key)==SG_OWNER_READY);
    NEED(sg_owner_begin_world(&stress,a,&gen)==SG_OWNER_READY);
    NEED(sg_owner_publish(&stress,gen,a,groups,3,groups[0])==SG_OWNER_READY);
    context.owner=&stress;context.generation=gen;context.ready=0;context.finish=0;
    for(i=0;i<8;++i){threads[i]=CreateThread(0,0,worker,&context,0,0);NEED(threads[i]!=0);}
    NEED(WaitForMultipleObjects(8,threads,TRUE,10000)==WAIT_OBJECT_0);
    for(i=0;i<8;++i){NEED(GetExitCodeThread(threads[i],&code)&&code==0);NEED(CloseHandle(threads[i]));}
    NEED(callbacks==8000&&stress.leases==0);
    context.ready=CreateEventW(0,TRUE,FALSE,0);context.finish=CreateEventW(0,TRUE,FALSE,0);
    NEED(context.ready&&context.finish);held=CreateThread(0,0,held_worker,&context,0,0);NEED(held!=0);
    NEED(WaitForSingleObject(context.ready,5000)==WAIT_OBJECT_0);
    NEED(sg_owner_begin_world(&stress,b,&next)==SG_OWNER_DRAINING);
    NEED(sg_owner_acquire(&stress,gen,groups[0],register_key,(void *)callback,&ticket)==SG_REGISTRATION_REFUSE);
    NEED(SetEvent(context.finish));NEED(WaitForSingleObject(held,5000)==WAIT_OBJECT_0);
    NEED(GetExitCodeThread(held,&code)&&code==0);NEED(callbacks==8001&&stress.leases==0);
    NEED(sg_owner_begin_world(&stress,b,&next)==SG_OWNER_READY&&next==gen+1);
    NEED(CloseHandle(held)&&CloseHandle(context.ready)&&CloseHandle(context.finish));
    DeleteCriticalSection(&o.lock);DeleteCriticalSection(&foreign.lock);DeleteCriticalSection(&off.lock);DeleteCriticalSection(&stress.lock);
    printf("{\"Status\":\"PASS_OWNED_REGISTRATION_MAP_OWNER_DRAIN_AND_CONCURRENT_LEASES_NOT_FM\",\"Checks\":%ld,\"Threads\":8,\"HeldWorkers\":1,\"Callbacks\":%ld,\"ScopedGroupLeasesTested\":true,\"GameStarted\":false,\"HooksInstalled\":false}\n",checks,callbacks);
    return 0;
}
