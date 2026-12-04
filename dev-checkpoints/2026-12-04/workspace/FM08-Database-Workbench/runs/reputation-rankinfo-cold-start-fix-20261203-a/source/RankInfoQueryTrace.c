#include "RankInfoQueryTrace.h"
#include <intrin.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
typedef char trace_header80[offsetof(fm08_rank_query_trace_state,samples)==80?1:-1];
typedef char trace_record96[sizeof(fm08_rank_query_sample)==96?1:-1];
fm08_rank_query_trace_state fm08_rankinfo_query_trace;
static fm08_rank_query_trace_binding binding;
static const volatile uint32_t *watch_generation;
static const volatile LONG *watch_phase,*watch_active;
static uint32_t continuation;
static int selected(uint32_t uid){return uid==1301394||uid==1301396||uid==99000001;}
/* Bounded diagnostic increment: contention never makes FM wait indefinitely. */
static void count_drop(volatile LONG *value)
{
    unsigned n;LONG before,next;
    for(n=0;n<16;++n){before=InterlockedCompareExchange(value,0,0);if(before<0||before==LONG_MAX)break;
        next=InterlockedCompareExchange(value,before+1,before);if(next==before)return;}
    InterlockedExchange(&fm08_rankinfo_query_trace.counter_exhausted,1);fm08_rankinfo_query_trace.enabled=0;
}
int __cdecl fm08_rank_query_trace_bind(const fm08_rank_query_trace_binding *b,uint32_t resume)
{
    if(!b||!resume||!b->date||!b->generation||!b->load_thread||!b->epoch||!b->token||!b->phase||!b->active)return 0;
    binding=*b;watch_generation=b->generation;watch_phase=b->phase;watch_active=b->active;continuation=resume;
    memset(&fm08_rankinfo_query_trace,0,sizeof fm08_rankinfo_query_trace);
    fm08_rankinfo_query_trace.abi=1;fm08_rankinfo_query_trace.bytes=sizeof fm08_rankinfo_query_trace;
    fm08_rankinfo_query_trace.capacity=FM08_RANK_TRACE_CAPACITY;fm08_rankinfo_query_trace.window_budget=FM08_RANK_TRACE_BUDGET;
    fm08_rankinfo_query_trace.generation=UINT_MAX;fm08_rankinfo_query_trace.phase=LONG_MIN;
    fm08_rankinfo_query_trace.remaining=FM08_RANK_TRACE_BUDGET;fm08_rankinfo_query_trace.enabled=1;return 1;
}
void __cdecl fm08_rank_query_trace_observe(const uint32_t *frame)
{
    DWORD last_error=GetLastError();fm08_rank_query_trace_state *s=&fm08_rankinfo_query_trace;
    fm08_rank_query_sample sample;const unsigned char *comp;uint32_t hash=2166136261u,slot,n,i,date;
    LONG generation,phase,active;int held=0;fm08_rank_query_sample *out;
    __try{
        if(!frame||!s->enabled||s->abi!=1||s->bytes!=sizeof *s||s->capacity!=FM08_RANK_TRACE_CAPACITY
            ||s->window_budget!=FM08_RANK_TRACE_BUDGET||!watch_generation||!watch_phase||!watch_active)__leave;
        if(InterlockedCompareExchange(&s->lock,1,0)){count_drop(&s->busy_drops);__leave;}
        held=1;generation=(LONG)*watch_generation;phase=*watch_phase;active=*watch_active;
        if(s->generation!=(uint32_t)generation||s->phase!=phase||s->active!=active){
            s->generation=(uint32_t)generation;s->phase=phase;s->active=active;s->remaining=FM08_RANK_TRACE_BUDGET;
        }
        if(s->remaining<=0)__leave;
        if(s->probes==LONG_MAX||s->selected==LONG_MAX||s->records==LONG_MAX){s->counter_exhausted=1;s->enabled=0;__leave;}
        --s->remaining;++s->probes;if(!s->remaining)++s->limited;
        comp=(const unsigned char *)frame[6];if(!comp)__leave;
        if(!selected(*(const uint32_t *)(comp+0x14)))__leave;
        ++s->selected;memset(&sample,0,sizeof sample);date=*binding.date;
        sample.key[0]=(uint32_t)generation;sample.key[1]=(uint32_t)phase;sample.key[2]=(uint32_t)active;
        sample.key[3]=*binding.load_thread;sample.key[4]=*binding.epoch;sample.key[5]=*binding.token;
        sample.key[6]=__readfsdword(0x24);sample.key[7]=frame[9];sample.key[8]=(uint32_t)comp;
        sample.key[9]=*(const uint32_t *)(comp+0x14);sample.key[10]=*(const unsigned short *)(comp+0xD8);
        sample.key[11]=comp[0xE9];sample.key[12]=*(const uint32_t *)comp;sample.key[13]=frame[10];
        sample.key[14]=(frame[11]?1u:0u)|(frame[12]?2u:0u);
        sample.cached_rows=(uint32_t)(int)(signed char)comp[0x1FC];sample.cached_max=(uint32_t)(int)(signed char)comp[0x204];
        sample.key[15]=(comp[0x1FC]!=0?1u:0u)|((signed char)comp[0x204]>=0?2u:0u);
        sample.row_argument=frame[11];sample.max_argument=frame[12];sample.first_date=sample.last_date=date;
        if(*watch_generation!=(uint32_t)generation||*watch_phase!=phase||*watch_active!=active||*binding.date!=date
            ||*binding.token!=sample.key[5]||*binding.epoch!=sample.key[4]||*binding.load_thread!=sample.key[3]
            ||*(const uint32_t *)comp!=sample.key[12]||*(const uint32_t *)(comp+0x14)!=sample.key[9]
            ||*(const unsigned short *)(comp+0xD8)!=sample.key[10]||comp[0xE9]!=sample.key[11]
            ||(uint32_t)(int)(signed char)comp[0x1FC]!=sample.cached_rows
            ||(uint32_t)(int)(signed char)comp[0x204]!=sample.cached_max){++s->changed;__leave;}
        for(i=0;i<16;++i){hash^=sample.key[i];hash*=16777619u;}
        for(n=0;n<64;++n){
            slot=(hash+n)&(FM08_RANK_TRACE_CAPACITY-1u);out=&s->samples[slot];
            if(!out->version||!memcmp(out->key,sample.key,sizeof sample.key)){
                if(out->version&1){++s->refused;__leave;}
                if(out->version<0||out->version>LONG_MAX-2||out->hits==UINT_MAX){s->counter_exhausted=1;s->enabled=0;__leave;}
                InterlockedIncrement(&out->version);
                if(!out->hits){for(i=0;i<16;++i)out->key[i]=sample.key[i];out->first_date=date;++s->records;}
                ++out->hits;out->last_date=date;out->cached_rows=sample.cached_rows;out->cached_max=sample.cached_max;
                out->row_argument=sample.row_argument;out->max_argument=sample.max_argument;
                MemoryBarrier();InterlockedIncrement(&out->version);__leave;
            }
        }
        ++s->capacity_drops;
    }__except(EXCEPTION_EXECUTE_HANDLER){count_drop(&s->faults);}
    if(held)InterlockedExchange(&s->lock,0);SetLastError(last_error);
}
__declspec(naked) void fm08_rank_query_trace_entry(void)
{
    __asm{
        pushfd
        push eax
        cmp fm08_rankinfo_query_trace.enabled,0
        je skip_observer
        mov eax,watch_generation
        test eax,eax
        jz skip_observer
        mov eax,[eax]
        cmp eax,fm08_rankinfo_query_trace.generation
        jne observe
        mov eax,watch_phase
        test eax,eax
        jz skip_observer
        mov eax,[eax]
        cmp eax,fm08_rankinfo_query_trace.phase
        jne observe
        mov eax,watch_active
        test eax,eax
        jz skip_observer
        mov eax,[eax]
        cmp eax,fm08_rankinfo_query_trace.active
        jne observe
        cmp fm08_rankinfo_query_trace.remaining,0
        jle skip_observer
observe:
        pop eax
        popfd
        pushfd
        pushad
        mov ebp,esp
        sub esp,528
        and esp,0FFFFFFF0h
        fxsave [esp]
        cld
        push ebp
        call fm08_rank_query_trace_observe
        add esp,4
        fxrstor [esp]
        mov esp,ebp
        popad
        popfd
        sub esp,20h
        push ebx
        push ebp
        jmp dword ptr continuation
skip_observer:
        pop eax
        popfd
        sub esp,20h
        push ebx
        push ebp
        jmp dword ptr continuation
    }
}
