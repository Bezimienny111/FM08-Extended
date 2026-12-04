#include "DecisionWrapper.h"
#include <stdio.h>
#include <string.h>
static fm08_ai_collector state;
static unsigned char person[0x30],team[0x80],pending[0x20],holder[0x10],owner[0x80];
static uint32_t array_vtable[16],items[1],generation=1,date=0x07D70100;
static unsigned char getter[]={0x8A,0x44,0x24,0x04,0x84,0xC0,0x7C,0x11,0x3A,0x41,0x08,0x7D,0x0C,0x8B,0x49,0x04,0x0F,0xBE,0xC0,0x8B,0x04,0x81,0xC2,0x04,0x00};
__declspec(align(16)) static unsigned char host_fx[512],input_fx[512],wanted_input_fx[512],native_output_fx[512],output_fx[512];
static uint32_t host_esp,wanted_esp,actual_esp,native_input[8],native_output[8],actual_output[8],native_args[10];
static uint32_t wanted_flags,native_input_flags,native_output_flags,output_flags,kind;
static unsigned short control=0x077F;static unsigned checks,which;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL:%u:%s\n",__LINE__,#x);return 1;}}while(0)
static const void *__fastcall person_lookup(void *db,void *unused,int index)
{(void)db;(void)unused;return index==42?person:NULL;}
static const void *__fastcall team_lookup(void *db,void *unused,int uid)
{(void)db;(void)unused;return uid==200?team:NULL;}
__declspec(naked) static void nested_pending_target(void)
{
    __asm{
        mov eax,12340001h
        ret 8
    }
}
__declspec(naked) static void nested_screen_target(void)
{
    __asm{
        push offset pending
        push offset person
        mov ecx,01923EA8h
        call fm08_ai_pending_wrapper
        mov eax,12AB0064h
        ret 40
    }
}
__declspec(naked) static void cancelled_pending_target(void)
{
    __asm{
        mov dword ptr [pending+4],0
        mov eax,12340000h
        ret 8
    }
}
__declspec(naked) static void generation_change_target(void)
{
    __asm{
        inc dword ptr generation
        mov eax,12340064h
        ret 40
    }
}
__declspec(naked) static void target_capture(void)
{
    __asm{
        pushfd
        pushad
        mov ebp,esp
        fxsave input_fx
        mov esi,ebp
        mov edi,offset native_input
        mov ecx,8
        cld
        rep movsd
        mov eax,[ebp+32]
        mov native_input_flags,eax
        lea esi,[ebp+40]
        mov edi,offset native_args
        mov ecx,kind
        cmp ecx,1
        mov ecx,10
        je input_screen
        mov ecx,2
input_screen:
        rep movsd
        mov esp,ebp
        popad
        popfd
        // Deliberate native output; logging may not change even upper EAX,
        // volatile registers, flags or an x87/SSE return state.
        mov ecx,12345678h
        mov edx,87654321h
        mov eax,12AB00FCh
        cmp kind,1
        je screen_result
        mov eax,12340001h
screen_result:
        fldpi
        pcmpeqd xmm1,xmm1
        std
        stc
        pushfd
        pushad
        mov ebp,esp
        fxsave native_output_fx
        mov esi,ebp
        mov edi,offset native_output
        mov ecx,8
        cld
        rep movsd
        mov eax,[ebp+32]
        mov native_output_flags,eax
        mov esp,ebp
        popad
        popfd
        cmp kind,1
        je ret_screen
        // CMP changes flags; restore the recorded native flags.
        push native_output_flags
        popfd
        ret 8
ret_screen:
        push native_output_flags
        popfd
        ret 40
    }
}
__declspec(naked) static void invoke(void)
{
    __asm{
        pushfd
        pushad
        mov host_esp,esp
        fxsave host_fx
        mov eax,kind
        cmp eax,1
        jne pending_args
        push 10
        push 9
        push 8
        push 7
        push 6
        push 5
        push 4
        push offset pending
        push offset team
        push offset person
        lea eax,[esp+40]
        jmp arguments_ready
pending_args:
        push offset pending
        push offset person
        lea eax,[esp+8]
arguments_ready:
        mov wanted_esp,eax
        fninit
        fldcw control
        fld1
        pcmpeqd xmm0,xmm0
        mov eax,0AAAAAAAAh
        mov ebx,0BBBBBBBBh
        mov ecx,01923EA8h
        mov edx,0DDDDDDDDh
        mov ebp,0EEEEEEEEh
        mov esi,011111111h
        mov edi,022222222h
        std
        stc
        pushfd
        pop wanted_flags
        fxsave wanted_input_fx
        cmp kind,1
        jne invoke_pending
        push wanted_flags
        popfd
        call fm08_ai_screen_wrapper
        jmp finished
invoke_pending:
        push wanted_flags
        popfd
        call fm08_ai_pending_wrapper
finished:
        pushfd
        pushad
        mov ebp,esp
        fxsave output_fx
        mov esi,ebp
        mov edi,offset actual_output
        mov ecx,8
        cld
        rep movsd
        mov eax,[ebp+32]
        mov output_flags,eax
        lea eax,[ebp+36]
        mov actual_esp,eax
        fxrstor host_fx
        mov esp,host_esp
        popad
        popfd
        ret
    }
}
int main(void)
{
    fm08_ai_wrapper_binding b;fm08_ai_context c;uint32_t count;LONG invalid;unsigned i;
    memset(&b,0,sizeof(b));b.collector=&state;b.packed_date=&date;b.generation=&generation;
    b.database=&b;b.person_by_index=person_lookup;b.team_by_uid=team_lookup;
    b.screen_target=target_capture;b.pending_target=target_capture;
    *(uint32_t *)person=0x015AB12C;*(uint32_t *)(person+0x14)=100;*(uint32_t *)(person+0x18)=42;
    *(uint32_t *)team=0x015A9E0C;*(uint32_t *)(team+0x14)=200;
    *(void **)(pending+4)=holder;*(void **)(holder+8)=owner;
    *(void **)(owner+0x64)=array_vtable;*(void **)(owner+0x68)=items;owner[0x6C]=1;
    array_vtable[0x2C/4]=(uint32_t)getter;items[0]=(uint32_t)team;
    fm08_ai_initialize(&state,1);fm08_ai_wrapper_bind(&b);
    CHECK(fm08_ai_resolve_context(&b,FM08_AI_SCREEN,person,pending,team,&c));
    CHECK(c.person_uid==100 && c.club_uid==200 && c.person_pointer==(uint32_t)person);
    CHECK(fm08_ai_resolve_context(&b,FM08_AI_PENDING,person,pending,NULL,&c));
    owner[0x6C]=0;CHECK(!fm08_ai_resolve_context(&b,FM08_AI_PENDING,person,pending,NULL,&c));owner[0x6C]=1;
    getter[0]^=1;CHECK(!fm08_ai_resolve_context(&b,FM08_AI_PENDING,person,pending,NULL,&c));getter[0]^=1;
    *(uint32_t *)(person+0x18)=43;CHECK(!fm08_ai_resolve_context(&b,FM08_AI_SCREEN,person,pending,team,&c));*(uint32_t *)(person+0x18)=42;
    *(uint32_t *)person=0;CHECK(!fm08_ai_resolve_context(&b,FM08_AI_SCREEN,person,pending,team,&c));*(uint32_t *)person=0x015AB12C;
    *(uint32_t *)team=0;CHECK(!fm08_ai_resolve_context(&b,FM08_AI_SCREEN,person,pending,team,&c));*(uint32_t *)team=0x015A9E0C;
    CHECK(!fm08_ai_resolve_context(&b,FM08_AI_PENDING,person,(void *)1,NULL,&c));
    for(which=0;which<3;++which)for(kind=1;kind<=2;++kind){
        state.enabled=which!=1;*(uint32_t *)person=which==2?0:0x015AB12C;
        count=state.count;invalid=state.invalid;
        invoke();
        CHECK(actual_esp==wanted_esp);
        CHECK(memcmp(wanted_input_fx,input_fx,512)==0);
        CHECK(memcmp(native_output_fx,output_fx,512)==0);
        CHECK(wanted_flags==native_input_flags && output_flags==native_output_flags);
        for(i=0;i<8;++i)if(i!=3)CHECK(native_output[i]==actual_output[i]);
        CHECK(native_input[7]==0xAAAAAAAA && native_input[6]==0x01923EA8 && native_input[5]==0xDDDDDDDD);
        CHECK(native_input[4]==0xBBBBBBBB && native_input[2]==0xEEEEEEEE && native_input[1]==0x11111111 && native_input[0]==0x22222222);
        CHECK(native_args[0]==(uint32_t)person);
        if(kind==1){CHECK(native_args[1]==(uint32_t)team && native_args[2]==(uint32_t)pending);for(i=3;i<10;++i)CHECK(native_args[i]==i+1);}
        else CHECK(native_args[1]==(uint32_t)pending);
        if(which==0){CHECK(state.count==count+2);CHECK(state.events[(state.count-1)%FM08_AI_EVENTS].raw_result==(kind==1?0x12AB00FCu:0x12340001u));}
        else CHECK(state.count==count);
        CHECK(state.invalid==invalid);
    }
    fm08_ai_initialize(&state,1);*(uint32_t *)person=0x015AB12C;
    b.screen_target=nested_screen_target;b.pending_target=nested_pending_target;
    fm08_ai_wrapper_bind(&b);kind=1;invoke();
    CHECK(actual_esp==wanted_esp && state.count==4);
    CHECK(state.events[0].stage==FM08_AI_BEGIN && state.events[0].kind==FM08_AI_SCREEN);
    CHECK(state.events[1].stage==FM08_AI_BEGIN && state.events[1].kind==FM08_AI_PENDING);
    CHECK(state.events[2].stage==FM08_AI_RETURN && state.events[2].attempt==state.events[1].attempt);
    CHECK(state.events[3].stage==FM08_AI_RETURN && state.events[3].attempt==state.events[0].attempt);
    CHECK(state.events[0].attempt!=state.events[1].attempt && state.invalid==0);
    CHECK(state.events[3].raw_result==0x12AB0064u && actual_output[7]==0x12AB0064u);
    b.pending_target=cancelled_pending_target;fm08_ai_wrapper_bind(&b);
    kind=2;invoke();
    CHECK(actual_esp==wanted_esp && state.count==6 && *(uint32_t *)(pending+4)==0);
    CHECK(state.events[5].stage==FM08_AI_RETURN && state.events[5].raw_result==0x12340000u);
    CHECK(state.events[5].context.context_pointer==(uint32_t)pending && state.invalid==0);
    fm08_ai_initialize(&state,1);generation=1;b.screen_target=generation_change_target;
    fm08_ai_wrapper_bind(&b);kind=1;invoke();
    CHECK(actual_esp==wanted_esp && generation==2 && state.count==1);
    CHECK(state.events[0].stage==FM08_AI_BEGIN && actual_output[7]==0x12340064u);
    printf("PASS %u owned wrapper/resolver assertions; no FM installation or live ABI claim\n",checks);
    return 0;
}
