#include "../../native/NewgenRoleShaping/FactoryObserver.h"
#include <stdio.h>
#include <string.h>
#ifdef FM08_PRIVATE_NEWGEN_SHAPING
#include "../../native/NewgenRoleShaping/IntakeTrial.h"
#include "IntakeTrialTables.h"
#endif

void fm08_newgen_factory_observer_bind(fm08_newgen_factory_observer *,const uint32_t *,uint32_t);
void fm08_newgen_factory_observer_entry(void);
void fm08_newgen_registration_bind(uint32_t,uint32_t,uint32_t,uint32_t);
void fm08_newgen_register_first(void);
void fm08_newgen_register_second(void);
void fm08_newgen_register_third(void);
static fm08_newgen_factory_observer state;
__declspec(align(16)) static unsigned char before_fx[512],after_fx[512],host_fx[512];
static uint32_t after_regs[8],before_flags,after_flags,host_esp,packed_date=0x07D70065;
static uint32_t *vbtable=(uint32_t *)0x015AB66C;
static unsigned char player[0x200],attributes[0x1C+80],player_before[0x200];
static uint32_t fixture_donor=0xEEEEEEEE;
static unsigned short fixture_control=0x077F;
static uint32_t fixture_caller=0x883BCD, fixture_mode;
static void (*fixture_registration)(void);
static unsigned int native_calls, native_args[4], original_post_stack;
static unsigned char club[0x80], contract[0x24];
static const unsigned char nation_getter[]={0x8B,0x81,0xDC,0,0,0,0xC3};
static const void *club_table[28],*contract_list[1];
static const int32_t aggregate_table[2]={0,-0x28};
static unsigned int checks;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;} } while(0)

__declspec(naked) static void continuation_fixture(void)
{
    __asm {
        pushfd
        pushad
        mov eax,esp
        mov edi,offset after_regs
        cld
        mov esi,eax
        mov ecx,8
        rep movsd
        mov eax,[esp+32]
        mov after_flags,eax
        fxsave after_fx
        fxrstor host_fx
        mov esp,host_esp
        popad
        popfd
        ret
    }
}

__declspec(naked) static void invoke_fixture(void)
{
    __asm {
        pushfd
        pushad
        mov host_esp,esp
        fxsave host_fx
        sub esp,60h
        // Artificial factory frame: this tests our +36 trampoline adjustment,
        // NOT the actual FM factory's +3C return-address hypothesis.
        mov eax,fixture_caller
        mov dword ptr [esp+3Ch],eax
        mov dword ptr [esp+40h],11111111h
        mov dword ptr [esp+44h],22222222h
        mov dword ptr [esp+48h],33333333h
        mov dword ptr [esp+4Ch],44444444h
        mov dword ptr [esp+50h],55555555h
        mov dword ptr [esp+54h],66666666h
        mov dword ptr [esp+58h],77777777h
        fninit
        fldcw fixture_control
        fld1
        fldpi
        pcmpeqd xmm0,xmm0
        mov eax,0AAAAAAAAh
        mov ecx,0CCCCCCCCh
        mov edx,0DDDDDDDDh
        mov ebx,0BBBBBBBBh
        mov ebp,fixture_donor
        mov esi,offset player
        mov edi,0FFFFFFFFh
        std
        stc
        pushfd
        pop before_flags
        fxsave before_fx
        jmp fm08_newgen_factory_observer_entry
    }
}

__declspec(naked) static void native_registration_fixture(void)
{
    __asm {
        inc native_calls
        mov dword ptr [native_args],ecx
        mov eax,[esp+4]
        mov dword ptr [native_args+4],eax
        mov eax,[esp+8]
        mov dword ptr [native_args+8],eax
        mov eax,[esp+12]
        mov dword ptr [native_args+12],eax
        fld1
        pcmpeqd xmm0,xmm0
        mov eax,11112222h
        mov ecx,33334444h
        mov edx,55556666h
        std
        stc
        pushfd
        pop before_flags
        fxsave before_fx
        ret 12
    }
}

__declspec(naked) static void invoke_registration_fixture(void)
{
    __asm {
        pushfd
        pushad
        mov host_esp,esp
        fxsave host_fx
        sub esp,60h
        fninit
        mov original_post_stack,esp
        lea eax,player+0ECh
        mov [esp+1Ch],eax
        mov esi,offset club
        mov ecx,012345678h
        mov edi,77778888h
        push fixture_mode
        push esi
        push offset player
        call dword ptr fixture_registration
        int 3
    }
}

#ifdef FM08_PRIVATE_NEWGEN_SHAPING
static unsigned char weight_rows[15][80];
static const unsigned char *row_pointers[15];
static uint32_t weight_vtable[12];
static const struct { uint32_t uid; int ca,pa; unsigned char profile[80]; } real_examples[] = {
    { 2000003484u, 28, 58, {20,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,25,5,20,20,25,5,20,10,25,5,25,22,43,32,27,37,27,25,7,37,22,37,37,20,20,62,100,10,20,1,20,20,25,35,70,88,20,2,15,88,10,1,20,33,57,20,50,33,45,20,15,85,50,7,22} },
    { 2000003485u, 26, 36, {1,1,20,1,1,1,1,9,1,20,1,17,13,17,20,1,1,1,1,1,1,1,1,1,5,22,15,20,27,15,27,15,37,20,62,27,25,15,25,25,15,5,15,42,52,20,57,35,27,27,7,100,15,25,62,57,25,5,5,5,46,15,32,37,41,32,7,65,16,52,15,55,31,80,20,15,35,60,17,42} },
    { 2000003486u, 15, 24, {1,1,1,1,20,20,1,1,1,1,20,1,1,1,1,1,20,1,1,20,1,1,1,1,1,28,28,18,20,13,20,18,23,20,18,23,25,15,25,25,5,15,5,13,18,10,20,15,28,23,100,1,50,25,48,48,25,20,10,5,72,15,8,23,47,25,20,60,32,25,25,15,62,40,55,30,55,45,13,13} },
    { 2000003505u, 41, 113, {20,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,25,5,25,5,15,20,15,10,25,25,10,56,29,26,46,46,41,80,11,26,46,21,51,15,25,61,100,10,10,2,30,20,30,20,75,24,35,6,20,24,30,21,15,44,66,20,15,24,30,30,20,40,60,16,46} },
    { 2000003506u, 39, 109, {1,1,1,20,17,1,1,1,1,1,1,20,1,1,1,20,1,17,1,1,1,1,1,1,1,15,55,35,30,45,20,25,50,20,65,35,25,5,20,20,25,10,10,35,5,20,15,15,35,60,15,100,25,35,60,45,50,5,10,25,61,20,35,25,66,45,35,30,46,35,40,30,46,20,20,20,20,55,20,15} },
    { 2000003508u, 46, 54, {1,1,20,1,1,1,1,5,1,1,20,1,20,1,10,1,1,1,1,1,1,1,1,5,1,43,25,15,47,20,27,20,32,55,87,28,10,10,25,20,25,10,25,28,17,10,22,15,37,33,100,33,55,45,62,53,85,10,15,5,69,25,12,28,39,28,30,45,19,63,15,85,59,20,85,15,75,75,22,53} },
    { 2000003510u, 77, 177, {1,1,1,1,20,1,1,1,1,18,1,20,1,1,1,1,1,20,18,1,1,1,1,1,1,39,74,54,20,69,45,24,69,15,39,49,20,20,20,25,20,5,10,59,49,15,34,15,64,59,9,100,45,85,44,59,30,15,5,5,71,15,34,24,76,45,45,60,51,50,55,80,66,55,40,25,60,70,29,19} },
    { 2000003516u, 40, 95, {1,1,15,20,16,1,1,1,1,1,1,20,1,15,1,20,1,16,1,1,1,1,1,1,1,15,42,37,27,57,12,12,77,15,62,47,20,5,20,15,25,5,20,22,32,10,37,15,47,57,22,100,45,15,37,47,30,20,10,5,43,70,22,27,53,32,12,75,38,37,30,85,38,55,55,25,80,60,17,42} },
    { 2000003518u, 35, 39, {1,1,20,18,15,1,1,1,1,1,1,20,1,20,1,18,1,15,1,1,1,1,1,1,1,30,12,7,47,52,12,7,62,20,42,32,5,20,15,5,25,25,25,12,27,10,32,15,47,47,67,100,55,20,52,42,65,25,15,10,51,45,22,22,41,32,22,25,26,32,15,65,51,75,35,30,65,25,17,12} },
    { 2000003521u, 33, 70, {1,1,1,1,20,20,1,1,1,20,1,1,1,1,1,1,1,1,20,1,1,20,1,1,1,43,53,18,20,58,20,13,28,45,48,33,20,10,20,20,20,10,10,23,28,20,15,30,48,43,28,100,55,70,43,43,40,5,5,25,50,35,18,13,50,25,20,55,30,50,15,50,50,15,15,15,60,75,13,3} },
    { 2000003522u, 35, 36, {1,1,1,1,20,20,1,1,1,1,20,1,1,1,1,1,20,1,1,20,1,1,1,1,1,47,62,42,15,37,20,17,57,35,32,37,25,15,25,15,20,5,15,37,27,20,15,30,42,47,100,2,55,45,52,52,85,5,5,10,59,30,27,17,44,45,5,85,24,35,15,30,59,40,30,35,50,55,37,27} },
    { 2000003523u, 38, 58, {1,1,1,1,20,1,1,1,1,1,1,20,1,1,1,1,1,20,1,1,1,1,1,1,1,20,9,34,15,19,20,14,54,25,39,44,25,10,10,5,20,20,20,4,24,10,9,30,54,44,39,100,20,45,44,54,40,15,15,15,50,55,24,19,75,40,15,20,55,55,35,75,60,60,90,25,55,75,24,14} },
};

static int prepare_weights(void)
{
    unsigned char *object=(unsigned char *)0x01B1EE84;
    unsigned int i;
    if(VirtualAlloc((void *)0x01B10000,0x10000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)!=(void *)0x01B10000 ||
       VirtualAlloc((void *)0x018C0000,0x10000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)!=(void *)0x018C0000)
        return 0;
    memcpy((void *)0x018CAF04,trial_positions,sizeof(trial_positions));
    memcpy(weight_rows,trial_matrix,sizeof(trial_matrix));
    for(i=0;i<15;++i) row_pointers[i]=weight_rows[i];
    weight_vtable[11]=0x0050E1A0;
    *(const void **)object=weight_vtable;
    *(const void **)(object+4)=row_pointers;
    *(uint32_t *)(object+8)=15;
    *(uint32_t *)(object+12)=15;
    return fm08_newgen_trial_matrix_matches();
}
#endif

int main(void)
{
    uint32_t routes[]={0x883F0A,0x8840BA,0x8843B4};
    uint32_t sites[]={0x883F26,0x8840D5,0x8843CD};
    void (*entries[])(void)={fm08_newgen_register_first,fm08_newgen_register_second,fm08_newgen_register_third};
    unsigned int i;
    uint32_t unchanged_flags=7;
#ifdef FM08_PRIVATE_NEWGEN_SHAPING
    unsigned char proposed[80];
    unsigned int sample;
#endif
    unsigned char *aggregate=player+0xEC+0x24;
    CHECK(VirtualAlloc((void *)0x015A0000,0x10000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)==(void *)0x015A0000);
    vbtable[0]=0xFFFFFFFC;vbtable[1]=0xE8;vbtable[2]=0x10C;
    state.abi=FM08_NEWGEN_OBSERVER_ABI;state.bytes=sizeof(state);state.enabled=1;
    *(uint32_t *)player=0x015AB414;*(void **)(player+4)=vbtable;
    *(uint32_t *)(player+0xEC)=0x015AB12C;
    *(uint32_t *)(player+0x100)=123456;*(uint32_t *)(player+0x104)=4321;
    *(int16_t *)(player+0x14)=90;*(int16_t *)(player+0x16)=140;
    *(void **)(player+0xCC)=attributes;
    for(i=0;i<80;++i)attributes[0x1C+i]=(unsigned char)(i<25?10:55);
    memcpy(player_before,player,sizeof(player));
    fm08_newgen_factory_observer_bind(&state,&packed_date,(uint32_t)continuation_fixture);
    invoke_fixture();
    CHECK(state.invalid_reads==0 && state.count==1 && state.events[0].flags==7);
    CHECK(state.events[0].family==FM08_NEWGEN_SEASONAL && state.events[0].caller==0x883BCD);
    CHECK(state.events[0].uid==123456 && state.events[0].person_index==4321);
    CHECK(state.events[0].raw_arguments[0]==0x11111111 && state.events[0].raw_arguments[6]==0x77777777);
    CHECK(state.events[0].x87_control==fixture_control && state.events[0].donor_present==1);
    CHECK(state.events[0].packed_date==packed_date);
    CHECK(after_regs[0]==0xFFFFFFFF && after_regs[1]==(uint32_t)player);
    CHECK(after_regs[2]==0xEEEEEEEE && after_regs[4]==0xBBBBBBBB);
    CHECK(after_regs[5]==0xDDDDDDDD);
    CHECK(after_regs[6]==0xE8 && after_regs[7]==(uint32_t)vbtable);
    CHECK(before_flags==after_flags);
    CHECK(memcmp(before_fx,after_fx,sizeof(before_fx))==0);
    CHECK(memcmp(player,player_before,sizeof(player))==0);
    fixture_donor=0;
    invoke_fixture();
    CHECK(state.count==2 && state.events[1].donor_present==0 && after_regs[2]==0);
    CHECK(before_flags==after_flags && memcmp(before_fx,after_fx,sizeof(before_fx))==0);
    // Disabled path must preserve exactly the same live registers/flags/FP.
    state.enabled=0;
    invoke_fixture();
    CHECK(state.invalid_reads==0 && state.count==2);
    CHECK(before_flags==after_flags && memcmp(before_fx,after_fx,sizeof(before_fx))==0);
    CHECK(after_regs[6]==0xE8 && after_regs[7]==(uint32_t)vbtable);
    state.enabled=1;*(uint32_t *)player=0;
    invoke_fixture();
    CHECK(state.invalid_reads==1 && state.count==2);
    CHECK(before_flags==after_flags && memcmp(before_fx,after_fx,sizeof(before_fx))==0);
    *(uint32_t *)player=0x015AB414;
    *(uint32_t *)(player+0xEC-4)=0;
    *(const void **)(aggregate+4)=aggregate_table;
    *(uint32_t *)(aggregate+0x78)=0x0159CA74;
    *(const void **)(aggregate+0x7C)=contract_list;
    aggregate[0x80]=1;
    contract_list[0]=contract;
    *(uint32_t *)contract=0x012A7F74;
    *(void **)(contract+4)=player+0xEC;
    *(void **)(contract+8)=club;
    club_table[0x6C/4]=nation_getter;
    *(const void **)club=club_table;
    *(uint32_t *)(club+0x14)=9876;
    memcpy(player_before,player,sizeof(player));
#ifdef FM08_PRIVATE_NEWGEN_SHAPING
    CHECK(prepare_weights());
    unchanged_flags|=FM08_NEWGEN_REG_TRIAL_CHECKED;
#endif
    fm08_newgen_registration_bind((uint32_t)native_registration_fixture,(uint32_t)continuation_fixture,
        (uint32_t)continuation_fixture,(uint32_t)continuation_fixture);
    for(i=0;i<3;++i){
        fixture_caller=routes[i];
        fixture_registration=entries[i];
        fixture_mode=i<2?1u:0u;
        invoke_fixture();
        invoke_registration_fixture();
        CHECK(native_calls==i+1 && native_args[0]==0x12345678);
        CHECK(native_args[1]==(uint32_t)player && native_args[2]==(uint32_t)club && native_args[3]==fixture_mode);
        CHECK(state.registration_seen==(LONG)(i+1) && state.registration_matched==(LONG)(i+1));
        CHECK(state.events[2+i].registration_site==sites[i] && state.events[2+i].club_uid==9876);
        CHECK(state.events[2+i].registration_flags==unchanged_flags && state.registration_unmatched==0);
        CHECK(after_regs[1]==(uint32_t)club && after_regs[0]==0x77778888);
        CHECK(after_regs[7]==0x11112222 && after_regs[6]==0x33334444 && after_regs[5]==0x55556666);
        CHECK(after_regs[3]+4==original_post_stack && before_flags==after_flags);
        CHECK(memcmp(before_fx,after_fx,sizeof(before_fx))==0);
    }
    invoke_registration_fixture();
    CHECK(native_calls==4 && state.registration_seen==4 && state.registration_matched==3 && state.registration_unmatched==1);
    CHECK(memcmp(player,player_before,sizeof(player))==0);
#ifdef FM08_PRIVATE_NEWGEN_SHAPING
    for(sample=0;sample<sizeof(real_examples)/sizeof(real_examples[0]);++sample) {
        if(fm08_newgen_trial_propose(real_examples[sample].profile,real_examples[sample].ca,
           real_examples[sample].pa,real_examples[sample].uid,9876,packed_date,proposed)==1) break;
    }
    CHECK(sample<sizeof(real_examples)/sizeof(real_examples[0]));
    *(uint32_t *)(player+0x100)=real_examples[sample].uid;
    *(int16_t *)(player+0x14)=(int16_t)real_examples[sample].ca;
    *(int16_t *)(player+0x16)=(int16_t)real_examples[sample].pa;
    memcpy(player_before,player,sizeof(player));
    memcpy(attributes+0x1C,real_examples[sample].profile,80);
    invoke_fixture();
    invoke_registration_fixture();
    CHECK(state.events[5].registration_flags==31 && state.events[5].applied_profile_hash==
          fm08_newgen_trial_profile_hash(proposed));
    CHECK(!memcmp(attributes+0x1C,proposed,80) && !memcmp(player,player_before,sizeof(player)));
    invoke_registration_fixture();
    CHECK(state.registration_matched==4 && state.registration_unmatched==2 &&
          !memcmp(attributes+0x1C,proposed,80));
    memcpy(attributes+0x1C,real_examples[sample].profile,80);
    fixture_donor=1;
    invoke_fixture();
    invoke_registration_fixture();
    CHECK(state.events[6].registration_flags==7 &&
          !memcmp(attributes+0x1C,real_examples[sample].profile,80));
    fixture_donor=0;
    weight_rows[0][0]^=1;
    invoke_fixture();
    invoke_registration_fixture();
    CHECK(state.events[7].registration_flags==47 &&
          !memcmp(attributes+0x1C,real_examples[sample].profile,80));
#endif
    printf("PASS %u owned trampoline checks; synthetic frame, no FM hook or live ABI acceptance\n",checks);
    return 0;
}
