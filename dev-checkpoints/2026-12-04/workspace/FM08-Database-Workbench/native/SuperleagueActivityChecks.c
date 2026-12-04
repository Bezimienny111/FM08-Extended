#include "SuperleagueActivity.h"
#include <stdio.h>
#include <string.h>

typedef char require_x86[sizeof(void *)==4?1:-1];
static unsigned checks,cases;
static const char key[]="register";
static unsigned char world[32]={1},next_world[32]={2};
static int host,other,unknown,output_marker;
#define COMP_UID 1900000001u
#define NEED(x) do{if(!(x)){fprintf(stderr,"Failure line%d\n",__LINE__);return 1;}++checks;}while(0)
typedef struct fixture {
    sg_registration_owner owner;
    sg_activity_policy policy;
    sg_group_creation_state h,n;
    unsigned reads,writes,initializers,seeds,mode,violations;
    uint32_t generation,next_generation;
    int drain;
} fixture;

static int read_creation(void *context,const void *group,sg_group_creation_state *value)
{
    fixture *f=(fixture *)context;++f->reads;
    if((f->mode==1&&f->reads==1)||(f->mode==2&&f->reads==2))return 0;
    if(group!=&host&&group!=&other){++f->violations;return 0;}
    *value=group==&host?f->h:f->n;return 1;
}
static int inactive(void *context,const void *group)
{
    fixture *f=(fixture *)context;++f->writes;
    if(group!=&other){++f->violations;return 0;}
    if(f->mode==3)return 0;f->n.active=0;return 1;
}
static int initialize(void *context,const void *group,void *output,uint32_t *value)
{
    fixture *f=(fixture *)context;++f->initializers;
    if(output!=&output_marker){++f->violations;return 0;}
    if(f->mode==4)return 0;
    if(f->mode==6)RaiseException(0xe0420001,0,0,0);
    if(f->mode==10)f->drain=sg_owner_begin_world(&f->owner,next_world,&f->next_generation);
    if(group==&host){f->h.count=1;f->h.sole_competition_uid=COMP_UID;}
    else if(group!=&other||f->n.active){++f->violations;return 0;}
    if(f->mode==7)f->h.sole_competition_uid=COMP_UID+1;
    if(f->mode==8)f->h.count=2;
    if(f->mode==9)f->n.active=1;
    *value=f->mode==5?0x1234ab00:0x1234ab01;return 1;
}
static int seed(void *context,void *native_owner,const void *group)
{
    fixture *f=(fixture *)context;++f->seeds;
    if(native_owner!=f||group!=&host){++f->violations;return 0;}
    if(f->mode==6)RaiseException(0xe0420001,0,0,0);
    return f->mode!=4;
}
static sg_activity_access access_for(fixture *f)
{
    sg_activity_access a={f,read_creation,inactive,initialize,seed};return a;
}
static int start(fixture *f,unsigned enabled)
{
    const void *groups[]={&host,&other};
    memset(f,0,sizeof(*f));f->h.active=f->n.active=1;
    if(sg_owner_initialize(&f->owner,enabled,enabled?key:0)!=SG_OWNER_READY)return 0;
    if(sg_owner_begin_world(&f->owner,world,&f->generation)!=SG_OWNER_READY)return 0;
    if(enabled&&sg_owner_publish(&f->owner,f->generation,world,groups,2,&host)!=SG_OWNER_READY)return 0;
    return sg_activity_bind(&f->policy,&f->owner,f->generation,world,COMP_UID)==SG_OWNER_READY;
}
static int creation_failures(void)
{
    unsigned mode;fixture f;sg_activity_access a;uint32_t result;int status;
    for(mode=1;mode<=9;++mode){
        NEED(start(&f,1));a=access_for(&f);f.mode=mode;result=0xdeadbeef;
        if(mode==6){
            unsigned caught=0;
            __try {sg_activity_initialize(&f.policy,&host,&output_marker,&a,&result);}
            __except(GetExceptionCode()==0xe0420001?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){caught=1;}
            NEED(caught);
        }else{
            status=sg_activity_initialize(&f.policy,(mode==3||mode==9)?&other:&host,&output_marker,&a,&result);
            NEED(status==SG_OWNER_REFUSE);
        }
        NEED(result==0xdeadbeef&&f.owner.phase==SG_OWNER_HELD&&f.owner.leases==0&&!f.violations);
        if(mode==1)NEED(!f.initializers&&!f.writes);
        if(mode==3)NEED(f.writes==1&&!f.initializers);
        DeleteCriticalSection(&f.owner.lock);++cases;
    }
    return 0;
}
int main(void)
{
    fixture f;sg_activity_access a;sg_activity_policy sentinel,policy;uint32_t result;unsigned which,enabled;
    sg_registration_ticket held;const void *groups[]={&host,&other};
    NEED(creation_failures()==0);
    for(which=0;which<3;++which){
        NEED(start(&f,1));a=access_for(&f);result=0;
        if(which==2)f.n.active=0;
        NEED(sg_activity_initialize(&f.policy,which?&other:&host,&output_marker,&a,&result)==SG_OWNER_READY);
        NEED(result==0x1234ab01&&f.owner.leases==0&&f.owner.phase==SG_OWNER_ACTIVE&&!f.violations);
        NEED(f.initializers==1&&f.reads==2&&f.writes==(which?1u:0u));
        NEED(which?(f.n.count==0&&!f.n.active):(f.h.count==1&&f.h.sole_competition_uid==COMP_UID));
        DeleteCriticalSection(&f.owner.lock);++cases;
    }
    NEED(start(&f,1));a=access_for(&f);result=0xdeadbeef;f.h.count=1;
    NEED(sg_activity_initialize(&f.policy,&host,&output_marker,&a,&result)==SG_OWNER_REFUSE);
    NEED(!f.writes&&!f.initializers&&result==0xdeadbeef&&f.owner.leases==0);DeleteCriticalSection(&f.owner.lock);++cases;
    NEED(start(&f,1));a=access_for(&f);f.h.active=0;
    NEED(sg_activity_initialize(&f.policy,&host,&output_marker,&a,&result)==SG_OWNER_REFUSE&&!f.initializers);
    DeleteCriticalSection(&f.owner.lock);++cases;
    NEED(start(&f,1));a=access_for(&f);f.n.count=-1;
    NEED(sg_activity_initialize(&f.policy,&other,&output_marker,&a,&result)==SG_OWNER_REFUSE&&!f.writes&&!f.initializers);
    DeleteCriticalSection(&f.owner.lock);++cases;
    for(which=0;which<2;++which){
        NEED(start(&f,1));a=access_for(&f);
        NEED(sg_activity_seed(&f.policy,&f,which?&other:&host,&a)==SG_OWNER_READY);
        NEED(!f.seeds&&!f.reads&&!f.writes&&f.owner.leases==0&&f.owner.phase==SG_OWNER_ACTIVE);
        DeleteCriticalSection(&f.owner.lock);++cases;
    }
    NEED(start(&f,1));a=access_for(&f);
    NEED(sg_activity_seed(&f.policy,&f,&unknown,&a)==SG_OWNER_REFUSE&&f.owner.phase==SG_OWNER_HELD&&!f.seeds);
    DeleteCriticalSection(&f.owner.lock);++cases;
    NEED(start(&f,1));a=access_for(&f);memset(&sentinel,0x55,sizeof(sentinel));policy=sentinel;
    NEED(sg_activity_bind(&policy,&f.owner,f.generation,next_world,COMP_UID)==SG_OWNER_REFUSE&&!memcmp(&policy,&sentinel,sizeof(policy)));
    NEED(sg_activity_bind(&policy,&f.owner,f.generation,world,0)==SG_OWNER_REFUSE);
    NEED(sg_activity_bind(&policy,&f.owner,f.generation,world,0x80000000)==SG_OWNER_REFUSE);
    NEED(sg_activity_bind(&policy,&f.owner,f.generation+1,world,COMP_UID)==SG_OWNER_REFUSE);
    DeleteCriticalSection(&f.owner.lock);++cases;
    NEED(start(&f,1));a=access_for(&f);f.mode=10;f.next_generation=777;
    NEED(sg_owner_enter_group(&f.owner,f.generation,&other,&held)==SG_GROUP_OTHER);
    NEED(sg_activity_initialize(&f.policy,&host,&output_marker,&a,&result)==SG_OWNER_READY);
    NEED(f.drain==SG_OWNER_DRAINING&&f.next_generation==777&&f.owner.leases==1);
    NEED(sg_owner_begin_world(&f.owner,next_world,&f.next_generation)==SG_OWNER_DRAINING);
    NEED(sg_owner_release(&f.owner,&held)==SG_OWNER_READY);
    NEED(sg_owner_begin_world(&f.owner,next_world,&f.next_generation)==SG_OWNER_READY);
    NEED(sg_owner_publish(&f.owner,f.next_generation,next_world,groups,2,&host)==SG_OWNER_READY);
    NEED(sg_activity_seed(&f.policy,&f,&host,&a)==SG_OWNER_REFUSE&&!f.seeds);
    DeleteCriticalSection(&f.owner.lock);++cases;
    for(enabled=0;enabled<2;++enabled){
        NEED(start(&f,0));a=access_for(&f);f.mode=enabled?5:0;f.h.count=99;f.h.active=7;result=0;
        NEED(sg_activity_initialize(&f.policy,&host,&output_marker,&a,&result)==SG_OWNER_READY);
        NEED(result==(enabled?0x1234ab00u:0x1234ab01u)&&!f.reads&&!f.writes&&f.owner.phase==SG_OWNER_OFF);
        NEED(sg_activity_seed(&f.policy,&f,&host,&a)==SG_OWNER_READY&&f.seeds==1&&f.owner.leases==0);
        DeleteCriticalSection(&f.owner.lock);++cases;
    }
    NEED(start(&f,0));a=access_for(&f);f.mode=6;
    __try {sg_activity_seed(&f.policy,&f,&host,&a);}
    __except(GetExceptionCode()==0xe0420001?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){++cases;}
    NEED(f.owner.phase==SG_OWNER_OFF&&f.owner.leases==0&&f.seeds==1);DeleteCriticalSection(&f.owner.lock);
    printf("{\"Status\":\"PASS_OWNED_CREATION_AND_SEEDING_ACTIVITY_ADAPTER_NOT_FM\",\"Checks\":%u,\"Cases\":%u,\"SoftwareExceptionPropagated\":true,\"NativeRawExecuted\":false,\"GameStarted\":false,\"HooksInstalled\":false}\n",checks,cases);
    return 0;
}
