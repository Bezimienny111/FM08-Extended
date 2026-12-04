#define RANKINFO_GATE_MAIN retained_gate_main
#include "RankInfoGateChecks.c"
#undef RANKINFO_GATE_MAIN
#include "ReputationRankInfoNative.h"

/* Link the production adapter with explicit non-FM native bindings. */
fm08_uefa_private_modern_load_state fm08_uefa_private_modern_load_control;
static int selected_world=2;static unsigned int native_token;static unsigned native_lookups,native_holds;
int __cdecl fm08_uefa_private_world_mode(void){return selected_world;}
static void *__fastcall current_lookup(void *db,void *unused,int id)
{(void)unused;check(db==(void *)0x1234&&id==uid());++native_lookups;return hosts[1];}
static fm08_reputation_rankinfo_control_state count_control;
static void __cdecl native_query_hold(int reason,int kind)
{check(reason==-241&&kind==0);++native_holds;RaiseException(0xE2345678,0,0,NULL);}
static int native_query(const void *self,int *raised,short *count)
{
    unsigned char row[16];signed char maximum=-7;int result=-99;*raised=0;
    __try{result=fm08_reputation_rankinfo_dispatch(self,NULL,10,row,&maximum);if(result)*count=*(short *)row;}
    __except(GetExceptionCode()==0xE2345678?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){*raised=1;}
    return result;
}
int main(int argc,char **argv)
{
    fm08_reputation_rankinfo_native_context context={0};fm08_reputation_rankinfo_dispatch_api a={0};
    fm08_reputation_rankinfo_gate_frame f={0};fm08_reputation_rankinfo_lease pin={0};
    const unsigned char *root_slot;fm08_uefa_private_modern_load_state *load=&fm08_uefa_private_modern_load_control;
    char *args[3];int raised;short count=-1;unsigned before;
    if(argc!=2)return 2;args[0]=argv[0];args[1]=argv[1];args[2]="7";if(retained_gate_main(3,args))return 3;
    gate_frame.mode=1;cup=1;reset();*(unsigned short *)(hosts[0]+0xD8)=2008;*(unsigned short *)(hosts[1]+0xD8)=2009;
    *(void **)(root+0x3514)=hosts[0];root_slot=root;native_token=gate_frame.token;
    count_control.abi=1;count_control.bytes=sizeof count_control;count_control.phase=2;count_control.result=1;
    count_control.epoch=7;count_control.token=native_token;count_control.serial=1;count_control.decision=1;
    count_control.years=3;count_control.first=2007;count_control.last=2009;
    load->abi=5;load->bytes=sizeof *load;
    context.owner=gate_owner;context.control=&count_control;context.load=load;context.token=&native_token;
    context.root=&root_slot;context.database=(void *)0x1234;context.lookup=current_lookup;context.world_mode=fm08_uefa_private_world_mode;
    a.abi=1;a.context=&context;a.owner=gate_owner;a.competition_vtable=host_vtable;a.frame=fm08_reputation_rankinfo_native_frame;
    a.snapshot=fm08_reputation_rankinfo_native_snapshot;a.original=original;a.hold=native_query_hold;
    check(fm08_reputation_rankinfo_dispatch_configure(&a)==1);
    check(fm08_reputation_rankinfo_native_frame(&context,&f)==1&&f.mode==1&&f.epoch==7&&f.token==native_token);
    check(native_query(hosts[0],&raised,&count)==1&&!raised&&count==8);
    check(native_query(hosts[1],&raised,&count)==1&&!raised&&count==5);
    before=native_lookups;context.root=(const unsigned char *const *)1;count_control.writing=1;
    check(native_query((void *)1,&raised,&count)==-99&&raised&&native_lookups==before);
    count_control.writing=0;++count_control.token;
    check(native_query((void *)1,&raised,&count)==-99&&raised&&native_lookups==before);--count_control.token;
    /* A resolver's own root-read fault refuses and releases the real lease. */
    check(native_query(hosts[1],&raised,&count)==-99&&raised&&native_lookups==before+1);
    check(fm08_reputation_rankinfo_owner_enter(gate_owner,&pin)==1&&fm08_reputation_rankinfo_owner_release(gate_owner,pin.lease)==1);
    context.root=&root_slot;
    check(fm08_reputation_rankinfo_owner_begin_world(gate_owner,8)==1);
    count_control.phase=0;count_control.result=0;count_control.epoch=8;count_control.token=0;count_control.generation=1;
    count_control.kind=0;count_control.thread=GetCurrentThreadId();count_control.years=count_control.first=count_control.last=0;
    load->active=1;load->phase=4;load->generation=1;load->epoch=8;load->thread=GetCurrentThreadId();
    check(fm08_reputation_rankinfo_native_frame(&context,&f)==1&&f.mode==2&&f.epoch==8);
    before=native_lookups;check(native_query((void *)1,&raised,&count)==-99&&raised&&native_lookups==before);
    ++load->generation;check(fm08_reputation_rankinfo_native_frame(&context,&f)==-1);--load->generation;
    ++count_control.thread;check(fm08_reputation_rankinfo_native_frame(&context,&f)==-1);--count_control.thread;
    count_control.phase=1;count_control.kind=1;count_control.token=native_token;
    check(fm08_reputation_rankinfo_native_frame(&context,&f)==1&&f.mode==2);
    ((unsigned int *)book)[3]=8;
    check(fm08_reputation_rankinfo_book_publish(gate_owner,8,native_token,book,book_bytes)==1);
    count_control.phase=2;count_control.result=1;count_control.years=3;count_control.first=2007;count_control.last=2009;
    /* Published metadata is readable during phase7 before native load release. */
    load->phase=7;check(native_query(hosts[1],&raised,&count)==1&&!raised&&count==5);
    load->active=0;
    check(fm08_reputation_rankinfo_owner_begin_annual(gate_owner,8,native_token)==1);
    count_control.phase=1;count_control.result=0;count_control.kind=3;count_control.generation=2;
    check(fm08_reputation_rankinfo_native_frame(&context,&f)==1&&f.mode==3);
    before=native_lookups;check(native_query((void *)1,&raised,&count)==-99&&raised&&native_lookups==before);
    count_control.kind=2;check(fm08_reputation_rankinfo_native_frame(&context,&f)==-1);count_control.kind=3;
    check(fm08_reputation_rankinfo_book_publish(gate_owner,8,native_token,book,book_bytes)==1);
    check(fm08_reputation_rankinfo_owner_begin_world(gate_owner,9)==1&&fm08_reputation_rankinfo_owner_finish_classic(gate_owner,9)==1);
    count_control.phase=3;count_control.result=1;count_control.kind=0;count_control.epoch=9;
    load->phase=6;load->result=1;load->generation=2;load->epoch=9;
    check(fm08_reputation_rankinfo_native_frame(&context,&f)==1&&f.mode==0);
    check(native_query(hosts[1],&raised,&count)==1&&!raised&&count==6);
    load->has_companion=1;check(fm08_reputation_rankinfo_native_frame(&context,&f)==-1);
    printf("{\"Status\":\"%s\",\"Checks\":%u,\"Lookups\":%u,\"Holds\":%u,\"Failures\":%u}\n",
        failures?"FAIL":"PASS_PRODUCTION_FRAME_AND_CANONICAL_RESOLVER_WITH_OWNED_NATIVE_BINDINGS_NOT_INSTALLED",checks,native_lookups,native_holds,failures);
    return failures?1:0;
}
