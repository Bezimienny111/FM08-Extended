#include "SuperleagueRegistration.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int host,other,unknown,checks,callbacks,lookups,last_status;
static const char key[]="_register_teams_for_comps",another[]="_setup_comps";
static const void *groups[2];static sg_registration_policy policy;
static uint32_t generation=9;static void *native_callback;
static const void *resolver_group,*resolver_key;
static volatile unsigned g_result,g_bad_stack,g_bad_registers;
#define NEED(x) do{if(!(x)){fprintf(stderr,"Failure line%d\n",__LINE__);return 1;}++checks;}while(0)
static unsigned __cdecl callback0(void){++callbacks;return 77;}
static unsigned __cdecl callback1(unsigned a){++callbacks;return a^0x1234;}
static unsigned __cdecl callback3(unsigned a,unsigned b,unsigned c){++callbacks;return a+3*b+7*c;}

/* Same entry/cleanup as original D63120: ECX=this,one stack suffix,ret4.
   The actual original resolver is NOT run against these fabricated groups. */
static void *__fastcall resolve_bridge(const void *group,void *unused,const void *suffix)
{
    void *selected=(void *)0x76543210;(void)unused;
    ++lookups;resolver_group=group;resolver_key=suffix;
    last_status=sg_registration_filter(&policy,generation,group,suffix,native_callback,&selected);
    return last_status==SG_REGISTRATION_REFUSE?0:selected;
}

__declspec(naked) static unsigned __cdecl invoke(void *code,const void *group,unsigned arity,unsigned a,unsigned b,unsigned c)
{
    __asm {
        push ebp
        mov ebp,esp
        push ebx
        push esi
        push edi
        mov ebx,0x13572468
        mov esi,0x24681357
        mov edi,0x35792468
        mov g_bad_registers,0
        mov eax,arity
        cmp eax,3
        jne one_arg
        push c
        push b
    one_arg:
        cmp eax,0
        je do_call
        push a
    do_call:
        mov ecx,group
        mov edx,0x45678912
        call code
        mov g_result,eax
        cmp ebx,0x13572468
        jne bad_registers
        cmp esi,0x24681357
        jne bad_registers
        cmp edi,0x35792468
        je cleanup
    bad_registers:
        mov g_bad_registers,1
    cleanup:
        mov edx,arity
        shl edx,2
        add esp,edx
        lea eax,[ebp-12]
        cmp esp,eax
        setne al
        movzx eax,al
        mov g_bad_stack,eax
        pop edi
        pop esi
        pop ebx
        mov esp,ebp
        pop ebp
        mov eax,g_result
        ret
    }
}

/* Reproduce only the raw caller's ESP-relative locals,not its fabricated native object. */
__declspec(naked) static unsigned __cdecl invoke_gate(void *code,const void *group,unsigned flag)
{
    __asm {
        push ebp
        mov ebp,esp
        sub esp,0x34
        mov eax,group
        mov [esp+0x0c],eax
        mov eax,flag
        mov [esp+0x2c],eax
        call code
        lea edx,[ebp-0x34]
        cmp esp,edx
        setne dl
        movzx edx,dl
        mov g_bad_stack,edx
        mov esp,ebp
        pop ebp
        ret
    }
}

int main(int argc,char **argv)
{
    unsigned char bytes[17],edge[17],*code,*gate;FILE *f;unsigned i,arity,value,expected;void *selected;
    const unsigned counts[]={0,1,3};const void *subjects[]={&host,&other,&unknown};
    const unsigned flags[]={0,1,255};
    void *functions[]={(void *)callback0,(void *)callback1,(void *)callback3};
    if(argc!=3||sizeof(void *)!=4)return 2;
    f=fopen(argv[1],"rb");if(!f)return 2;
    NEED(fread(bytes,1,17,f)==17);NEED(fgetc(f)==EOF);fclose(f);
    NEED(!memcmp(bytes,"\x68\xc8\x4b\x5f\x01\xe8\x96\xee\xff\xff\x85\xc0\x74\x02\xff\xe0\xc3",17));
    code=(unsigned char *)VirtualAlloc(0,17,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);NEED(code!=0);
    memcpy(code,bytes,17);
    /* Relocate only the native suffix literal and CALL destination inside OUR test process. */
    *(uint32_t *)(code+1)=(uint32_t)key;
    *(uint32_t *)(code+6)=(uint32_t)resolve_bridge-((uint32_t)code+10);
    NEED(FlushInstructionCache(GetCurrentProcess(),code,17));
    f=fopen(argv[2],"rb");if(!f)return 2;
    NEED(fread(edge,1,17,f)==17);NEED(fgetc(f)==EOF);fclose(f);
    NEED(!memcmp(edge,"\x8a\x44\x24\x30\x84\xc0\x75\x09\x8b\x4c\x24\x10\xe8\x92\x2a\xfc\xff",17));
    gate=(unsigned char *)VirtualAlloc(0,18,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);NEED(gate!=0);
    memcpy(gate,edge,17);gate[17]=0xc3;
    *(uint32_t *)(gate+13)=(uint32_t)code-((uint32_t)gate+17);
    NEED(FlushInstructionCache(GetCurrentProcess(),gate,18));
    groups[0]=&host;groups[1]=&other;
    memset(&policy,0,sizeof policy);policy.schema=1;policy.enabled=1;policy.generation=9;policy.count=2;
    policy.registration_key=key;policy.host_rule_group=&host;policy.groups=groups;
    for(i=0;i<3;++i)for(arity=0;arity<3;++arity){
        callbacks=lookups=0;native_callback=(void *)callback0;last_status=99;
        value=invoke_gate(gate,subjects[i],flags[arity]);
        NEED(!g_bad_stack);NEED(lookups==(arity==0));NEED(callbacks==(arity==0&&i==0));
        if(arity==0){NEED(value==(i==0?77u:0u));NEED(last_status==(i==0?SG_REGISTRATION_ORIGINAL:i==1?SG_REGISTRATION_SUPPRESSED:SG_REGISTRATION_REFUSE));}
        else NEED(last_status==99);
    }
    for(i=0;i<3;++i)for(arity=0;arity<3;++arity){
        callbacks=lookups=0;native_callback=functions[arity];
        value=invoke(code,subjects[i],counts[arity],11,13,17);
        expected=i==0?(arity==0?77:arity==1?(11^0x1234):(11+3*13+7*17)):0;
        NEED(value==expected);NEED(!g_bad_stack&&!g_bad_registers);NEED(lookups==1);
        NEED(resolver_group==subjects[i]&&resolver_key==key);
        NEED(callbacks==(i==0));NEED(last_status==(i==0?SG_REGISTRATION_ORIGINAL:i==1?SG_REGISTRATION_SUPPRESSED:SG_REGISTRATION_REFUSE));
    }
    for(arity=0;arity<3;++arity){
        policy.enabled=0;callbacks=lookups=0;native_callback=functions[arity];
        value=invoke(code,&unknown,counts[arity],11,13,17);
        expected=arity==0?77:arity==1?(11^0x1234):(11+3*13+7*17);
        NEED(value==expected);
        NEED(callbacks==1&&lookups==1&&!g_bad_stack&&!g_bad_registers&&last_status==SG_REGISTRATION_ORIGINAL);
    }
    policy.enabled=1;native_callback=0;callbacks=0;
    NEED(invoke(code,&host,3,11,13,17)==0&&callbacks==0&&last_status==SG_REGISTRATION_ORIGINAL&&!g_bad_stack);
    selected=(void *)7;NEED(sg_registration_filter(&policy,generation,&unknown,another,(void *)42,&selected)==SG_REGISTRATION_ORIGINAL&&selected==(void *)42);
    for(i=0;i<9;++i){
        sg_registration_policy bad=policy;selected=(void *)7;
        if(i==0)bad.generation=8;if(i==1)bad.count=513;if(i==2)bad.groups=0;
        if(i==3)bad.host_rule_group=&unknown;if(i==4)groups[1]=groups[0];
        if(i==5)bad.count=0;if(i==6)groups[1]=0;if(i==7)bad.schema=2;if(i==8)bad.enabled=2;
        NEED(sg_registration_filter(&bad,generation,&host,key,(void *)42,&selected)==SG_REGISTRATION_REFUSE&&selected==(void *)7);
        groups[1]=&other;
    }
    selected=(void *)7;NEED(sg_registration_filter(&policy,0,&host,key,(void *)42,&selected)==SG_REGISTRATION_REFUSE&&selected==(void *)7);
    NEED(sg_registration_filter(&policy,generation,&host,key,(void *)42,0)==SG_REGISTRATION_REFUSE);
    NEED(sg_registration_filter(0,generation,&host,key,(void *)42,&selected)==SG_REGISTRATION_REFUSE);
    selected=(void *)7;
    NEED(sg_registration_filter(&policy,generation,0,key,(void *)42,&selected)==SG_REGISTRATION_REFUSE&&selected==(void *)7);
    {
        int storage[512];const void *many[512];sg_registration_policy large=policy;unsigned n;
        for(n=0;n<512;++n)many[n]=&storage[n];
        large.groups=many;large.count=512;large.host_rule_group=many[0];selected=(void *)7;
        NEED(sg_registration_filter(&large,generation,many[0],key,(void *)42,&selected)==SG_REGISTRATION_ORIGINAL&&selected==(void *)42);
        NEED(sg_registration_filter(&large,generation,many[511],key,(void *)42,&selected)==SG_REGISTRATION_SUPPRESSED&&selected==0);
        selected=(void *)7;
        NEED(sg_registration_filter(&large,generation,&unknown,key,(void *)42,&selected)==SG_REGISTRATION_REFUSE&&selected==(void *)7);
    }
    {
        sg_registration_policy bad=policy;bad.registration_key=0;selected=(void *)7;
        NEED(sg_registration_filter(&bad,generation,&host,key,(void *)42,&selected)==SG_REGISTRATION_REFUSE&&selected==(void *)7);
        bad=policy;bad.host_rule_group=0;
        NEED(sg_registration_filter(&bad,generation,&host,key,(void *)42,&selected)==SG_REGISTRATION_REFUSE&&selected==(void *)7);
    }
    printf("{\"Status\":\"PASS_RAW17_X86_REGISTER_DISPATCH_AND_OWNED_POLICY_NOT_FM\",\"Checks\":%d,\"OriginalDispatcherBytes\":17,\"OriginalCallerBytes\":17,\"RelocatedOperands\":3,\"AppendedOwnedReturnBytes\":1,\"CallerFlagValuesTested\":[0,1,255],\"GameStarted\":false,\"NativeGroupIdentityVerified\":false,\"SuppressionInstalled\":false}\n",checks);
    return 0;
}
