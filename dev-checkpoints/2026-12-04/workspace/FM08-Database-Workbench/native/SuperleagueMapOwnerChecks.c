/* Captured numeric group values are TEST DATA ONLY. Never dereference them. */
#include "SuperleagueRegistrationOwner.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

typedef char sg_bridge_x86_only[sizeof(void *)==4?1:-1];
typedef struct input_row { uint32_t pointer,kind,nation; } input_row;
static unsigned checks,callbacks;
static const char key[]="register";
#define NEED(x) do{if(!(x)){fprintf(stderr,"Failure line%d\n",__LINE__);return 1;}++checks;}while(0)
static void callback(void){++callbacks;}

int main(int argc,char **argv)
{
    FILE *f;char magic[8];unsigned char world[32],next_world[32];
    uint32_t count,observed_epoch,i,j,h,shared=0,countries=0;unsigned nonzero=0;
    input_row rows[SG_OWNER_GROUPS];const void *groups[SG_OWNER_GROUPS];
    if(argc!=2)return 2;
    f=fopen(argv[1],"rb");if(!f)return 2;
    NEED(fread(magic,1,8,f)==8&&!memcmp(magic,"SGMTEST1",8));
    NEED(fread(&count,4,1,f)==1&&count>0&&count<=SG_OWNER_GROUPS);
    NEED(fread(&observed_epoch,4,1,f)==1&&observed_epoch>0);
    NEED(fread(world,1,32,f)==32);
    for(i=0;i<32;++i)nonzero|=world[i];NEED(nonzero);
    NEED(fread(rows,sizeof(rows[0]),count,f)==count&&fgetc(f)==EOF);fclose(f);
    for(i=0;i<count;++i){
        NEED(rows[i].pointer>=0x10000&&rows[i].kind<=10);
        for(j=0;j<i;++j)NEED(rows[i].pointer!=rows[j].pointer);
        if(rows[i].kind==9){
            NEED(rows[i].nation>0&&rows[i].nation<=INT_MAX);++countries;
            for(j=0;j<i;++j)NEED(rows[j].kind!=9||rows[i].nation!=rows[j].nation);
        }else{
            NEED(rows[i].nation==0&&!(shared&(1u<<rows[i].kind)));shared|=1u<<rows[i].kind;
        }
        groups[i]=(const void *)(uintptr_t)rows[i].pointer;
    }
    NEED((shared&0x1ff)==0x1ff&&countries>0);
    memcpy(next_world,world,32);next_world[0]^=0x80;
    for(h=0;h<count;++h){
        sg_registration_owner o={0};uint32_t generation=0,new_generation=0;sg_registration_ticket ticket,old;
        if(rows[h].kind!=9)continue;
        NEED(sg_owner_initialize(&o,1,key)==SG_OWNER_READY);
        NEED(sg_owner_begin_world(&o,world,&generation)==SG_OWNER_READY&&generation==1);
        NEED(sg_owner_publish(&o,generation,world,groups,count,groups[h])==SG_OWNER_READY);
        for(i=0;i<count;++i){
            int result=sg_owner_acquire(&o,generation,groups[i],key,(void *)callback,&ticket);
            if(i==h){
                NEED(result==SG_REGISTRATION_ORIGINAL&&ticket.callback==(void *)callback&&ticket.serial);
                ((void (*)(void))ticket.callback)();NEED(sg_owner_release(&o,&ticket)==SG_OWNER_READY);
            }else NEED(result==SG_REGISTRATION_SUPPRESSED&&!ticket.callback&&!ticket.serial);
            NEED(sg_owner_enter_group(&o,generation,groups[i],&ticket)==(i==h?SG_GROUP_HOST:SG_GROUP_OTHER));
            NEED(ticket.owner==&o&&ticket.serial&&!ticket.callback);
            NEED(sg_owner_release(&o,&ticket)==SG_OWNER_READY);
        }
        NEED(sg_owner_acquire(&o,generation,(const void *)1,key,(void *)callback,&ticket)==SG_REGISTRATION_REFUSE);
        NEED(sg_owner_acquire(&o,generation,groups[h],key,(void *)callback,&old)==SG_REGISTRATION_ORIGINAL);
        NEED(sg_owner_begin_world(&o,next_world,&new_generation)==SG_OWNER_DRAINING);
        NEED(sg_owner_acquire(&o,generation,groups[h],key,(void *)callback,&ticket)==SG_REGISTRATION_REFUSE);
        ((void (*)(void))old.callback)();NEED(sg_owner_release(&o,&old)==SG_OWNER_READY);
        NEED(sg_owner_begin_world(&o,next_world,&new_generation)==SG_OWNER_READY&&new_generation==generation+1);
        NEED(sg_owner_publish(&o,new_generation,next_world,groups,count,groups[h])==SG_OWNER_READY);
        NEED(sg_owner_acquire(&o,generation,groups[h],key,(void *)callback,&ticket)==SG_REGISTRATION_REFUSE);
        NEED(sg_owner_acquire(&o,new_generation,groups[h],key,(void *)callback,&ticket)==SG_REGISTRATION_ORIGINAL);
        NEED(sg_owner_release(&o,&old)==SG_OWNER_REFUSE&&o.leases==1);
        ((void (*)(void))ticket.callback)();NEED(sg_owner_release(&o,&ticket)==SG_OWNER_READY);
        DeleteCriticalSection(&o.lock);
    }
    NEED(callbacks==countries*3);
    printf("{\"Status\":\"PASS_CAPTURED_GROUP_VALUES_TO_OWNED_REGISTRATION_OWNER_NOT_FM\",\"Checks\":%u,\"Groups\":%u,\"CandidateHostCountries\":%u,\"ObservedNativeEpoch\":%u,\"InitialOwnedGeneration\":1,\"Callbacks\":%u,\"ScopedGroupLeases\":%u,\"CapturedPointersDereferenced\":false,\"GameStarted\":false,\"HooksInstalled\":false}\n",checks,count,countries,observed_epoch,callbacks,count*countries);
    return 0;
}
