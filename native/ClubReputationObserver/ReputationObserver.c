#include "ReputationObserver.h"
#include <intrin.h>
#include <limits.h>
#include <string.h>
static fm08_rep_binding binding;
static uint32_t resume_native;

void fm08_rep_initialize(fm08_rep_observer *state, uint32_t generation)
{
    if(!state)return;
    memset(state,0,sizeof(*state));state->abi=FM08_REP_ABI;
    state->bytes=sizeof(*state);state->generation=generation;state->enabled=1;
}
void fm08_rep_bind(const fm08_rep_binding *b,uint32_t continuation)
{
    if(b)binding=*b;else memset(&binding,0,sizeof(binding));
    resume_native=continuation;
}
void __cdecl fm08_rep_observe(const uint32_t *frame)
{
    DWORD last_error=GetLastError();fm08_rep_observer *s=binding.observer;
    fm08_rep_event event;const unsigned char *team;uint32_t generation,date,uid,i;
    LONG serial;int held=0;
    /* A failed observer read is isolated. The original setter still executes
     * outside this handler and retains its own fault behaviour. */
    __try{
        if(!s || !frame || !binding.packed_date || !binding.generation ||
           !binding.load_phase || !binding.load_active) __leave;
        if(s->abi!=FM08_REP_ABI || s->bytes!=sizeof(*s) || !s->enabled) __leave;
        if(*binding.load_phase!=7 || *binding.load_active) __leave;
        if(InterlockedCompareExchange(&s->lock,1,0)){
            InterlockedIncrement(&s->busy_drops);__leave;
        }
        held=1;generation=*binding.generation;date=*binding.packed_date;
        if(!generation || s->generation!=generation){InterlockedIncrement(&s->refused);__leave;}
        if(s->count==LONG_MAX){InterlockedIncrement(&s->exhausted);__leave;}
        memset(&event,0,sizeof(event));team=(const unsigned char *)frame[6];
        if(!team || *(const uint32_t *)team!=FM08_REP_TEAM_VTABLE){
            InterlockedIncrement(&s->refused);__leave;
        }
        uid=*(const uint32_t *)(team+0x14);
        if(!uid || uid>INT_MAX){InterlockedIncrement(&s->refused);__leave;}
        event.generation=generation;event.packed_date=date;event.thread=__readfsdword(0x24);
        event.caller=frame[9];event.team=(uint32_t)team;event.uid=uid;
        event.kind=*(const uint32_t *)(team+0x3c);
        event.raw54=*(const uint32_t *)(team+0x54);event.raw5c=*(const uint32_t *)(team+0x5c);
        event.signed60=*(const signed char *)(team+0x60);
        event.old_reputation=*(const unsigned short *)(team+0x70);
        event.raw_argument=frame[10];event.requested_word=(unsigned short)frame[10];
        __try{for(i=0;i<8;++i){event.stack[i]=frame[9+i];++event.stack_words;}}
        __except(EXCEPTION_EXECUTE_HANDLER){/* Optional stack window may be partial. */}
        if(*binding.generation!=generation || *binding.packed_date!=date ||
           *binding.load_phase!=7 || *binding.load_active ||
           *(const uint32_t *)team!=FM08_REP_TEAM_VTABLE || *(const uint32_t *)(team+0x14)!=uid){
            InterlockedIncrement(&s->refused);__leave;
        }
        serial=s->count+1;
        {
            fm08_rep_event *out=&s->events[((uint32_t)serial-1)%FM08_REP_CAPACITY];
            InterlockedExchange(&out->sequence,0);
            memcpy((unsigned char *)out+sizeof(LONG),(const unsigned char *)&event+sizeof(LONG),sizeof(event)-sizeof(LONG));
            MemoryBarrier();InterlockedExchange(&out->sequence,serial);
            InterlockedExchange(&s->count,serial);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){
        if(held)InterlockedIncrement(&s->refused);
    }
    if(held)InterlockedExchange(&s->lock,0);
    SetLastError(last_error);
}
/* Future installer must pin original EXE and C9CFA0=668B44240466894170C20400.
 * It may displace only the first FIVE bytes. This entry is not installed here. */
__declspec(naked) void fm08_rep_entry(void)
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
        call fm08_rep_observe
        add esp,4
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        mov ax,word ptr [esp+4]
        jmp dword ptr resume_native
    }
}
