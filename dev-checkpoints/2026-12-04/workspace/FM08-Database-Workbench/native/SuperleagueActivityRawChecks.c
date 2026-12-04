/* Reuse the reviewed owned relocation fixture; its main is not executed. */
#define main preserved_empty_group_checks_main
#include "SuperleagueEmptyGroupChecks.c"
#undef main
#include "SuperleagueActivity.h"

static sg_registration_owner activity_owner;
static unsigned char host_group[128];
static unsigned char *original_code;
static unsigned activity_reads,activity_writes,activity_calls,lease_missing;

static int read_group(void *context,const void *group,sg_group_creation_state *value)
{
    (void)context;++activity_reads;
    if(group!=group_data)return 0;
    value->count=(int32_t)(signed char)group_data[8];value->active=group_data[0x14];
    value->sole_competition_uid=0;return 1;
}
static int disable_group(void *context,const void *group)
{
    (void)context;++activity_writes;if(group!=group_data)return 0;
    group_data[0x14]=0;return 1;
}
static int original_initializer(void *context,const void *group,void *output,uint32_t *value)
{
    (void)context;++activity_calls;
    if(group!=group_data)return 0;
    if(activity_owner.leases!=1)++lease_missing;
    invoke(original_code,(void *)group,output);*value=result_value;
    return !bad_stack&&!bad_registers&&fs_before==fs_after&&!unexpected;
}

int main(int argc,char **argv)
{
    unsigned char raw[510],*code,world[32]={1};FILE *input;DWORD old_protect;
    const unsigned offsets[]={0x1f,0x3e,0x51,0x61,0x76,0xa1,0xce,0xd5,0x1e5};
    const void *groups[]={host_group,group_data};const char key[]="register";
    sg_activity_policy policy;sg_activity_access access={0,read_group,disable_group,original_initializer,0};
    unsigned i,kind,nation_case,argument_case,active,cases=0;uintptr_t target,output[4]={0};
    uint32_t generation=0,value;
    if(argc!=2)return 2;input=fopen(argv[1],"rb");if(!input)return 2;
    NEED(fread(raw,1,510,input)==510&&fgetc(input)==EOF);fclose(input);NEED(authentic(raw,510));
    code=(unsigned char *)VirtualAlloc(0,510,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);NEED(code!=0);
    memcpy(code,raw,510);
    for(i=0;i<9;++i){
        NEED(code[offsets[i]]==0xe8);
        target=offsets[i]==0x1f?(uintptr_t)owned_construct:
               (offsets[i]==0x76||offsets[i]==0x1e5)?(uintptr_t)owned_destruct:(uintptr_t)owned_unexpected;
        *(uint32_t *)(code+offsets[i]+1)=(uint32_t)(target-(uintptr_t)(code+offsets[i]+5));
    }
    NEED(code[2]==0x68);*(uintptr_t *)(code+3)=(uintptr_t)owned_exception_handler;
    NEED(VirtualProtect(code,510,PAGE_EXECUTE_READ,&old_protect));NEED(FlushInstructionCache(GetCurrentProcess(),code,510));
    original_code=code;continent_data[0]=(uintptr_t)continent_vtable;continent_vtable[4]=(uintptr_t)owned_metadata;
    NEED(sg_owner_initialize(&activity_owner,1,key)==SG_OWNER_READY);
    NEED(sg_owner_begin_world(&activity_owner,world,&generation)==SG_OWNER_READY);
    NEED(sg_owner_publish(&activity_owner,generation,world,groups,2,host_group)==SG_OWNER_READY);
    NEED(sg_activity_bind(&policy,&activity_owner,generation,world,1900000001)==SG_OWNER_READY);
    for(kind=0;kind<=10;++kind)for(nation_case=0;nation_case<(kind==9?3u:1u);++nation_case)
    for(argument_case=0;argument_case<2;++argument_case)for(active=0;active<2;++active){
        memset(group_data,0xa5,sizeof(group_data));memset(nation_data,0,sizeof(nation_data));
        group_data[8]=0;group_data[0x14]=(unsigned char)active;group_data[0x2d]=(unsigned char)kind;
        *(uintptr_t *)(group_data+0xc)=nation_case?(uintptr_t)nation_data:0;
        *(uintptr_t *)(group_data+0x28)=0xdeadbeef;
        *(uintptr_t *)(nation_data+0xc8)=nation_case==2?(uintptr_t)continent_data:0;
        memcpy(before_group,group_data,sizeof(group_data));before_group[0x14]=0;
        constructs=destructs=metadata_calls=unexpected=0;init_this=final_this=metadata_this=0;
        activity_reads=activity_writes=activity_calls=lease_missing=0;value=0;
        NEED(sg_activity_initialize(&policy,group_data,argument_case?output:0,&access,&value)==SG_OWNER_READY);
        NEED(value==0x1234ab01&&activity_reads==2&&activity_writes==1&&activity_calls==1&&!lease_missing);
        NEED(!memcmp(before_group,group_data,sizeof(group_data))&&activity_owner.leases==0&&activity_owner.phase==SG_OWNER_ACTIVE);
        NEED(constructs==1&&destructs==1&&init_this==final_this&&!unexpected);
        NEED(metadata_calls==(nation_case==2?1u:0u));
        NEED(nation_case!=2||metadata_this==(uintptr_t)continent_data);++cases;
    }
    NEED(cases==52);NEED(VirtualFree(code,0,MEM_RELEASE));DeleteCriticalSection(&activity_owner.lock);
    printf("{\"Status\":\"PASS_ACTIVITY_ADAPTER_TO_ORIGINAL_EMPTY_GROUP_RAW_OWNED_X86_NOT_FM\",\"Checks\":%u,\"Cases\":%u,\"OriginalD68CB0Executed\":true,\"NativeStringHelpersExecuted\":false,\"HostCreationTested\":false,\"GameStarted\":false}\n",checks,cases);
    return 0;
}
