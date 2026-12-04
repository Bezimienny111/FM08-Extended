#include "Fm08UefaPrivateInstall.h"
#include "Fm08UefaPrivateModernOwner.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned char byte;
typedef const void *(__cdecl *resolve_fn)(const void *,const void *,const fm08_uefa_private_stage_fallback_api *);
typedef unsigned int (__cdecl *guard_fn)(byte *,unsigned int,const void *,const void *);
typedef int (__cdecl *scope_fn)(const fm08_uefa_private_world_load_state *,const fm08_uefa_runtime_status *,
    const void *,const void *,unsigned int);
typedef int (__cdecl *modern_scope_fn)(const fm08_uefa_private_modern_load_state *,const fm08_uefa_runtime_status *,
    const void *,const void *,unsigned int);
static unsigned int checks;static int selected,change_after;static volatile LONG selection_calls;
#define CHECK(v,n) do{++checks;if(!(v)){printf("FAIL %s line%d\n",n,__LINE__);return 1;}}while(0)
static byte comp[0x240],stages[13][0x80];static void *items[13];
static int __cdecl selection(void *context,const void *raw){LONG n;(void)context;n=InterlockedIncrement(&selection_calls);
    return raw==comp&&(!change_after||n<=change_after)?selected:0;}
static fm08_uefa_private_stage_fallback_api api={1,NULL,selection,(void *)0x015F6D4C,(void *)0x015F6A08,(void *)0x015F6914};
static void put(byte *p,unsigned int v){memcpy(p,&v,4);}
static void prepare(void){int i;memset(comp,0,sizeof comp);memset(stages,0,sizeof stages);memset(items,0,sizeof items);
    put(comp,0x015F6D4C);put(comp+0xCC,0x015F6A08);put(comp+0xD0,(unsigned int)items);comp[0xD4]=11;selected=1;change_after=0;selection_calls=0;
    for(i=0;i<13;++i){put(stages[i],0x015F6914);stages[i][0x18]=(byte)i;put(stages[i]+0x30,(unsigned int)comp);}
    items[6]=stages[6];items[10]=stages[10];}
static int policy(resolve_fn resolve)
{
    int i;byte before[0x240];fm08_uefa_private_stage_fallback_api bad;
    prepare();memcpy(before,comp,sizeof before);
    CHECK(resolve(comp,NULL,&api)==stages[6],"observed sparse6/10 selects existing qualifying6");
    CHECK(!memcmp(comp,before,sizeof before),"no receiver writes");
    for(i=6;i<13;++i){prepare();memset(items,0,sizeof items);items[i]=stages[i];comp[0xD4]=(byte)(i+1);
        CHECK(resolve(comp,NULL,&api)==stages[i],"each sparse qualifying index6..12");}
    prepare();CHECK(resolve(comp,stages[0],NULL)==stages[0],"every nonnull native result preserved without callbacks");
    selected=0;CHECK(resolve(comp,NULL,&api)==NULL,"classic or unrelated NULL unchanged");
    selected=-1;CHECK(resolve(comp,NULL,&api)==NULL,"invalid selection cannot authorize fallback");
    prepare();bad=api;bad.abi=2;CHECK(!resolve(comp,NULL,&bad),"unknown API refused");
    CHECK(!resolve(NULL,NULL,&api),"null receiver refused");
    prepare();put(comp,0);CHECK(!resolve(comp,NULL,&api),"foreign receiver type refused");
    prepare();put(comp+0xCC,0);CHECK(!resolve(comp,NULL,&api),"foreign list type refused");
    prepare();put(comp+0xD0,0);CHECK(!resolve(comp,NULL,&api),"missing items refused");
    prepare();comp[0xD4]=14;CHECK(!resolve(comp,NULL,&api),"oversized list refused");
    prepare();comp[0xD4]=0;CHECK(!resolve(comp,NULL,&api),"empty list refused");
    prepare();items[0]=stages[0];CHECK(!resolve(comp,NULL,&api),"contradictory native NULL with live stage0 refused");
    prepare();memset(items,0,sizeof items);CHECK(!resolve(comp,NULL,&api),"no placeholder or invented stage");
    prepare();put(stages[6],0);CHECK(!resolve(comp,NULL,&api),"invalid earliest stage type refuses instead of skipping ahead");
    prepare();stages[6][0x18]=7;CHECK(!resolve(comp,NULL,&api),"stage identity mismatch refused");
    prepare();put(stages[6]+0x30,0);CHECK(!resolve(comp,NULL,&api),"wrong parent refused");
    prepare();items[6]=(void *)1;CHECK(!resolve(comp,NULL,&api),"unreadable stage safely refused");
    prepare();change_after=1;CHECK(!resolve(comp,NULL,&api),"selection lost during read refuses instead of returning a stale stage");
    return 0;
}
static resolve_fn parallel_resolve;static volatile LONG parallel_errors;
static DWORD WINAPI parallel_read(void *unused)
{int i;(void)unused;for(i=0;i<128;++i)if(parallel_resolve(comp,NULL,&api)!=stages[6])InterlockedIncrement(&parallel_errors);return 0;}
static int workers(resolve_fn resolve)
{
    HANDLE threads[8];int i;byte old_comp[sizeof comp],old_stages[sizeof stages];void *old_items[13];
    prepare();parallel_resolve=resolve;parallel_errors=0;memcpy(old_comp,comp,sizeof comp);
    memcpy(old_stages,stages,sizeof stages);memcpy(old_items,items,sizeof items);
    for(i=0;i<8;++i){threads[i]=CreateThread(NULL,0,parallel_read,NULL,0,NULL);CHECK(threads[i]!=NULL,"owned info worker created");}
    CHECK(WaitForMultipleObjects(8,threads,TRUE,30000)==WAIT_OBJECT_0,"owned info workers completed");
    CHECK(!parallel_errors&&selection_calls==2048,"1024 parallel read-only queries each validate selection twice");checks+=1024;
    CHECK(!memcmp(old_comp,comp,sizeof comp)&&!memcmp(old_stages,stages,sizeof stages)&&!memcmp(old_items,items,sizeof items),
        "parallel readers leave all competition, stage and list bytes unchanged");
    for(i=0;i<8;++i)CloseHandle(threads[i]);return 0;
}
static int load_scope(scope_fn scope,const char *file)
{
    fm08_uefa_private_world_load_state *l=calloc(1,sizeof *l);byte *before=malloc(sizeof *l);
    fm08_uefa_runtime_status s;unsigned int thread,old;int i;FILE *f;
    CHECK(l&&before,"owned load-scope heap frames");
    if(file){f=fopen(file,"rb");CHECK(f&&fread(l,sizeof *l,1,f)==1,"actual captured authenticated load frame");fclose(f);}
    else {
        l->abi=4;l->bytes=sizeof *l;l->active=1;l->phase=4;l->generation=1;l->thread=123;l->epoch=2;
        l->begin_decision=l->prestate_decision=l->has_companion=1;l->expected_events=5;
        l->restore.abi=3;l->restore.bytes=sizeof l->restore;l->restore.epoch=2;l->restore.flags=1;
        l->restore.phase_season=2007;l->restore.whole_event_sequence=5;
        l->restore.full.abi=2;l->restore.full.bytes=sizeof l->restore.full;l->restore.full.phase_season=2007;
        l->restore.full.event_sequence=5;l->restore.full.phase.abi=1;l->restore.full.phase.bytes=sizeof l->restore.full.phase;
        l->restore.full.phase.status.world_mode=2;l->restore.full.phase.status.world_epoch=2;
        l->restore.full.annual.abi=2;l->restore.full.annual.bytes=sizeof l->restore.full.annual;l->restore.full.annual.season=2007;
    }
    prepare();put(comp+0x14,1301394);comp[0xD8]=(byte)l->restore.full.annual.season;
    comp[0xD9]=(byte)((unsigned int)l->restore.full.annual.season>>8);
    memset(&s,0,sizeof s);s.configured=1;s.world_mode=2;s.world_epoch=l->epoch;thread=l->thread;
    memcpy(before,l,sizeof *l);
    CHECK(scope(l,&s,comp,comp,thread)==1,"only authenticated phase4 archive-thread canonical stage read allowed");
    for(i=0;i<8;++i)if(i!=4){l->phase=i;CHECK(!scope(l,&s,comp,comp,thread),"all other loader phases refused");}l->phase=4;
#define ZERO(member,label) do{old=(unsigned int)l->member;l->member=0;CHECK(!scope(l,&s,comp,comp,thread),label);l->member=old;}while(0)
    ZERO(abi,"wrong load ABI refused");ZERO(bytes,"wrong load bytes refused");ZERO(active,"inactive scope refused");
    ZERO(generation,"missing generation refused");ZERO(has_companion,"no authenticated companion refused");
    ZERO(begin_decision,"no begin approval refused");ZERO(prestate_decision,"no prepared-state approval refused");
    ZERO(restore.epoch,"different retained world epoch refused");ZERO(restore.flags,"missing finance mode refused");
    ZERO(restore.full.phase.status.world_epoch,"different nested phase epoch refused");
    ZERO(restore.full.annual.abi,"no retained qualifiers refused");ZERO(restore.full.annual.bytes,"bad qualifier size refused");
    ZERO(restore.full.annual.season,"no qualifier season refused");
#undef ZERO
    l->result=-1;CHECK(!scope(l,&s,comp,comp,thread),"failed load refused");l->result=0;
    l->finish_decision=1;CHECK(!scope(l,&s,comp,comp,thread),"not a load-finalization bypass");l->finish_decision=0;
    ++l->expected_events;CHECK(!scope(l,&s,comp,comp,thread),"wrong event watermark refused");--l->expected_events;
    CHECK(!scope(l,&s,comp,comp,thread+1),"other worker cannot impersonate authenticated archive thread");
    CHECK(!scope(l,&s,comp,NULL,thread),"unregistered canonical receiver refused");
    CHECK(!scope(l,&s,comp,stages[6],thread),"stale or wrong canonical receiver refused");
    s.world_epoch++;CHECK(!scope(l,&s,comp,comp,thread),"different Runtime epoch refused");s.world_epoch--;
    s.world_mode=1;CHECK(!scope(l,&s,comp,comp,thread),"classic world is not authorized as enhanced load");s.world_mode=2;
    old=comp[0xD8];comp[0xD8]=0;CHECK(!scope(l,&s,comp,comp,thread),"half-read year refused");comp[0xD8]=(byte)old;
    put(comp+0x14,1301398);CHECK(!scope(l,&s,comp,comp,thread),"Intertoto excluded");put(comp+0x14,1301394);
    CHECK(!memcmp(before,l,sizeof *l),"read scope leaves complete loader/companion image unchanged");
    free(before);free(l);return 0;
}
static byte *guard_code;static unsigned int returned,receiver,original_stage,predicate_flags;
static int modern_load_scope(modern_scope_fn scope)
{
    fm08_uefa_private_modern_load_state *l=calloc(1,sizeof *l);fm08_uefa_runtime_status s;unsigned int old;int phase;
    CHECK(l!=NULL,"owned modern scope heap, no game archive");
    l->abi=5;l->bytes=sizeof *l;l->active=1;l->phase=4;l->generation=3;l->thread=123;l->epoch=9;
    l->begin_decision=l->prestate_decision=l->has_companion=1;l->expected_events=12;
    l->restore.abi=4;l->restore.bytes=sizeof l->restore;l->restore.epoch=9;l->restore.flags=2;
    l->restore.whole_event_sequence=12;l->restore.phase_season=2007;
    l->restore.full.abi=2;l->restore.full.bytes=sizeof l->restore.full;l->restore.full.phase_season=2007;
    l->restore.full.event_sequence=12;l->restore.full.phase.abi=1;l->restore.full.phase.bytes=sizeof l->restore.full.phase;
    l->restore.full.phase.status.world_mode=2;l->restore.full.phase.status.world_epoch=9;
    l->restore.full.annual.abi=2;l->restore.full.annual.bytes=sizeof l->restore.full.annual;l->restore.full.annual.season=2007;
    memset(&s,0,sizeof s);s.configured=1;s.world_mode=2;s.world_epoch=9;
    prepare();put(comp+0x14,1301394);comp[0xD8]=2007&255;comp[0xD9]=2007>>8;
    CHECK(scope(l,&s,comp,comp,123),"modern policy2 archive stage lookup uses explicit ABI5/World4 scope");
    for(phase=0;phase<8;phase++)if(phase!=4){l->phase=phase;CHECK(!scope(l,&s,comp,comp,123),"modern other phase refused");}l->phase=4;
#define MODZERO(member,label) do{old=(unsigned int)l->member;l->member=0;CHECK(!scope(l,&s,comp,comp,123),label);l->member=old;}while(0)
    MODZERO(generation,"modern no generation refused");MODZERO(active,"modern no active load refused");
    MODZERO(has_companion,"modern missing companion refused");MODZERO(begin_decision,"modern missing begin ACK refused");
    MODZERO(prestate_decision,"modern missing prepare ACK refused");MODZERO(restore.epoch,"modern wrong restored epoch refused");
    MODZERO(restore.full.phase.status.world_epoch,"modern wrong nested epoch refused");MODZERO(restore.full.annual.bytes,"modern invalid qualifying bytes refused");
#undef MODZERO
    l->abi=4;CHECK(!scope(l,&s,comp,comp,123),"legacy outer ABI cannot enter modern load scope");l->abi=5;
    l->restore.flags=1;CHECK(!scope(l,&s,comp,comp,123),"legacy financial policy cannot enter modern scope");l->restore.flags=2;
    l->restore.abi=3;CHECK(!scope(l,&s,comp,comp,123),"legacy World3 cannot impersonate World4");l->restore.abi=4;
    l->finish_decision=1;CHECK(!scope(l,&s,comp,comp,123),"modern scope cannot bypass finish gate");l->finish_decision=0;
    l->expected_events++;CHECK(!scope(l,&s,comp,comp,123),"modern aggregate event mismatch refused");l->expected_events--;
    CHECK(!scope(l,&s,comp,comp,124)&&!scope(l,&s,comp,NULL,123),"modern foreign worker/canonical refused");
    s.world_mode=1;CHECK(!scope(l,&s,comp,comp,123),"classic Runtime cannot enter modern scope");s.world_mode=2;
    put(comp+0x14,1301398);CHECK(!scope(l,&s,comp,comp,123),"modern Intertoto excluded");
    free(l);return 0;
}
static int money_selection(HMODULE module)
{
    typedef int (__cdecl *mode_fn)(void);
    mode_fn mode=(mode_fn)GetProcAddress(module,"fm08_uefa_private_world_mode");
    fm08_uefa_private_world_options_state *options=(fm08_uefa_private_world_options_state *)GetProcAddress(module,"fm08_uefa_private_world_options");
    fm08_uefa_private_modern_policy_state *p=(fm08_uefa_private_modern_policy_state *)GetProcAddress(module,"fm08_uefa_private_modern_policy");
    fm08_uefa_private_world_options_state old_options;fm08_uefa_private_modern_policy_state old_policy;
    CHECK(mode&&options&&p,"actual financial selector and versioned modern policy input");old_options=*options;old_policy=*p;
    CHECK(mode()==0,"default selector remains legacy/off");options->flags=1;CHECK(mode()==1,"legacy financial flags1 remain World3");
    options->flags=3;CHECK(mode()==1,"legacy first-qualifying flags3 remain World3");
    options->flags=7;CHECK(mode()==-1,"modern refuses missing explicit policy");p->configured=1;
    CHECK(mode()==-1,"modern refuses zero policy digest");p->policy[0]=1;
    CHECK(mode()==2,"modern initial flags7 choose only modern owner");options->flags=5;CHECK(mode()==2,"modern load flags5 choose only modern owner");
    p->reserved=1;CHECK(mode()==-1,"unknown modern policy input refused");p->reserved=0;
    options->flags=4;CHECK(mode()==-1,"modern cannot omit required financial owner bit");
    options->flags=7;options->sealed=1;CHECK(mode()==-1,"host cannot counterfeit native option sealing");
    *options=old_options;*p=old_policy;CHECK(mode()==0,"owned selection inputs restored without activating runtime");return 0;
}
static unsigned int before_sp,after_sp,before_flags,after_flags,seen[7];
static __declspec(naked) const void *__cdecl predicate(const void *raw,const void *old)
{
    (void)raw;(void)old;
    __asm {mov eax,[esp+4]
        mov receiver,eax
        mov eax,[esp+8]
        mov original_stage,eax
        pushfd
        pop predicate_flags
        mov ecx,11111111h
        mov edx,22222222h
        mov ebx,33333333h
        mov esi,44444444h
        mov edi,55555555h
        mov ebp,66666666h
        stc
        std
        mov eax,returned
        ret}
}
static __declspec(naked) void continuation(void)
{
    __asm {mov seen[0],eax
        mov seen[4],ecx
        mov seen[8],edx
        mov seen[12],ebx
        mov seen[16],esi
        mov seen[20],edi
        mov seen[24],ebp
        pushfd
        pop after_flags
        ret}
}
static __declspec(naked) void invoke(void)
{
    __asm {pushfd
        pushad
        sub esp,40h
        mov before_sp,esp
        mov dword ptr [esp+30h],76543210h
        mov eax,original_stage
        mov ecx,23456789h
        mov edx,34567890h
        mov ebx,12345678h
        mov esi,45678901h
        mov edi,56789012h
        mov ebp,67890123h
        stc
        std
        pushfd
        pop before_flags
        call guard_code
        mov after_sp,esp
        cld
        add esp,40h
        popad
        popfd
        ret}
}
static int machine(guard_fn builder)
{
    DWORD old;byte bad[30];int i;
    guard_code=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    CHECK(guard_code!=NULL,"owned code page");
    CHECK(builder(guard_code,30,(const void *)predicate,(const void *)continuation)==30,"actual DLL builder");
    CHECK(VirtualProtect(guard_code,4096,PAGE_EXECUTE_READ,&old),"owned code readonly executable");
    CHECK(FlushInstructionCache(GetCurrentProcess(),guard_code,30),"owned instruction cache");
    for(i=0;i<2;++i){prepare();original_stage=i?(unsigned int)stages[10]:0;returned=(unsigned int)stages[i?10:6];invoke();
        CHECK(before_sp==after_sp,"exact original ESP restored");
        CHECK(receiver==0x12345678&&original_stage==(i?(unsigned int)stages[10]:0),"resolver receives saved EBX and original EAX");
        CHECK(!(predicate_flags&0x400),"DF clear before C resolver");
        CHECK(seen[0]==returned&&seen[1]==0x76543210&&seen[2]==0x015F6914,"replayed original MOVs use exact stack argument and chosen stage");
        CHECK(seen[3]==0x12345678&&seen[4]==0x45678901&&seen[5]==0x56789012&&seen[6]==0x67890123,"callee register clobbers do not escape");
        CHECK((before_flags&0xCD5)==(after_flags&0xCD5),"original CF/DF/arithmetic flags restored");}
    memset(bad,0xA5,sizeof bad);CHECK(!builder(bad,29,(const void *)predicate,(const void *)continuation)&&bad[0]==0xA5,"short output untouched");
    CHECK(!builder(bad,30,NULL,(const void *)continuation)&&bad[0]==0xA5,"missing resolver untouched");
    return 0;
}
int main(int argc,char **argv)
{
    HMODULE module;resolve_fn resolve;guard_fn builder;scope_fn scope;modern_scope_fn modern;
    if((argc!=2&&argc!=3)||(module=LoadLibraryA(argv[1]))==NULL)return 2;
    resolve=(resolve_fn)GetProcAddress(module,"fm08_uefa_private_qualifier_stage_fallback");
    builder=(guard_fn)GetProcAddress(module,"fm08_uefa_private_stage_fallback_guard");
    scope=(scope_fn)GetProcAddress(module,"fm08_uefa_private_load_stage_scope");
    modern=(modern_scope_fn)GetProcAddress(module,"fm08_uefa_private_modern_load_stage_scope");
    CHECK(resolve&&builder&&scope&&modern,"actual exported helpers");
    if(policy(resolve)||workers(resolve)||load_scope(scope,argc==3?argv[2]:NULL)||modern_load_scope(modern)||money_selection(module)||machine(builder))return 1;
    printf("PASS %u stage fallback actual DLL/owned x86 checks NOT_FM\n",checks);return 0;
}
