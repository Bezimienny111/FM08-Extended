#include "ReputationObserver.h"
#include "ReputationInstall.h"
#include "../UefaModern/Fm08UefaPrivateLoad.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
static fm08_rep_observer state;
static unsigned char team[0x80];
static uint32_t generation=7,date=0x07d70100,frame[20];
static LONG load_phase=7,load_active;
static uint32_t host_esp,expected_esp,actual_esp,output[8],flags,expected_flags;
static void (*target)(void);
static uint32_t argument,which;
static unsigned checks;
/* Owned host storage only; no FM DLL is loaded by these checks. */
fm08_uefa_private_modern_load_state fm08_uefa_private_modern_load_control;
__declspec(align(16)) static unsigned char host_fx[512],expected_fx[512],actual_fx[512];
static unsigned short control=0x077f;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL:%u:%s\n",__LINE__,#x);return 1;}}while(0)
__declspec(naked) static void invoke(void)
{
    __asm{
        pushfd
        pushad
        mov host_esp,esp
        fxsave host_fx
        mov expected_esp,esp
        fninit
        fldcw control
        fld1
        fldpi
        pcmpeqd xmm0,xmm0
        pxor xmm1,xmm1
        fxsave expected_fx
        push argument
        mov eax,0abcd1234h
        mov ebx,0bbbbbbbbh
        mov ecx,offset team
        mov edx,0ddddddddh
        mov esi,011111111h
        mov edi,022222222h
        mov ebp,0eeeeeeeeh
        std
        stc
        pushfd
        pop expected_flags
        call dword ptr target
        pushfd
        pushad
        mov ebp,esp
        fxsave actual_fx
        mov esi,ebp
        mov edi,offset output
        mov ecx,8
        cld
        rep movsd
        mov eax,[ebp+32]
        mov flags,eax
        lea eax,[ebp+36]
        mov actual_esp,eax
        fxrstor host_fx
        mov esp,host_esp
        popad
        popfd
        ret
    }
}
static void reset_team(void)
{
    memset(team,0,sizeof(team));*(uint32_t *)team=FM08_REP_TEAM_VTABLE;
    *(uint32_t *)(team+0x14)=1800400001u;*(uint32_t *)(team+0x3c)=0;
    *(uint32_t *)(team+0x54)=0x1234;*(uint32_t *)(team+0x5c)=0x5678;
    team[0x60]=0xff;*(unsigned short *)(team+0x70)=4500;
}
static DWORD WINAPI worker(LPVOID unused)
{
    unsigned n;(void)unused;
    for(n=0;n<2000;++n)fm08_rep_observe(frame);
    return 0;
}
static DWORD native_fault(void)
{
    __try{
        __asm{
            push 5000
            mov ecx,1
            call dword ptr target
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){return GetExceptionCode();}
    return 0;
}
int main(int argc,char **argv)
{
    static const unsigned char original[]={0x66,0x8b,0x44,0x24,0x04,0x66,0x89,0x41,0x70,0xc2,0x04,0x00};
    unsigned char *code,*image;fm08_rep_binding b;LONG n,recorded,drops;
    uint32_t i,j;HANDLE workers[4];FILE *file;
    CHECK(argc==2);file=fopen(argv[1],"rb");CHECK(file!=NULL);
    image=VirtualAlloc(NULL,0x1804000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);CHECK(image!=NULL);
    CHECK(fread(image,1,0x1804000,file)==0x1804000);CHECK(fgetc(file)==EOF);fclose(file);
    CHECK(fm08_rep_preflight(image,0x1804000));
    CHECK(!fm08_rep_preflight(NULL,0x1804000));CHECK(!fm08_rep_preflight(image,0x1803fff));
    for(i=0;i<sizeof(original);++i){image[0x89cfa0+i]^=1;CHECK(!fm08_rep_preflight(image,0x1804000));image[0x89cfa0+i]^=1;}
    image[0]^=1;CHECK(!fm08_rep_preflight(image,0x1804000));image[0]^=1;
    CHECK(fm08_rep_install_at_startup()==-2); /* Owned EXE is not the fixed FM image. */
    CHECK(VirtualFree(image,0,MEM_RELEASE));
    code=VirtualAlloc(NULL,sizeof(original),MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    CHECK(code!=NULL);memcpy(code,original,sizeof(original));
    CHECK(FlushInstructionCache(GetCurrentProcess(),code,sizeof(original)));
    b.observer=&state;b.packed_date=&date;b.generation=&generation;
    b.load_phase=&load_phase;b.load_active=&load_active;
    reset_team();fm08_rep_initialize(&state,generation);fm08_rep_bind(&b,(uint32_t)(code+5));
    memset(frame,0,sizeof(frame));frame[6]=(uint32_t)team;frame[9]=0x00784b8a;frame[10]=0x12341388;
    SetLastError(0x87654321);fm08_rep_observe(frame);CHECK(GetLastError()==0x87654321);
    CHECK(state.count==1 && state.events[0].sequence==1);
    CHECK(state.events[0].old_reputation==4500 && state.events[0].requested_word==5000);
    CHECK(state.events[0].raw_argument==0x12341388 && state.events[0].caller==0x784b8a);
    CHECK(state.events[0].generation==7 && state.events[0].packed_date==date);
    CHECK(state.events[0].uid==1800400001u && state.events[0].kind==0);
    CHECK(state.events[0].raw54==0x1234 && state.events[0].raw5c==0x5678 && state.events[0].signed60==-1);
    CHECK(state.events[0].stack_words==8 && state.events[0].stack[0]==frame[9]);
    CHECK(*(unsigned short *)(team+0x70)==4500);
    load_phase=5;fm08_rep_observe(frame);CHECK(state.count==1);load_phase=7;
    load_active=1;fm08_rep_observe(frame);CHECK(state.count==1);load_active=0;
    state.enabled=0;fm08_rep_observe(frame);CHECK(state.count==1);state.enabled=1;
    generation=8;fm08_rep_observe(frame);CHECK(state.refused==1 && state.lock==0);generation=7;
    *(uint32_t *)team=0;fm08_rep_observe(frame);CHECK(state.refused==2);reset_team();
    frame[6]=1;fm08_rep_observe(frame);CHECK(state.refused==3 && state.lock==0);frame[6]=(uint32_t)team;
    state.lock=1;fm08_rep_observe(frame);CHECK(state.busy_drops==1 && state.lock==1);state.lock=0;
    state.count=LONG_MAX;fm08_rep_observe(frame);CHECK(state.exhausted==1 && state.count==LONG_MAX);
    fm08_rep_initialize(&state,generation);
    for(i=0;i<FM08_REP_CAPACITY+3;++i)fm08_rep_observe(frame);
    CHECK(state.count==FM08_REP_CAPACITY+3 && state.events[0].sequence==FM08_REP_CAPACITY+1);
    CHECK(state.events[2].sequence==FM08_REP_CAPACITY+3 && state.events[3].sequence==4);
    /* Compare original executable bytes with the uninstalled entry, including
     * high EAX, flags/DF, RET4, x87 tags/control and XMM/MXCSR. */
    for(which=0;which<5;++which){
        reset_team();fm08_rep_initialize(&state,generation);fm08_rep_bind(&b,(uint32_t)(code+5));
        if(which==2)state.enabled=0;
        if(which==3)*(uint32_t *)team=0;
        if(which==4)fm08_rep_bind(NULL,(uint32_t)(code+5));
        target=which==0?(void (*)(void))code:fm08_rep_entry;
        for(j=0;j<3;++j){
            argument=j==0?5000:(j==1?0xabcdffff:0x12340000);
            SetLastError(0x98761234);invoke();CHECK(GetLastError()==0x98761234);
            CHECK(actual_esp==expected_esp && flags==expected_flags);
            CHECK(output[7]==(0xabcd0000u|(argument&0xffff)));
            CHECK(output[6]==(uint32_t)team && output[5]==0xdddddddd && output[4]==0xbbbbbbbb);
            CHECK(output[2]==0xeeeeeeee && output[1]==0x11111111 && output[0]==0x22222222);
            CHECK(*(unsigned short *)(team+0x70)==(unsigned short)argument);
            CHECK(memcmp(expected_fx,actual_fx,28)==0);
            for(i=0;i<8;++i)CHECK(memcmp(expected_fx+32+i*16,actual_fx+32+i*16,10)==0);
            CHECK(memcmp(expected_fx+160,actual_fx+160,128)==0);
        }
        CHECK(state.count==(which==1?3:0));CHECK(state.lock==0);
    }
    fm08_rep_initialize(&state,generation);fm08_rep_bind(&b,(uint32_t)(code+5));reset_team();
    for(i=0;i<4;++i){workers[i]=CreateThread(NULL,0,worker,NULL,0,NULL);CHECK(workers[i]!=NULL);}
    CHECK(WaitForMultipleObjects(4,workers,TRUE,30000)==WAIT_OBJECT_0);
    for(i=0;i<4;++i)CloseHandle(workers[i]);
    CHECK(state.lock==0 && state.refused==0 && state.count+state.busy_drops==8000);
    for(n=0;n<state.count;++n)CHECK(state.events[n].sequence==n+1 && state.events[n].uid==1800400001u);
    recorded=state.count;drops=state.busy_drops;
    target=(void (*)(void))code;CHECK(native_fault()==EXCEPTION_ACCESS_VIOLATION);
    fm08_rep_initialize(&state,generation);target=fm08_rep_entry;
    CHECK(native_fault()==EXCEPTION_ACCESS_VIOLATION);
    CHECK(state.refused==1 && state.lock==0 && state.count==0);
    CHECK(VirtualFree(code,0,MEM_RELEASE));
    printf("{\"status\":\"PASS_OWNED_X86_REPUTATION_OBSERVER_NOT_INSTALLED\",\"checks\":%u,\"concurrent_attempts\":8000,\"recorded\":%ld,\"busy_drops\":%ld,\"event_bytes\":%u,\"state_bytes\":%u}\n",
        checks,recorded,drops,(unsigned)sizeof(fm08_rep_event),(unsigned)sizeof(state));
    return 0;
}
