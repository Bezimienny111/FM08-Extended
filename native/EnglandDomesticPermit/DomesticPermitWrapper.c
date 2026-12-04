#include "DomesticPermitWrapper.h"
#include <intrin.h>
#include <limits.h>
#include <string.h>

static fm08_domestic_permit_binding binding;
static fm08_permit_raw_target original_target;
static int enabled;
__declspec(dllexport) fm08_domestic_permit_counts fm08_domestic_permit_diagnostics;
#define counts fm08_domestic_permit_diagnostics
static void count(volatile LONG *value)
{
    if(*value<LONG_MAX && InterlockedIncrement(value)<0)InterlockedExchange(value,LONG_MAX);
}
int fm08_domestic_permit_wrapper_bind(const fm08_domestic_permit_binding *b,
    fm08_permit_raw_target original,int on)
{
    if(!original || (on && !b))return 0;
    if(b)binding=*b;else memset(&binding,0,sizeof(binding));
    original_target=original;enabled=on?1:0;memset(&counts,0,sizeof(counts));return 1;
}
const fm08_domestic_permit_counts *fm08_domestic_permit_wrapper_counts(void){return &counts;}
static void sample(const fm08_domestic_permit_view *v,int result)
{
    if(InterlockedCompareExchange(&counts.sample_lock,1,0)!=0)return;
    counts.generation=*binding.generation;counts.packed_date=*binding.packed_date;
    counts.person_uid=v->person_uid;counts.owner_uid=v->contract_owner_uid;
    counts.buyer_uid=v->buyer_uid;counts.decision=result;
    ++counts.sample_serial;InterlockedExchange(&counts.sample_lock,0);
}
static int __cdecl decide(const uint32_t *saved)
{
    fm08_domestic_permit_view view;int result=0,policy,leased=0;unsigned long error=__readfsdword(0x34);
    __try{
        if(!enabled)count(&counts.deferred);
        else{
            if(binding.enter){
                if(!binding.leave || !binding.enter()){count(&counts.unresolved);return 0;}
                leased=1;
            }
            if(!fm08_domestic_permit_resolve(&binding,(const void *)saved[1],
                (const void *)(saved+9),(const void *)saved[6],&view))count(&counts.unresolved);
            else{
                policy=fm08_domestic_permit_policy(1,&view);sample(&view,policy);
                if(policy==FM08_PERMIT_APPROVE_DECISION){count(&counts.approved);result=1;}
                else if(policy==FM08_PERMIT_DEFER_NATIVE)count(&counts.deferred);
                else count(&counts.unresolved);
            }
        }
    }__finally{if(leased)binding.leave();__writefsdword(0x34,error);}
    return result;
}
/* PUSHAD frame: EDI0, ESI4, EBP8, savedESP12, EBX16, EDX20, ECX24,
 * EAX28, flags32, original return36, native args40..52. Preserve all state
 * around resolution. Deferred calls tail-jump into the unmodified evaluator,
 * with its ORIGINAL return address/ECX/args/ESI and no rewritten native stack. */
__declspec(naked) void fm08_domestic_permit_decision_wrapper(void)
{
    __asm{
        pushfd
        pushad
        mov ebp,esp
        sub esp,528
        and esp,0FFFFFFF0h
        fxsave [esp]
        cld
        push ebp
        call decide
        add esp,4
        test eax,eax
        jz native_path
        mov byte ptr [ebp+28],1
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        ret 16
    native_path:
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        jmp dword ptr original_target
    }
}
