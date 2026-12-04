#include "DecisionWrapper.h"
#include <intrin.h>
#include <limits.h>
#include <string.h>
typedef unsigned char byte;
static fm08_ai_wrapper_binding binding;
static fm08_ai_raw_target screen_target,pending_target;
static const byte byte_getter[]={0x8A,0x44,0x24,0x04,0x84,0xC0,0x7C,0x11,0x3A,0x41,0x08,0x7D,0x0C,0x8B,0x49,0x04,0x0F,0xBE,0xC0,0x8B,0x04,0x81,0xC2,0x04,0x00};
void fm08_ai_wrapper_bind(const fm08_ai_wrapper_binding *b)
{
    if(b){binding=*b;screen_target=b->screen_target;pending_target=b->pending_target;}
    else{memset(&binding,0,sizeof(binding));screen_target=NULL;pending_target=NULL;}
}
int fm08_ai_resolve_context(const fm08_ai_wrapper_binding *b,uint32_t kind,
    const void *person,const void *context,const void *screen_team,fm08_ai_context *out)
{
    fm08_ai_context c;const byte *p=(const byte *)person,*team=(const byte *)screen_team;
    uint32_t uid,index,team_uid,generation,date;const byte *holder,*owner,*vt,*getter;
    const byte *const *items;signed char count;
    memset(&c,0,sizeof(c));if(!out)return 0;memset(out,0,sizeof(*out));
    if(!b || !b->collector || !b->packed_date || !b->generation || !b->database
        || !b->person_by_index || !b->team_by_uid || !p || !context)return 0;
    __try{
        generation=*b->generation;date=*b->packed_date;
        if(!generation || b->collector->generation!=generation || !b->collector->enabled)return 0;
        /* Narrow normal PERSON. Other staff/person subclasses are explicitly
         * unsupported; a pointer or player index is not silently treated as UID. */
        if(*(const uint32_t *)p!=0x015AB12C)return 0;
        uid=*(const uint32_t *)(p+0x14);index=*(const uint32_t *)(p+0x18);
        if(!uid || uid>INT_MAX || index>INT_MAX
            || b->person_by_index(b->database,NULL,(int)index)!=p)return 0;
        if(kind==FM08_AI_PENDING){
            /* This exact path is used by8DE890. No low-level contract owner
             * field is guessed, and no arbitrary virtual method is invoked. */
            holder=*(const byte *const *)((const byte *)context+4);if(!holder)return 0;
            owner=*(const byte *const *)(holder+8);if(!owner)return 0;
            count=*(const signed char *)(owner+0x6C);if(count<=0)return 0;
            vt=*(const byte *const *)(owner+0x64);if(!vt)return 0;
            getter=*(const byte *const *)(vt+0x2C);
            if(!getter || memcmp(getter,byte_getter,sizeof(byte_getter)))return 0;
            items=*(const byte *const *const *)(owner+0x68);if(!items)return 0;
            team=items[0];
        }else if(kind!=FM08_AI_SCREEN)return 0;
        if(!team || *(const uint32_t *)team!=0x015A9E0C)return 0;
        team_uid=*(const uint32_t *)(team+0x14);
        if(!team_uid || team_uid>INT_MAX || b->team_by_uid(b->database,NULL,(int)team_uid)!=team)return 0;
        if(*(const uint32_t *)p!=0x015AB12C || *(const uint32_t *)(p+0x14)!=uid
            || *(const uint32_t *)(p+0x18)!=index || *(const uint32_t *)(team+0x14)!=team_uid
            || *b->generation!=generation || *b->packed_date!=date)return 0;
        c.generation=generation;c.thread=__readfsdword(0x24);c.packed_date=date;
        c.person_uid=uid;c.club_uid=team_uid;c.person_pointer=(uint32_t)p;
        c.context_pointer=(uint32_t)context;c.verified_uids=1;*out=c;return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
/* Owned wrapper frame: original PUSHAD base+0, kind+4, attempt+8, lease+12,
 * FXSAVE+16..527, captured canonical context+528..559. Native args are copied
 * below this frame, so the original caller arguments are never rewritten. */
static void __cdecl before(void *frame,uint32_t kind)
{
    byte *f=(byte *)frame;const uint32_t *saved=*(const uint32_t *const *)f;
    fm08_ai_context *c=(fm08_ai_context *)(f+528);
    const void *person=(const void *)saved[10];
    const void *context=(const void *)saved[kind==FM08_AI_SCREEN?12:11];
    const void *team=kind==FM08_AI_SCREEN?(const void *)saved[11]:NULL;
    *(uint32_t *)(f+4)=kind;*(uint32_t *)(f+8)=0;*(uint32_t *)(f+12)=0;
    if(binding.enter){if(!binding.leave || !binding.enter())return;*(uint32_t *)(f+12)=1;}
    if(fm08_ai_resolve_context(&binding,kind,person,context,team,c))
        *(uint32_t *)(f+8)=fm08_ai_begin(binding.collector,kind,c);
}
static void __cdecl after(void *frame,uint32_t result)
{
    const byte *f=(const byte *)frame;uint32_t id=*(const uint32_t *)(f+8);
    const fm08_ai_context *c=(const fm08_ai_context *)(f+528);
    if(id && binding.generation && *binding.generation==c->generation)
        (void)fm08_ai_return(binding.collector,id,*(const uint32_t *)(f+4),c,result);
    if(*(const uint32_t *)(f+12) && binding.leave)binding.leave();
}

/* There is deliberately no patch/install API. Targets must be bound before a
 * future installer enables either entry; no null-target execution is allowed.
 * Both native input state and native output state are preserved independently. */
__declspec(naked) void fm08_ai_screen_wrapper(void)
{
    __asm{
        pushfd
        pushad
        mov ebp,esp
        sub esp,592
        and esp,0FFFFFFF0h
        mov [esp],ebp
        fxsave [esp+16]
        cld
        mov eax,esp
        push 1
        push eax
        call before
        add esp,8
        fxrstor [esp+16]
        mov eax,[esp]
        push dword ptr [eax+76]
        push dword ptr [eax+72]
        push dword ptr [eax+68]
        push dword ptr [eax+64]
        push dword ptr [eax+60]
        push dword ptr [eax+56]
        push dword ptr [eax+52]
        push dword ptr [eax+48]
        push dword ptr [eax+44]
        push dword ptr [eax+40]
        push dword ptr [eax+32]
        popfd
        mov edi,[eax]
        mov esi,[eax+4]
        mov ebp,[eax+8]
        mov ebx,[eax+16]
        mov edx,[eax+20]
        mov ecx,[eax+24]
        mov eax,[eax+28]
        call dword ptr screen_target
        pushfd
        pushad
        mov ebp,esp
        sub esp,528
        and esp,0FFFFFFF0h
        fxsave [esp]
        cld
        lea eax,[ebp+36]
        push dword ptr [ebp+28]
        push eax
        call after
        add esp,8
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        mov esp,[esp]
        lea esp,[esp+36]
        ret 40
    }
}
__declspec(naked) void fm08_ai_pending_wrapper(void)
{
    __asm{
        pushfd
        pushad
        mov ebp,esp
        sub esp,592
        and esp,0FFFFFFF0h
        mov [esp],ebp
        fxsave [esp+16]
        cld
        mov eax,esp
        push 2
        push eax
        call before
        add esp,8
        fxrstor [esp+16]
        mov eax,[esp]
        push dword ptr [eax+44]
        push dword ptr [eax+40]
        push dword ptr [eax+32]
        popfd
        mov edi,[eax]
        mov esi,[eax+4]
        mov ebp,[eax+8]
        mov ebx,[eax+16]
        mov edx,[eax+20]
        mov ecx,[eax+24]
        mov eax,[eax+28]
        call dword ptr pending_target
        pushfd
        pushad
        mov ebp,esp
        sub esp,528
        and esp,0FFFFFFF0h
        fxsave [esp]
        cld
        lea eax,[ebp+36]
        push dword ptr [ebp+28]
        push eax
        call after
        add esp,8
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        mov esp,[esp]
        lea esp,[esp+36]
        ret 8
    }
}
