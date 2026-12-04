#include "FactoryObserver.h"

/* Uninstalled diagnostic entry. Binding only supplies owned storage and pointers;
 * it does not patch instructions, allocate remote memory or touch a process.
 * Any future installer must pin the EXE and validate 882523=8B46048B4804.
 * A runtime observer is not permission to enable attribute mutation. */
static fm08_newgen_factory_observer *observer;
static const uint32_t *date_pointer;
static uint32_t continuation;
static uint32_t registration_native, resume_883f26, resume_8840d5, resume_8843cd;

void fm08_newgen_factory_observer_bind(fm08_newgen_factory_observer *state,
    const uint32_t *date_address,uint32_t resume)
{
    observer=state; date_pointer=date_address; continuation=resume;
}

void fm08_newgen_registration_bind(uint32_t native, uint32_t first, uint32_t second, uint32_t third)
{
    registration_native=native;
    resume_883f26=first; resume_8840d5=second; resume_8843cd=third;
}

__declspec(naked) void fm08_newgen_factory_observer_entry(void)
{
    __asm {
        pushfd
        pushad
        mov ebp,esp
        sub esp,528
        and esp,0FFFFFFF0h
        fxsave [esp]
        cld
        mov eax,date_pointer
        mov eax,[eax]
        lea edx,[ebp+36]
        // FM tests EBP for the donor route just before this tail.
        push dword ptr [ebp+8]
        push eax
        push edx
        push dword ptr [ebp+4]
        push observer
        call fm08_newgen_factory_observe
        add esp,20
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        // The original two instructions (six bytes) execute exactly once.
        mov eax,[esi+4]
        mov ecx,[eax+4]
        jmp dword ptr continuation
    }
}

/* Replace only the return address. Native registration still receives the
 * original this pointer and three stack arguments and pops all three itself. */
__declspec(naked) static void registration_finished(void)
{
    __asm {
        pushfd
        pushad
        mov ebp,esp
        sub esp,528
        and esp,0FFFFFFF0h
        fxsave [esp]
        cld
        mov eax,date_pointer
        push dword ptr [eax]
        push dword ptr [ebp+4]
        push dword ptr [ebp+48h]
        push dword ptr [ebp+36]
        push observer
        call fm08_newgen_factory_registered
        add esp,20
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        lea esp,[esp+4]
        ret
    }
}

__declspec(naked) static void registered_first(void)
{
    __asm {
        push resume_883f26
        push 883F26h
        jmp registration_finished
    }
}

__declspec(naked) static void registered_second(void)
{
    __asm {
        push resume_8840d5
        push 8840D5h
        jmp registration_finished
    }
}

__declspec(naked) static void registered_third(void)
{
    __asm {
        push resume_8843cd
        push 8843CDh
        jmp registration_finished
    }
}

__declspec(naked) void fm08_newgen_register_first(void)
{
    __asm {
        mov dword ptr [esp],offset registered_first
        jmp dword ptr registration_native
    }
}

__declspec(naked) void fm08_newgen_register_second(void)
{
    __asm {
        mov dword ptr [esp],offset registered_second
        jmp dword ptr registration_native
    }
}

__declspec(naked) void fm08_newgen_register_third(void)
{
    __asm {
        mov dword ptr [esp],offset registered_third
        jmp dword ptr registration_native
    }
}
