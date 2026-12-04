#include "RankInfoQueryTrace.h"
#define main retained_query_checks_main
#include "RankInfoQueryChecks.c"
#undef main

static uint32_t trace_gen,trace_date=131531000,trace_load_thread,trace_epoch,trace_token=17,trace_frame[16];
static LONG trace_phase,trace_active;
static fm08_rank_query_trace_binding trace_binding={&trace_date,&trace_gen,&trace_load_thread,&trace_epoch,&trace_token,&trace_phase,&trace_active};
static uint32_t cpu_host_esp,cpu_expected_esp,cpu_actual_esp,cpu_registers[8],cpu_flags;
static void (*cpu_target)(void);static uint32_t cpu_index,cpu_receiver,cpu_row,cpu_max;
__declspec(align(16)) static unsigned char cpu_host_fx[512],cpu_actual_fx[512];
static unsigned short cpu_control=0x077F;
__declspec(naked) static void cpu_invoke(void)
{
    __asm{
        pushfd
        pushad
        mov cpu_host_esp,esp
        fxsave cpu_host_fx
        mov cpu_expected_esp,esp
        fninit
        fldcw cpu_control
        fld1
        fldpi
        pcmpeqd xmm0,xmm0
        pxor xmm1,xmm1
        push cpu_max
        push cpu_row
        push cpu_index
        mov eax,0abcd1234h
        mov ebx,0bbbbbbbbh
        mov ecx,cpu_receiver
        mov edx,0ddddddddh
        mov esi,011111111h
        mov edi,022222222h
        mov ebp,0eeeeeeeeh
        std
        stc
        call dword ptr cpu_target
        pushfd
        pushad
        mov ebp,esp
        fxsave cpu_actual_fx
        mov esi,ebp
        mov edi,offset cpu_registers
        mov ecx,8
        cld
        rep movsd
        mov eax,[ebp+32]
        mov cpu_flags,eax
        lea eax,[ebp+36]
        mov cpu_actual_esp,eax
        fxrstor cpu_host_fx
        mov esp,cpu_host_esp
        popad
        popfd
        ret
    }
}
static DWORD fault_at(query_fn target)
{
    unsigned char row[16];signed char max;
    __try{target((void *)1,NULL,0,row,&max);}
    __except(EXCEPTION_EXECUTE_HANDLER){return GetExceptionCode();}return 0;
}
static uint32_t trace_hits(void)
{
    uint32_t sum=0,i,count=0;
    for(i=0;i<FM08_RANK_TRACE_CAPACITY;++i){fm08_rank_query_sample *s=&fm08_rankinfo_query_trace.samples[i];
        if(s->version){check(!(s->version&1)&&s->hits>0);sum+=s->hits;++count;}}
    check(count==(uint32_t)fm08_rankinfo_query_trace.records);return sum;
}
static DWORD WINAPI observe_worker(void *unused)
{unsigned i;(void)unused;for(i=0;i<1000;++i)fm08_rank_query_trace_observe(trace_frame);return 0;}
int main(int argc,char **argv)
{
    static const unsigned char miss_tail[]={0x30,0xC0,0x5E,0x5F,0x5D,0x5B,0x83,0xC4,0x20,0xC2,0x0C,0};
    unsigned initial,i,j,cpu_mode,before;unsigned char result[16],original_result[16],expected_fx[512];
    uint32_t expected_registers[8],expected_flags; signed char max,original_max;LONG stress_records,stress_busy;
    HANDLE workers[4];DWORD exitcode;FILE *exported;
    if(argc!=2)return 2;
    if(retained_query_checks_main()!=0)return 1;initial=checks;
    query=(query_fn)code(query_raw,sizeof query_raw,miss_tail,sizeof miss_tail);
    writer=(writer_fn)code(writer_raw,sizeof writer_raw,miss_tail,0);cup=0;reset();
    check(!fm08_rank_query_trace_bind(NULL,(uint32_t)query+5));
    check(fm08_rank_query_trace_bind(&trace_binding,(uint32_t)query+5));
    trace_frame[6]=(uint32_t)hosts[1];trace_frame[9]=0xD7BEEF;trace_frame[10]=9;trace_frame[11]=1;trace_frame[12]=2;
    for(i=0;i<32;++i){SetLastError(0x87654321);fm08_rank_query_trace_observe(trace_frame);check(GetLastError()==0x87654321);}
    check(fm08_rankinfo_query_trace.probes==32&&fm08_rankinfo_query_trace.records==1&&trace_hits()==32);
    trace_gen=1;trace_phase=4;trace_active=1;trace_epoch=2;trace_load_thread=GetCurrentThreadId();
    fm08_rank_query_trace_observe(trace_frame);
    trace_phase=7;trace_active=0;fm08_rank_query_trace_observe(trace_frame);
    trace_frame[6]=(uint32_t)hosts[0];fm08_rank_query_trace_observe(trace_frame);
    check(fm08_rankinfo_query_trace.records==4&&trace_hits()==35);
    /* Constructor-like fields are diagnostic raw evidence,not canonical admission. */
    hosts[0][0xE9]=0;*(unsigned short *)(hosts[0]+0xD8)=0;fm08_rank_query_trace_observe(trace_frame);
    check(fm08_rankinfo_query_trace.records==5);reset();trace_frame[6]=(uint32_t)hosts[1];
    before=(unsigned)fm08_rankinfo_query_trace.records;*(int *)(hosts[1]+0x14)=77;fm08_rank_query_trace_observe(trace_frame);
    check(fm08_rankinfo_query_trace.records==(LONG)before);reset();
    trace_frame[6]=1;fm08_rank_query_trace_observe(trace_frame);check(fm08_rankinfo_query_trace.faults==1&&!fm08_rankinfo_query_trace.lock);
    trace_frame[6]=(uint32_t)hosts[1];fm08_rankinfo_query_trace.lock=1;fm08_rank_query_trace_observe(trace_frame);
    check(fm08_rankinfo_query_trace.busy_drops==1&&fm08_rankinfo_query_trace.lock==1);fm08_rankinfo_query_trace.lock=0;
    /* Same caller/argument shape through the real original prefix and entry.
     * Compare actual return registers/flags/RET12/x87/XMM/MXCSR,not just AL. */
    for(cpu_mode=0;cpu_mode<4;++cpu_mode)for(j=0;j<3;++j){
        reset();trace_gen=1;trace_phase=7;trace_active=0;check(fm08_rank_query_trace_bind(&trace_binding,(uint32_t)query+5));
        cpu_index=cpu_mode==3?(uint32_t)-1:9;cpu_receiver=(uint32_t)hosts[1];
        cpu_row=cpu_mode==3?0:(uint32_t)result;cpu_max=cpu_mode==2?0:(uint32_t)&max;
        memset(result,0x5B,16);max=-7;gets=500;cpu_target=(void (*)(void))query;
        SetLastError(0x98761234);cpu_invoke();check(GetLastError()==0x98761234&&cpu_actual_esp==cpu_expected_esp);
        memcpy(original_result,result,16);original_max=max;memcpy(expected_fx,cpu_actual_fx,512);
        memcpy(expected_registers,cpu_registers,sizeof expected_registers);expected_flags=cpu_flags;
        if(cpu_mode==1)fm08_rankinfo_query_trace.enabled=0;
        memset(result,0x5B,16);max=-7;gets=500;cpu_target=fm08_rank_query_trace_entry;
        SetLastError(0x98761234);cpu_invoke();check(GetLastError()==0x98761234&&cpu_actual_esp==cpu_expected_esp);
        check(!memcmp(result,original_result,16)&&max==original_max&&cpu_flags==expected_flags);
        check(!memcmp(cpu_registers,expected_registers,sizeof expected_registers));
        check(!memcmp(cpu_actual_fx,expected_fx,28));
        for(i=0;i<8;++i)check(!memcmp(cpu_actual_fx+32+i*16,expected_fx+32+i*16,10));
        check(!memcmp(cpu_actual_fx+160,expected_fx+160,128));
    }
    reset();trace_gen=0;trace_phase=0;trace_active=0;check(fm08_rank_query_trace_bind(&trace_binding,(uint32_t)query+5));
    *(int *)(hosts[1]+0x14)=77;
    for(i=0;i<FM08_RANK_TRACE_BUDGET+2;++i)((query_fn)fm08_rank_query_trace_entry)(hosts[1],NULL,9,result,&max);
    check(fm08_rankinfo_query_trace.probes==FM08_RANK_TRACE_BUDGET&&fm08_rankinfo_query_trace.remaining==0&&fm08_rankinfo_query_trace.limited==1);
    check(fm08_rankinfo_query_trace.selected==0&&!memcmp(result,rows[1][9],16));
    trace_gen=1;trace_phase=4;trace_active=1;
    ((query_fn)fm08_rank_query_trace_entry)(hosts[1],NULL,9,result,&max);
    check(fm08_rankinfo_query_trace.probes==FM08_RANK_TRACE_BUDGET+1&&fm08_rankinfo_query_trace.remaining==FM08_RANK_TRACE_BUDGET-1);
    reset();trace_gen=1;trace_phase=4;trace_active=1;trace_frame[6]=(uint32_t)hosts[1];
    check(fm08_rank_query_trace_bind(&trace_binding,(uint32_t)query+5));
    for(i=0;i<FM08_RANK_TRACE_CAPACITY+1;++i){trace_frame[9]=0xD00000+i;fm08_rank_query_trace_observe(trace_frame);}
    check(fm08_rankinfo_query_trace.capacity_drops>0&&!fm08_rankinfo_query_trace.counter_exhausted);
    check(trace_hits()+(uint32_t)fm08_rankinfo_query_trace.capacity_drops==(uint32_t)fm08_rankinfo_query_trace.selected);
    check(fm08_rank_query_trace_bind(&trace_binding,(uint32_t)query+5));trace_frame[9]=0xD7BEEF;
    for(i=0;i<4;++i){workers[i]=CreateThread(NULL,0,observe_worker,NULL,0,NULL);check(workers[i]!=NULL);}
    if(WaitForMultipleObjects(4,workers,TRUE,10000)!=WAIT_OBJECT_0)return 3;
    for(i=0;i<4;++i){check(GetExitCodeThread(workers[i],&exitcode)&&exitcode==0);CloseHandle(workers[i]);}
    check(!fm08_rankinfo_query_trace.lock&&!fm08_rankinfo_query_trace.faults&&!fm08_rankinfo_query_trace.changed);
    check(fm08_rankinfo_query_trace.probes+fm08_rankinfo_query_trace.busy_drops==4000);
    check(trace_hits()==(uint32_t)fm08_rankinfo_query_trace.selected);stress_records=fm08_rankinfo_query_trace.selected;stress_busy=fm08_rankinfo_query_trace.busy_drops;
    check(fault_at(query)==EXCEPTION_ACCESS_VIOLATION);
    check(fault_at((query_fn)fm08_rank_query_trace_entry)==EXCEPTION_ACCESS_VIOLATION);
    check(fm08_rankinfo_query_trace.faults==1&&!fm08_rankinfo_query_trace.lock);
    exported=fopen(argv[1],"wb");if(!exported)return 3;
    check(fwrite(&fm08_rankinfo_query_trace,1,sizeof fm08_rankinfo_query_trace,exported)==sizeof fm08_rankinfo_query_trace);fclose(exported);
    VirtualFree((void *)query,0,MEM_RELEASE);VirtualFree((void *)writer,0,MEM_RELEASE);
    printf("{\"Status\":\"%s\",\"TraceChecks\":%u,\"OriginalQueryChecks\":%u,\"CpuComparisons\":12,\"StressAttempts\":4000,\"StressSelected\":%ld,\"StressBusyDrops\":%ld,\"WindowBudget\":%u,\"SampleBytes\":%u,\"TraceBytes\":%u,\"Failures\":%u}\n",
        failures?"FAIL":"PASS_BOUNDED_GETTER_ENTRY_TRACE_CPU_FAULT_AND_QUOTA_NOT_INSTALLED",checks-initial,initial,stress_records,stress_busy,FM08_RANK_TRACE_BUDGET,(unsigned)sizeof(fm08_rank_query_sample),(unsigned)sizeof fm08_rankinfo_query_trace,failures);
    return failures?1:0;
}
