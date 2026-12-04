#include "Fm08UefaHost.h"
#include "Fm08UefaRuntime.h"
#include "Fm08UefaStage.h"
#include "Fm08UefaPrivateInstall.h"
#include "Fm08UefaPrivateTransport.h"
#include "Fm08UefaPrivateLoad.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <stdarg.h>

typedef unsigned char byte;
typedef struct { void **vt; void **data; signed char count; unsigned char capacity; } group;
typedef struct { void **vt; void **data; short count; short capacity; } team_list;
static byte source[5][0x244], objects[8][0x240], team_objects[512][0x30];
static void *old_data[16], *moved_data[16], *team_data[UEFA_QUALIFIER_MAX_TEAMS];
static void *object_vt[1], *group_vt[1], *team_vt[1];
static int checks, allocations, constructors, destroys, unconstructed, fail_alloc, fail_ctor, refuse_append;
static int kinds[8], levels[8], missing_uid, corrupt_uid;
static int marker_missing, marker_wrong;
static int canonical_enabled;
static int allow_annual_teams,annual_reentry,annual_reentries,annual_draw_calls,annual_forecast;
static int allow_packet_teams;
static byte canonical_objects[4][0x240];
static void *dependency_canonical[4];static int dependency_lookup;
static const char *current_check;
static LONG WINAPI owned_exception(EXCEPTION_POINTERS *error)
{
    printf("OWNED_EXCEPTION code=%08lX eip=%08lX access=%08lX last_check=%s\n",
        error->ExceptionRecord->ExceptionCode,error->ContextRecord->Eip,
        error->ExceptionRecord->NumberParameters>1?(unsigned long)error->ExceptionRecord->ExceptionInformation[1]:0,
        current_check?current_check:"before-check");
    printf("module=%08lX stack=%08lX,%08lX,%08lX,%08lX\n",(unsigned long)GetModuleHandleW(L"Fm08UefaDraw.dll"),
        ((unsigned long *)error->ContextRecord->Esp)[0],((unsigned long *)error->ContextRecord->Esp)[1],
        ((unsigned long *)error->ContextRecord->Esp)[2],((unsigned long *)error->ContextRecord->Esp)[3]);
    fflush(stdout);return EXCEPTION_EXECUTE_HANDLER;
}
static const fm08_uefa_runtime_snapshot *load_image;
static const fm08_uefa_runtime_full_snapshot *load_full_image;
static const fm08_uefa_qualifier_metadata *load_metadata;
static int __cdecl annual_draw(void *context,int season,int node,const int *field,int teams,
    int *pairs,int *extra_ties,int *extra_count);
static int load_without_companion;
static unsigned int __cdecl load_token(void){return 338370;}
static unsigned int __cdecl load_date(void){return 0x07D700B4;}
static void __cdecl load_yield(void)
{
    fm08_uefa_private_load_state *s=&fm08_uefa_private_load_control;
    if(s->phase==1)s->begin_decision=1;
    if(s->phase==3){
        if(!load_without_companion){
            if(load_full_image)memcpy(&s->restore,load_full_image,sizeof s->restore);
            else {
                s->restore.abi=2;s->restore.bytes=sizeof s->restore;s->restore.phase_season=2007;
                s->restore.event_sequence=load_image->status.event_sequence;
                memcpy(&s->restore.phase,load_image,sizeof *load_image);
            }
            if(load_metadata)memcpy(&s->qualifying_metadata,load_metadata,sizeof s->qualifying_metadata);
        }
        s->prestate_decision=load_without_companion?2:1;
    }
    if(s->phase==5)s->finish_decision=1;
    if(s->phase==6||s->phase==7)s->finish_decision=2;
}
static void *marker_vt[5];
static void **marker_object = marker_vt;
static int __fastcall fake_marker_uid(void *object, void *unused)
{ (void)unused; return object == &marker_object && !marker_wrong ? 99000001 : 123; }
static void *__fastcall fake_comp_lookup(void *database, void *unused, int uid)
{
    static const int uids[4]={1301394,1301396,1301398,99000001};
    int i;
    (void)unused;
    if(dependency_lookup&&database==(void *)0x123400){for(i=0;i<4;++i)if(uid==uids[i])return dependency_canonical[i];return NULL;}
    if(canonical_enabled&&database==(void *)0x123400){for(i=0;i<4;++i)if(uid==uids[i])return canonical_objects[i];return NULL;}
    return database == (void *)0x123400 && uid == 99000001 && !marker_missing ? &marker_object : NULL;
}

#define CHECK(value, message) do { current_check=(message); ++checks; if (!(value)) { printf("FAIL %s\n", message); return 1; } } while (0)
static void __fastcall fake_destroy(void *object, void *unused, int flags)
{
    (void)unused;
    if (!object || flags != 1) { puts("bad destructor ABI"); return; }
    ++destroys;
}
static void *__cdecl fake_alloc(int size)
{
    ++allocations;
    if (size != 0x240 || allocations == fail_alloc) return NULL;
    return objects[allocations - 1];
}
static void __cdecl fake_release(void *object, int size)
{
    if (!object || size != 0x240) return;
    ++unconstructed;
}
static void *__fastcall fake_ctor(void *object, void *unused, int uid, int kind, int level)
{
    (void)unused;
    kinds[constructors] = kind; levels[constructors] = level; ++constructors;
    if (constructors == fail_ctor) return NULL;
    *(void ***)object = object_vt;
    *(int *)((byte *)object + 0x14) = uid;
    *(unsigned short *)((byte *)object + 0xD8) = 2007;
    return object;
}
static void __fastcall fake_group_add(void *array, void *unused, void *address)
{
    group *g = (group *)array;
    (void)unused;
    if (refuse_append) return;
    memcpy(moved_data, g->data, (size_t)g->count * sizeof(void *));
    g->data = moved_data; g->capacity = 16;
    g->data[g->count++] = *(void **)address;
}
static void __fastcall fake_team_add(void *array, void *unused, void *address)
{
    team_list *list = (team_list *)array;
    (void)unused;
    list->data[list->count++] = *(void **)address;
}
static void *__fastcall fake_lookup(void *database, void *unused, int uid)
{
    int i;
    (void)unused;
    if(allow_packet_teams){
        if(database!=(void *)0x123400||uid==missing_uid||uid==corrupt_uid)return NULL;
        for(i=0;i<512;++i)if(*(int *)(team_objects[i]+0x14)==uid)return team_objects[i];
        return NULL;
    }
    if (database != (void *)0x123400 || uid < 1001 || uid > (allow_annual_teams?1512:1108) || uid == missing_uid) return NULL;
    return team_objects[uid == corrupt_uid ? 0 : uid - 1001];
}
static void *__fastcall qualifier_lookup(void *database, void *unused, int uid)
{
    (void)unused;
    if (database != (void *)0x123400 || uid < 1001 || uid >= 1001 + UEFA_QUALIFIER_MAX_TEAMS
        || uid == missing_uid) return NULL;
    return team_objects[uid == corrupt_uid ? (uid == 1001 ? 1 : 0) : uid - 1001];
}

static int qualifier_field_checks(void)
{
    static const int sizes[] = {2, 12, 24, 30, 38, 52, 86, 88, UEFA_QUALIFIER_MAX_TEAMS};
    int uids[UEFA_QUALIFIER_MAX_TEAMS], i, n;
    team_list list;
    missing_uid = corrupt_uid = 0;
    for (i = 0; i < UEFA_QUALIFIER_MAX_TEAMS; ++i) {
        uids[i] = 1001 + UEFA_QUALIFIER_MAX_TEAMS - 1 - i;
        *(int *)(team_objects[i] + 0x14) = 1001 + i;
    }
    list.vt = team_vt; list.data = team_data; list.capacity = UEFA_QUALIFIER_MAX_TEAMS;
    for (i = 0; i < (int)(sizeof sizes / sizeof sizes[0]); ++i) {
        n = sizes[i]; list.count = 0;
        CHECK(fm08_uefa_select_qualifier(&list, (void *)0x123400, qualifier_lookup, uids, n)
            && list.count == n && list.data[0] == team_objects[UEFA_QUALIFIER_MAX_TEAMS-1]
            && list.data[n-1] == team_objects[UEFA_QUALIFIER_MAX_TEAMS-n],
            "qualifier native ABI preserves whole variable-sized field and exact slot order");
    }
    list.count = 0; missing_uid = 1001;
    CHECK(!fm08_uefa_select_qualifier(&list, (void *)0x123400, qualifier_lookup, uids, UEFA_QUALIFIER_MAX_TEAMS)
        && list.count == 0, "last unresolved qualifier refuses before all native Add calls");
    missing_uid = 0; corrupt_uid = 1001;
    CHECK(!fm08_uefa_select_qualifier(&list, (void *)0x123400, qualifier_lookup, uids, UEFA_QUALIFIER_MAX_TEAMS)
        && list.count == 0, "last mismatched qualifier identity refuses before publication");
    corrupt_uid = 0; uids[UEFA_QUALIFIER_MAX_TEAMS-1] = uids[0];
    CHECK(!fm08_uefa_select_qualifier(&list, (void *)0x123400, qualifier_lookup, uids, UEFA_QUALIFIER_MAX_TEAMS)
        && list.count == 0, "duplicate late qualifier cannot append a partial round");
    uids[UEFA_QUALIFIER_MAX_TEAMS-1] = 1001;
    CHECK(!fm08_uefa_select_qualifier(&list, (void *)0x123400, qualifier_lookup, uids, 87)
        && !fm08_uefa_select_qualifier(&list, (void *)0x123400, qualifier_lookup, uids, 0)
        && !fm08_uefa_select_qualifier(&list, (void *)0x123400, qualifier_lookup, uids, UEFA_QUALIFIER_MAX_TEAMS+2)
        && list.count == 0, "odd empty and oversized qualifier fields refuse without append");
    list.count = 2;
    CHECK(!fm08_uefa_select_qualifier(&list, (void *)0x123400, qualifier_lookup, uids, 24)
        && list.count == 2, "qualifier refuses to append to an existing or played field");
    list.count = 0;
    CHECK(!fm08_uefa_select_entrants(&list, (void *)0x123400, qualifier_lookup, uids, 86)
        && !fm08_uefa_select_knockout(&list, (void *)0x123400, qualifier_lookup, uids, 86)
        && list.count == 0, "variable qualifiers do not weaken league36 or knockout limits");
    return 0;
}
static void reset(group *g, int extras)
{
    static const int uids[5] = {1301394, 1301396, 1301398, 1301397, 150927};
    int i;
    allocations = constructors = destroys = unconstructed = 0;
    fail_alloc = fail_ctor = refuse_append = missing_uid = corrupt_uid = 0;
    canonical_enabled=0;
    memset(objects, 0, sizeof objects); memset(source, 0, sizeof source);
    memset(old_data, 0, sizeof old_data); memset(moved_data, 0, sizeof moved_data);
    object_vt[0] = (void *)fake_destroy; group_vt[0] = (void *)fake_group_add;
    g->vt = group_vt; g->data = old_data; g->count = (signed char)(4 + extras); g->capacity = (unsigned char)(4 + extras);
    for (i = 0; i < g->count; ++i) {
        *(void ***)source[i] = object_vt; *(int *)(source[i] + 0x14) = uids[i];
        memset(source[i] + 0xC8, i + 11, 4); old_data[i] = source[i];
    }
}
static int __fastcall fake_stage(void *node, void *unused)
{ (void)unused; return *(int *)node; }
static int original_calls;
static int completion_calls, discipline_unavailable, reentries;
static int native_result_calls;
static int callback_lock_failures;
static DWORD WINAPI callback_read_state(void *unused)
{
    fm08_uefa_runtime_status current;
    (void)unused; fm08_uefa_runtime_read_status(&current);
    return current.configured ? 0 : 1;
}
static void check_callback_unlocked(void)
{
    HANDLE thread = CreateThread(NULL, 0, callback_read_state, NULL, 0, NULL);
    DWORD code = 1;
    if (!thread) { ++callback_lock_failures; return; }
    if (WaitForSingleObject(thread, 2000) != WAIT_OBJECT_0 || !GetExitCodeThread(thread, &code) || code)
        ++callback_lock_failures;
    CloseHandle(thread);
}
static void *live_league_vt[1], *live_cup_vt[1], *round_vt[12], *round_buffers[1];
static byte live_stage[0x70], live_rules[0xD0], live_rows[36 * 0x50], live_seats[128 * 8];
static byte live_ties[64 * 0x46], live_round[0x60];
static byte result_stats[0x330], result_fixture[0xA0], result_players[2][23 * 0x5C];
static void __fastcall fake_result(void *comp, void *unused, void *stats)
{ (void)comp; (void)unused; (void)stats; ++native_result_calls; check_callback_unlocked(); }
static int __fastcall fake_original(void *comp, void *unused, void *node, void *array)
{ (void)comp; (void)unused; (void)node; (void)array; ++original_calls; check_callback_unlocked(); return 77; }
static int __cdecl fake_discipline(void *comp, int uid, int *points)
{ (void)comp; (void)uid; *points = 0; return !discipline_unavailable; }
static void *__fastcall fake_round_at(void *list, void *unused, int index)
{ (void)unused; return list == live_rules + 0x0C && index == 0 ? live_round : NULL; }
static void __fastcall fake_completed(void *comp, void *unused, void *stage)
{
    team_list list;
    int next;
    (void)unused; ++completion_calls;
    check_callback_unlocked();
    if (!stage) return;
    if(annual_reentry&&((byte *)stage)[0x18]==6&&*(int *)((byte *)comp+0x14)==1301394){
        next=7;list.vt=team_vt;list.data=team_data;list.count=0;list.capacity=128;
        if(fm08_uefa_runtime_collect(comp,NULL,&next,&list)&&list.count==24)++annual_reentries;
        return;
    }
    next = ((byte *)stage)[0x18] + 1;
    if (next > 5) return;
    list.vt = team_vt; list.data = team_data; list.count = 0; list.capacity = 36;
    if (fm08_uefa_runtime_collect(comp, NULL, &next, &list)) ++reentries;
}

static int write_image(const char *directory, const char *name, const fm08_uefa_runtime_snapshot *image)
{
    char path[MAX_PATH]; HANDLE file; DWORD written = 0; int ok;
    if (!directory) return 1;
    if (snprintf(path, sizeof path, "%s\\%s", directory, name) < 0) return 0;
    file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    ok = WriteFile(file, image, sizeof *image, &written, NULL) && written == sizeof *image && FlushFileBuffers(file);
    CloseHandle(file); return ok;
}
static int write_full_image(const char *directory,const char *name,const fm08_uefa_runtime_full_snapshot *image)
{
    char path[MAX_PATH];HANDLE file;DWORD written=0;int ok;
    if(!directory)return 1;
    if(snprintf(path,sizeof path,"%s\\%s",directory,name)<0)return 0;
    file=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return 0;
    ok=WriteFile(file,image,sizeof *image,&written,NULL)&&written==sizeof *image&&FlushFileBuffers(file);
    CloseHandle(file);return ok;
}
static int full_capture_matches(const fm08_uefa_runtime_full_snapshot *image)
{
    unsigned int gate[16]={1,1};const fm08_uefa_private_transport_state *t;
    if(fm08_uefa_private_capture(gate)!=1)return 0;
    t=fm08_uefa_private_transport_address();
    return t->abi==2&&t->bytes==FM08_UEFA_PRIVATE_TRANSPORT_FULL_BYTES&&!t->writing&&t->serial>0&&t->epoch==image->phase.status.world_epoch
        &&t->watermark==image->event_sequence&&gate[10]==image->event_sequence&&!gate[11]
        &&!memcmp(&t->snapshot,image,sizeof *image);
}

static unsigned int guard_decision, guard_df, guard_eax, guard_ecx, guard_edx, guard_esi, guard_flags, guard_path;
static unsigned int guard_stack_before, guard_stack_after;
static __declspec(naked) int __cdecl guard_mock(const void *fixture)
{
    (void)fixture;
    __asm {
        pushfd
        pop ecx
        and ecx, 400h
        mov guard_df, ecx
        mov eax, guard_decision
        mov ecx, 12345678h
        mov edx, 87654321h
        clc
        ret
    }
}
static __declspec(naked) void guard_continuation(void)
{
    __asm {
        mov guard_eax, eax
        mov guard_ecx, ecx
        mov guard_edx, edx
        mov guard_esi, esi
        pushfd
        pop guard_flags
        cld
        ret
    }
}
static __declspec(naked) void guard_single(void)
{
    __asm {
        mov guard_path, 1
        jmp guard_continuation
    }
}
static __declspec(naked) void guard_original(void)
{
    __asm {
        mov guard_path, 2
        jmp guard_continuation
    }
}
static int match_guard_machine_checks(void)
{
    byte fixture[0x84] = {0}, *code;
    unsigned int subgroup = 0x1234ABCD;
    void *fixture_pointer = fixture;
    int decision;
    DWORD old;
    code = (byte *)VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    CHECK(code != NULL, "owned x86 match-guard code allocation");
    CHECK(!fm08_uefa_private_match_guard(code, 34, (const void *)guard_mock, (const void *)guard_single, (const void *)guard_original),
        "match guard refuses a short code buffer");
    CHECK(fm08_uefa_private_match_guard(code, 4096, (const void *)guard_mock, (const void *)guard_single, (const void *)guard_original) == 35
        && VirtualProtect(code, 4096, PAGE_EXECUTE_READ, &old)
        && FlushInstructionCache(GetCurrentProcess(), code, 35), "real35-byte guard prepared in owned test process");
    *(void **)(fixture + 0x5C) = &subgroup;
    for (decision = 0; decision < 2; ++decision) {
        guard_decision = (unsigned int)decision;
        __asm {
            pushad
            mov esi, fixture_pointer
            mov eax, 13DB92h
            mov ecx, 1234h
            mov edx, 5678h
            mov guard_stack_before, esp
            std
            stc
            call code
            mov guard_stack_after, esp
            popad
        }
        CHECK(!guard_df && guard_edx == 0x5678 && guard_esi == (unsigned int)fixture_pointer
            && (guard_flags & 0x401) == 0x401 && guard_stack_before == guard_stack_after,
            "executed guard clears DF for C and restores registers, flags, stack on both continuations");
        CHECK(guard_path == (unsigned int)(decision ? 1 : 2)
            && guard_eax == (decision ? 0x13DB92u : subgroup)
            && guard_ecx == (decision ? 0x1234u : (unsigned int)&subgroup),
            "executed guard chooses exact continuation and replays original MOVs only on passthrough");
    }
    return 0;
}
static unsigned int stage_receiver,stage_xml,stage_unused,stage_original_xml;
static __declspec(naked) int __fastcall stage_guard_mock(void *comp,void *unused,void *xml)
{
    (void)comp;(void)unused;(void)xml;
    __asm {
        mov stage_receiver, ecx
        mov stage_unused, edx
        mov eax, [esp+4]
        mov stage_xml, eax
        pushfd
        pop eax
        and eax, 400h
        mov guard_df, eax
        mov eax, guard_decision
        mov ecx, 12345678h
        mov edx, 87654321h
        clc
        ret 4
    }
}
static __declspec(naked) void stage_guard_original(void)
{
    __asm {
        mov guard_path, 1
        mov guard_eax, eax
        mov guard_ecx, ecx
        mov guard_edx, edx
        mov eax, [esp+4]
        mov stage_original_xml, eax
        pushfd
        pop guard_flags
        ret 4
    }
}
static int stage_guard_machine_checks(void)
{
    byte *code;DWORD old;int decision;
    code=(byte *)VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    CHECK(code!=NULL,"owned x86 stage-guard allocation");
    CHECK(!fm08_uefa_private_stage_guard(code,34,(const void *)stage_guard_mock,(const void *)stage_guard_original),
        "stage guard refuses a short buffer");
    CHECK(fm08_uefa_private_stage_guard(code,4096,(const void *)stage_guard_mock,(const void *)stage_guard_original)==35
        &&VirtualProtect(code,4096,PAGE_EXECUTE_READ,&old)&&FlushInstructionCache(GetCurrentProcess(),code,35),
        "native stage-guard machine code prepared outside FM");
    for(decision=-1;decision<=2;++decision){
        guard_decision=(unsigned int)decision;guard_path=0;stage_original_xml=0;
        __asm {
            pushad
            mov ecx, 1234h
            mov edx, 5678h
            mov eax, 13DB92h
            mov guard_stack_before, esp
            push 0ABCDh
            std
            stc
            call code
            pushfd
            pop guard_flags
            cld
            mov guard_stack_after, esp
            popad
        }
        CHECK(!guard_df&&stage_receiver==0x1234&&stage_xml==0xABCD&&!stage_unused
            &&guard_stack_before==guard_stack_after&&(guard_flags&0x401)==0x401,
            "actual x86 pre-allocation gate preserves RET4 stack and flags; predicate gets receiver/XML with DF clear");
        CHECK(guard_path==(unsigned int)(decision>0)
            &&(decision<=0||(guard_ecx==0x1234&&guard_edx==0x5678&&guard_eax==0x13DB92&&stage_original_xml==0xABCD)),
            "stage creation delegates available/passthrough and defers invalid/wait without invoking native allocator");
    }
    return 0;
}

static int __cdecl annual_draw(void *context,int season,int node,const int *field,int teams,
    int *pairs,int *extra,int *extra_count)
{
    int i;
    if(context!=(void *)0xA110||season!=2008)return 0;
    ++annual_draw_calls;
    for(i=0;i<teams;++i)pairs[i]=field[teams-1-i];
    *extra_count=node==0?2:0;for(i=0;i<*extra_count;++i)extra[i]=i;
    return annual_forecast&&node==7?2:1; // owned deterministic fixture; NOT the production seeded UEFA draw
}
typedef struct { unsigned int value;int calls; } phase_rng_state;
static int phase_random(void *context,int bound)
{
    phase_rng_state *s=(phase_rng_state *)context;++s->calls;s->value=s->value*1664525u+1013904223u;
    return (int)((s->value>>8)%(unsigned int)bound);
}
static int phase_bad_random(void *context,int bound)
{++((phase_rng_state *)context)->calls;return bound;}
static int phase_third_draw_bad_random(void *context,int bound)
{
    phase_rng_state *s=(phase_rng_state *)context;
    // CL and EL consume4*(9-1) callbacks each. Fail the first callback of
    // Conference instead of relying on a country mix now allowed by policy.
    if(s->calls>=64){++s->calls;return bound;}
    return phase_random(context,bound);
}
static char phase_error[1024];
static void phase_log(const char *format,...)
{va_list args;va_start(args,format);vsnprintf(phase_error,sizeof phase_error,format,args);va_end(args);}

// Play the already activated OWNED fixture year through the same native
// result/table/winner callbacks. No test-only mutation of runtime status.
static int complete_owned_phase_year(void)
{
    static fm08_uefa_runtime_full_snapshot frame;
    static const int sizes[5]={16,16,8,4,2};
    team_list list={team_vt,team_data,0,128};int cup,slot,k,t,index,old_reentry=annual_reentry;
    CHECK(fm08_uefa_runtime_export_full(&frame,sizeof frame)&&frame.annual_flags==3,
        "second owned phase year starts from the actual activated annual cohort");
    annual_reentry=0;
    for(cup=0;cup<3;++cup){
        void *owner=objects[cup==2?3:cup];fm08_uefa_runtime_status current;
        for(slot=0;slot<36;++slot)for(k=0;k<(cup==2?6:8);++k){
            int a=frame.phase.phase_seed[cup][slot].uid,b=frame.phase.phase_seed[cup][slot].opponent_uids[k];
            if(a>=b)continue;
            *(void **)(result_fixture+8)=owner;*(void **)(result_fixture+0x1C)=team_objects[a-1001];
            *(void **)(result_fixture+0x28)=team_objects[b-1001];
            fm08_uefa_runtime_result_from_caller(owner,result_stats,FM08_UEFA_RESULT_CALLER);
        }
        memset(live_stage,0,sizeof live_stage);memset(live_rules,0,sizeof live_rules);memset(live_rows,0,sizeof live_rows);
        *(void ***)live_stage=live_league_vt;live_stage[0x20]=1;live_stage[0x38]=36;
        *(void **)(live_stage+0x30)=owner;*(void **)(live_stage+0x34)=live_rows;*(void **)(live_stage+0x3C)=live_rules;
        live_rules[0x0B]=36;live_rules[0x10]=(byte)(cup==2?6:8);
        for(t=0;t<36;++t){
            *(void **)(live_rows+t*0x50)=team_objects[frame.phase.slot_uids[cup][t]-1001];
            live_rows[t*0x50+0x14]=live_rules[0x10];*(short *)(live_rows+t*0x50+0x1E)=live_rules[0x10];
        }
        fm08_uefa_runtime_complete(owner,NULL,live_stage);fm08_uefa_runtime_read_status(&current);
        CHECK(current.completed_stages[cup]&1u,"new phase year completes its own exact card ledger and native table");
        for(k=0;k<5;++k){
            index=k+1;list.count=0;
            CHECK(fm08_uefa_runtime_collect(owner,NULL,&index,&list)&&list.count==sizes[k],
                "second year knockout field comes from that year's actual table and prior winners");
            memset(live_stage,0,sizeof live_stage);memset(live_rules,0,sizeof live_rules);
            memset(live_ties,0,sizeof live_ties);memset(live_seats,0,sizeof live_seats);memset(live_round,0,sizeof live_round);
            *(void ***)live_stage=live_cup_vt;live_stage[0x18]=(byte)index;live_stage[0x20]=1;
            *(void **)(live_stage+0x30)=owner;*(void **)(live_stage+0x34)=live_rules;*(void **)(live_stage+0x38)=live_seats;
            *(short *)(live_stage+0x3C)=(short)sizes[k];*(void **)(live_stage+0x40)=round_buffers;round_buffers[0]=live_ties;
            *(void ***)(live_rules+0x0C)=round_vt;round_vt[11]=(void *)fake_round_at;live_rules[0x14]=1;
            *(short *)(live_round+0x2A)=(short)(sizes[k]/2);
            for(t=0;t<sizes[k];++t)*(void **)(live_seats+t*8)=list.data[t];
            for(t=0;t<sizes[k]/2;++t){*(short *)(live_ties+t*0x46)=(short)(2*t);*(short *)(live_ties+t*0x46+8)=(short)(2*t+1);}
            fm08_uefa_runtime_complete(owner,NULL,live_stage);fm08_uefa_runtime_read_status(&current);
            CHECK(current.completed_stages[cup]&(1u<<index),"second-year native result callback advances each knockout stage once");
            if(k==4){
                fm08_uefa_runtime_final_pair pair={0},sentinel={123,456,789,55};
                void *slots[6]={NULL,NULL,NULL,NULL,NULL,live_stage};
                void *old_stages=*(void **)((byte *)owner+0xD0);byte old_count=((byte *)owner)[0xD4];
                *(void **)((byte *)owner+0xD0)=slots;((byte *)owner)[0xD4]=6;
                CHECK(fm08_uefa_runtime_read_final_pair(owner,&pair)&&pair.season==2008&&pair.epoch==current.world_epoch
                    &&pair.winner==*(int *)((byte *)list.data[0]+0x14)&&pair.runner==*(int *)((byte *)list.data[1]+0x14),
                    "history pair uses actual final winner and opposing finalist for all three cups");
                live_ties[0x10]=1;pair=sentinel;
                CHECK(!fm08_uefa_runtime_read_final_pair(owner,&pair)&&!memcmp(&pair,&sentinel,sizeof pair),
                    "history refuses native final disagreeing with authenticated runtime winner");
                live_ties[0x10]=0;((byte *)owner)[0xD4]=5;pair=sentinel;
                CHECK(!fm08_uefa_runtime_read_final_pair(owner,&pair)&&!memcmp(&pair,&sentinel,sizeof pair),
                    "missing final stage cannot publish historical winner");
                *(void **)((byte *)owner+0xD0)=old_stages;((byte *)owner)[0xD4]=old_count;
            }
        }
    }
    annual_reentry=old_reentry;
    CHECK(fm08_uefa_runtime_export_full(&frame,sizeof frame)&&frame.event_sequence==869
        &&frame.phase.status.event_sequence==414&&frame.retired_events==414,
        "two complete phase years and one annual qualifying cycle retain the continuous869-event watermark");
    return 0;
}

static int annual_host_checks(const char *output,int force_draw_failure,int forecast)
{
    static const int shape[4]={42,10,24,106},fresh[22]={28,10,0,4,4,6,0,12,12,3,0,5,52,54,0,5,0,0,0,29,13,0};
    fm08_uefa_qualifying_state plan,current,before;fm08_uefa_runtime_snapshot old;
    fm08_uefa_qualifier_metadata metadata;
    phase_rng_state qualifier_rng={847u,0};
    static fm08_uefa_runtime_full_snapshot full;
    fm08_uefa_qualifying_node info;team_list list;fm08_uefa_runtime_knockout previous;
    int direct[22][128],i,j,node,uid=1001,index,completed_before,phase[108],field[128],pairs[128],count=0,frozen_rng_calls=0;
    void *comp;
    memset(direct,0,sizeof direct);allow_annual_teams=1;
    for(i=0;i<512;++i)*(int *)(team_objects[i]+0x14)=1001+i;
    for(i=0;i<22;++i)for(j=0;j<fresh[i];++j)direct[i][j]=uid++;
    CHECK(fm08_uefa_runtime_read_knockout(1301394,&previous)&&previous.completed==23,
        "annual fixture reads the verified previous CL titleholder");
    for(i=0;i<22;++i)for(j=0;j<fresh[i];++j)if(direct[i][j]==previous.winners[22]){
        int t=direct[19][0];direct[19][0]=direct[i][j];direct[i][j]=t;i=22;break;
    }
    CHECK(forecast?fm08_uefa_qualifying_init_forecast(2008,shape,&direct[0][0],&plan)
        :fm08_uefa_qualifying_init(2008,shape,&direct[0][0],&plan),"native annual callback fixture initialized from unique direct entrants");
    memset(&metadata,0,sizeof metadata);metadata.abi=1;metadata.bytes=sizeof metadata;metadata.season=2008;
    for(i=0;i<22;++i)for(j=0;j<fresh[i];++j){
        fm08_uefa_qualifier_club *club=&metadata.clubs[metadata.count++];
        club->uid=direct[i][j];club->nation=500+(metadata.count-1)%12;club->order=metadata.count;
        club->coefficient_milli=200000-club->order*100;
    }
    CHECK(fm08_uefa_qualifier_metadata_valid(&plan,&metadata),"complete frozen native metadata binds every direct entrant exactly once");
    if(forecast==2&&output){
        char path[1024];FILE *file;
        snprintf(path,sizeof path,"%s/qualifier-metadata.bin",output);file=fopen(path,"wb");
        CHECK(file&&fwrite(&metadata,sizeof metadata,1,file)==1&&fclose(file)==0,
            "retain exact seeded metadata for an independent full native restore");
    }
    for(i=0;i<3;++i)*(unsigned short *)(objects[i==2?3:i]+0xD8)=2007;
    CHECK(fm08_uefa_runtime_full_snapshot_size()==64372&&fm08_uefa_runtime_export_full(&full,sizeof full)
        &&full.abi==2&&full.phase_season==2007&&full.event_sequence==414&&!full.annual.abi,
        "full ABI2 snapshots preserve completed first-season data before annual preparation");
    CHECK(write_full_image(output,"full-final-2007.bin",&full),"retain exact C32 initial combined image");
    CHECK(!fm08_uefa_runtime_prepare_qualifying(&plan,NULL,NULL),"annual host refuses missing verified draw implementation");
    missing_uid=uid-1;
    CHECK(!fm08_uefa_runtime_prepare_qualifying(&plan,annual_draw,(void *)0xA110)
        &&!fm08_uefa_runtime_read_qualifying(&current,sizeof current),"last unresolved annual entrant cannot partly install next-season state");
    missing_uid=0;
    if(forecast==2){
        fm08_uefa_qualifier_metadata invalid=metadata;invalid.clubs[metadata.count].uid=1;
        CHECK(!fm08_uefa_runtime_prepare_seeded_qualifying(&plan,&invalid,phase_random,&qualifier_rng,phase_log)
            &&!qualifier_rng.calls,"bad unused metadata cannot install a seeded adapter or consume RNG");
        CHECK(fm08_uefa_runtime_prepare_seeded_qualifying(&plan,&metadata,phase_random,&qualifier_rng,phase_log)
            &&fm08_uefa_runtime_prepare_seeded_qualifying(&plan,&metadata,phase_random,&qualifier_rng,phase_log),
            "seeded annual adapter owns the frozen metadata and binds once without drawing");
        invalid=metadata;invalid.clubs[0].nation++;
        CHECK(!fm08_uefa_runtime_prepare_seeded_qualifying(&plan,&invalid,phase_random,&qualifier_rng,phase_log)
            &&!qualifier_rng.calls,"an existing annual adapter cannot be rebound to changed association metadata");
    }else CHECK(fm08_uefa_runtime_prepare_qualifying(&plan,annual_draw,(void *)0xA110)
        &&fm08_uefa_runtime_prepare_qualifying(&plan,annual_draw,(void *)0xA110),"annual plan staged once after all three old finals");
    CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.phase_season==2007&&full.annual.season==2008
        &&full.event_sequence==415&&!full.annual_flags,"prepared next-year qualifiers advance whole-world state without changing completed phase year");
    CHECK(write_full_image(output,"full-prepared-2008.bin",&full),"retain full native image before the first qualifying draw");
    CHECK(full_capture_matches(&full),"actual pre-save capture carries old final results plus new annual plan under a single cumulative watermark");
    if(forecast==2)CHECK(!fm08_uefa_runtime_activate_seeded_phases(phase_random,&qualifier_rng,phase_log)
        &&!qualifier_rng.calls,"automatic phase input cannot bypass unfinished qualifying results or spend RNG early");
    memset(&old,0x6A,sizeof old);
    CHECK(!fm08_uefa_runtime_export(&old,sizeof old)&&old.abi==0x6A6A6A6A,
        "legacy phase-only save exporter cannot silently omit active annual qualifying state");
    for(i=0;i<3;++i)*(unsigned short *)(objects[i==2?3:i]+0xD8)=2008;
    list.vt=team_vt;list.data=team_data;list.count=0;list.capacity=128;index=0;
    {
        fm08_uefa_runtime_full_snapshot unchanged;
        fm08_uefa_runtime_status before_gate,after_gate;
        int rng_before=qualifier_rng.calls;
        fm08_uefa_runtime_read_status(&before_gate);
        CHECK(!fm08_uefa_runtime_stage_ready(objects[0],0)
            &&!fm08_uefa_runtime_stage_ready(objects[0],7)
            &&fm08_uefa_runtime_stage_ready(objects[0],6)==1,
            "pre-allocation gate defers old phase and unresolved feeders but admits direct qualifiers");
        CHECK(fm08_uefa_runtime_stage_ready(source[0],6)==-1
            &&fm08_uefa_runtime_stage_ready(objects[0],13)==-1
            &&fm08_uefa_runtime_stage_ready(source[3],0)==2,
            "stage gate refuses foreign UEFA receiver/index and passes untouched competitions");
        fm08_uefa_runtime_read_status(&after_gate);
        CHECK(fm08_uefa_runtime_export_full(&unchanged,sizeof unchanged)
            &&!memcmp(&full,&unchanged,sizeof full)&&!memcmp(&before_gate,&after_gate,sizeof before_gate)
            &&qualifier_rng.calls==rng_before,
            "stage readiness query changes neither runtime image diagnostics nor RNG");
    }
    CHECK(!fm08_uefa_runtime_collect(objects[0],NULL,&index,&list)&&!list.count,
        "new season cannot collect old fixed36 while annual phase solver/reset remains unavailable");
    annual_reentry=1;annual_draw_calls=annual_reentries=0;
    annual_forecast=forecast;
    if(forecast){
        for(node=0;node<19;++node)CHECK(fm08_uefa_runtime_draw_qualifying(node),
            "runtime freezes every qualifying draw before any feeder has a result");
        CHECK((forecast==2?qualifier_rng.calls>0:annual_draw_calls==19)&&fm08_uefa_runtime_read_qualifying(&current,sizeof current)
            &&current.drawn==0x7FFFFu&&!current.completed&&fm08_uefa_qualifying_revision(&current)==19
            &&(forecast==2?fm08_uefa_qualifying_exceptions(&current)!=0:fm08_uefa_qualifying_exceptions(&current)==(1u<<7)),
            "forecast runtime stores all draws and the explicit same-country exception as independent metadata");
        if(forecast==2)CHECK(strstr(phase_error,"EXCEPTION same-country")!=NULL,
            "seeded runtime explicitly logs the approved association fallback instead of silently relaxing it");
        frozen_rng_calls=qualifier_rng.calls;
        before=current;index=7;list.count=0;
        CHECK(!fm08_uefa_runtime_stage_ready(objects[0],index),
            "frozen forecast draw is not permission to construct fixtures with unresolved TEAM sides");
        CHECK(!fm08_uefa_runtime_collect(objects[0],NULL,&index,&list)&&!list.count
            &&fm08_uefa_runtime_read_qualifying(&current,sizeof current)&&!memcmp(&before,&current,sizeof current)
            &&annual_draw_calls==(forecast==2?0:19),"unresolved forecast participants cannot be published as TEAM UIDs or trigger a redraw");
        CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.event_sequence==434
            &&write_full_image(output,"full-predrawn-2008.bin",&full)&&full_capture_matches(&full),
            "pre-save capture preserves forecast pairs and association exception under an unpacked event watermark");
    }
    for(node=0;node<19;++node){
        CHECK(fm08_uefa_runtime_read_qualifying(&current,sizeof current)
            &&fm08_uefa_qualifying_node_info(&current,node,&info),"native annual stage binding remains readable");
        if(!info.teams)continue;
        comp=objects[info.cup==2?3:info.cup];index=info.native_stage;list.count=0;
        CHECK(fm08_uefa_runtime_stage_ready(comp,index)==1,
            "pre-allocation gate admits qualifier only after actual feeder results are known");
        {
            int teams=-7,matches=-9;
            CHECK(fm08_uefa_runtime_qualifying_round_size(comp,index,&teams,&matches)==1
                &&teams==info.teams&&matches==info.teams/2,"ready actual qualifier size is available before native XML/settings allocation without drawing");
            teams=-7;matches=-9;
            CHECK(!fm08_uefa_runtime_qualifying_round_size(comp,0,&teams,&matches)&&teams==-7&&matches==-9,
                "phase query does not invent qualifying numbers or alter output");
        }
        CHECK(fm08_uefa_runtime_collect(comp,NULL,&index,&list)&&list.count==info.teams,
            "actual native runtime collector supplies each ready qualifier field");
        CHECK(fm08_uefa_runtime_read_qualifying(&current,sizeof current),"qualifier draw state published before native stage build");
        before=current;
        list.count=0;
        CHECK(fm08_uefa_runtime_collect(comp,NULL,&index,&list)&&fm08_uefa_runtime_read_qualifying(&current,sizeof current)
            &&!memcmp(&before,&current,sizeof current),"repeat native collect never redraws a qualifying round");
        memset(live_stage,0,sizeof live_stage);memset(live_rules,0,sizeof live_rules);memset(live_ties,0,sizeof live_ties);
        memset(live_seats,0,sizeof live_seats);memset(live_round,0,sizeof live_round);
        *(void ***)live_stage=live_cup_vt;live_stage[0x18]=(byte)index;live_stage[0x20]=1;
        *(void **)(live_stage+0x30)=comp;*(void **)(live_stage+0x34)=live_rules;*(void **)(live_stage+0x38)=live_seats;
        *(short *)(live_stage+0x3C)=(short)info.teams;*(void **)(live_stage+0x40)=round_buffers;round_buffers[0]=live_ties;
        *(void ***)(live_rules+0x0C)=round_vt;round_vt[11]=(void *)fake_round_at;live_rules[0x14]=1;
        *(short *)(live_round+0x2A)=(short)(info.teams/2);
        CHECK(fm08_uefa_qualifying_pair_uids(&current,node,pairs,128)==info.teams,
            "runtime field resolves completed feeder tokens without changing the saved pairs");
        for(i=0;i<info.teams;++i)*(void **)(live_seats+i*8)=team_objects[pairs[i]-1001];
        for(i=0;i<info.teams/2;++i){*(short *)(live_ties+i*0x46)=(short)(2*i);*(short *)(live_ties+i*0x46+8)=(short)(2*i+1);live_ties[i*0x46+0x10]=(byte)(i&1);}
        completed_before=completion_calls;
        fm08_uefa_runtime_complete(comp,NULL,live_stage);
        CHECK(fm08_uefa_runtime_read_qualifying(&current,sizeof current)&&(current.completed&(1u<<node))
            &&completion_calls==completed_before+1,"native completion publishes real decided winners before forwarding generic dependencies");
        before=current;fm08_uefa_runtime_complete(comp,NULL,live_stage);
        CHECK(fm08_uefa_runtime_read_qualifying(&current,sizeof current)&&!memcmp(&before,&current,sizeof current),
            "duplicate native completion does not repeat loser/winner deliveries");
        if(node==0){
            CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.phase_season==2007
                &&full.event_sequence==415+fm08_uefa_qualifying_revision(&current)&&!memcmp(&full.annual,&current,sizeof current),
                "full checkpoint atomically captures qualifying results and dependency-reentrant draws alongside previous finals");
            CHECK(write_full_image(output,"full-mid-qualifying-2008.bin",&full),"retain in-progress annual native checkpoint");
            CHECK(full_capture_matches(&full),"actual pre-save producer atomically captures cross-cup qualifier results and dependency reentry draws");
        }
    }
    CHECK(annual_reentries==2&&annual_draw_calls==(forecast==2?0:19)&&!callback_lock_failures,
        "generic completion can reenter the next qualifying collector after state lock release without owner polling");
    CHECK(forecast!=2||qualifier_rng.calls==frozen_rng_calls,
        "resolved native collection and completion never spend RNG again after all seeded draws were frozen");
    for(i=19;i<22;++i){CHECK(fm08_uefa_qualifying_field(&current,i,field,128)==36,"runtime-completed qualifiers yield three full league-phase fields");memcpy(phase+count,field,sizeof field[0]*36);count+=36;}
    for(i=0;i<108;++i)for(j=0;j<i;++j)if(phase[i]==phase[j]){puts("FAIL duplicate phase qualifier");return 1;}
    CHECK(current.completed==0x7FFFFu,"all19 actual runtime callback paths completed without fixed108 reuse");
    CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.event_sequence==453,
        "all19 qualifier draws and outcomes advance one continuous world watermark");
    CHECK(write_full_image(output,"full-qualified-2008.bin",&full),"retain completed qualifiers before phase transition");
    {
        fm08_uefa_phase_reseed reseed,bad;
        fm08_uefa_runtime_status state;
        fm08_uefa_card_ledger ledger;
        complg_draw_t plans[3],wrong[3];unsigned int header[3];
        phase_rng_state rng={12345u,0};FILE *source_file;char path[1024];int calls,points;
        memset(&reseed,0,sizeof reseed);reseed.abi=1;reseed.season=2008;
        snprintf(path,sizeof path,"%s/draw-input.bin",output);source_file=fopen(path,"rb");
        CHECK(source_file&&fread(header,sizeof header,1,source_file)==1&&header[0]==0x55445257u
            &&header[1]==sizeof(complg_draw_t)&&header[2]==3&&fread(plans,sizeof plans,1,source_file)==1
            &&fgetc(source_file)==EOF&&fclose(source_file)==0,"annual phase renewal uses the pinned three-cup fixture plans");
        for(i=0;i<3;++i){
            plans[i].stage=0;reseed.bracket_decisions[i]=(unsigned int)(17+i);
            CHECK(fm08_uefa_qualifying_field(&current,19+i,field,128)==36,"phase draw uses the actual completed qualifying cohort");
            for(j=0;j<36;++j){
                // Controlled balanced association fixture; UID residues are
                // biased by the deliberate odd/even winner pattern above.
                reseed.teams[i][j].uid=field[j];reseed.teams[i][j].nation=500+j%12;
                reseed.teams[i][j].coefficient_milli=60000-(j==35?34:j)*1000;reseed.teams[i][j].tie_order=j+1;
                if(forecast==2){
                    int m,t;
                    for(m=0;m<metadata.count&&metadata.clubs[m].uid!=field[j];++m){}
                    CHECK(m<metadata.count,"phase metadata uses the frozen qualifier club record");
                    reseed.teams[i][j].nation=metadata.clubs[m].nation;
                    reseed.teams[i][j].coefficient_milli=metadata.clubs[m].coefficient_milli;
                    reseed.teams[i][j].tie_order=1;
                    for(t=0;t<36;++t){int x;for(x=0;x<metadata.count&&metadata.clubs[x].uid!=field[t];++x){}
                        if(x<metadata.count&&metadata.clubs[x].order<metadata.clubs[m].order)++reseed.teams[i][j].tie_order;}
                }
            }
        }
        bad=reseed;bad.teams[2][35].uid=999999;
        CHECK(!fm08_uefa_runtime_activate_phases(&bad,plans,phase_random,&rng,phase_log)&&!rng.calls,
            "invalid last-cup entrant refuses before any RNG consumption or partial phase reset");
        if(forecast==2){
            bad=reseed;bad.teams[2][35].nation++;
            CHECK(!fm08_uefa_runtime_activate_phases(&bad,plans,phase_random,&rng,phase_log)&&!rng.calls,
                "phase draw cannot invent a new association after the seeded qualifiers were frozen");
            bad=reseed;bad.teams[2][35].coefficient_milli++;
            CHECK(!fm08_uefa_runtime_activate_phases(&bad,plans,phase_random,&rng,phase_log)&&!rng.calls,
                "phase draw cannot change a frozen qualifier coefficient before consuming RNG");
        }
        memcpy(wrong,plans,sizeof wrong);wrong[2].plan[0]=(signed char)-wrong[2].plan[0];
        CHECK(!fm08_uefa_runtime_activate_phases(&reseed,wrong,phase_random,&rng,phase_log)&&!rng.calls,
            "matrix differing from the compiled XML plan cannot be used for a new season");
        i=forecast==2?fm08_uefa_runtime_activate_seeded_phases(phase_random,&rng,phase_log)
            :fm08_uefa_runtime_activate_phases(&reseed,plans,
                force_draw_failure?phase_third_draw_bad_random:phase_random,&rng,phase_log);
        if(i&&forecast==2){
            CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.annual_flags==3,
                "automatic seeded activation retains its actual native proposal and bracket coins");
            reseed=full.proposal;
            CHECK(reseed.bracket_decisions[0]<=4095u&&reseed.bracket_decisions[1]<=4095u
                &&reseed.bracket_decisions[2]<=4095u&&rng.calls>=3,
                "all three bracket decisions are drawn once with the trusted RNG after preflight");
        }
        if(force_draw_failure){
            fm08_uefa_runtime_read_status(&state);calls=rng.calls;
            printf("THIRD_DRAW_FAILURE_READBACK result%d error%d rng%d events%u stages%u/%u/%u log=%s\n",
                i,state.last_error,calls,state.event_sequence,state.completed_stages[0],state.completed_stages[1],state.completed_stages[2],phase_error);
            CHECK(!i&&state.last_error==11&&calls==65&&state.event_sequence==414
                &&state.completed_stages[0]==63&&state.completed_stages[1]==63&&state.completed_stages[2]==63,
                "failure of third draw leaves all three old phase books intact after earlier draws ran");
            CHECK(!fm08_uefa_runtime_activate_phases(&reseed,plans,phase_random,&rng,phase_log)&&rng.calls==calls,
                "failed annual draw cannot reroll or consume more RNG on duplicate callbacks");
            for(j=0;j<3;++j)CHECK(fm08_uefa_runtime_read_knockout(j==0?1301394:j==1?1301396:99000001,&previous)
                &&previous.completed==23,"third-cup draw failure preserves every previous final winner chain");
            list.count=0;index=0;
            CHECK(!fm08_uefa_runtime_collect(objects[0],NULL,&index,&list)&&!list.count,
                "failed annual draw cannot expose one new cup alongside two old fields");
            CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.annual_flags==2&&full.event_sequence==454
                &&full.phase_season==2007,"failed solver attempt is persisted without claiming phase activation or resetting old results");
            CHECK(write_full_image(output,"full-failed-draw-2008.bin",&full),"retain failed-draw state for no-reroll load regression");
            CHECK(full_capture_matches(&full),"failed attempted draw is retained by the real pre-save producer without being rerolled");
            annual_reentry=allow_annual_teams=0;return 0;
        }
        if(!i){fm08_uefa_runtime_read_status(&state);printf("PHASE_RENEW_REFUSED error=%d rng=%d holder=%d log=%s\n",state.last_error,rng.calls,previous.winners[22],phase_error);}
        CHECK(i&&rng.calls>0,
            "all three new constrained phase draws commit together after actual qualifier outcomes");
        calls=rng.calls;
        if(forecast==2)CHECK(fm08_uefa_runtime_activate_seeded_phases(phase_random,&rng,phase_log)&&rng.calls==calls,
            "automatic seeded phase activation is idempotent without redrawing bracket coins");
        CHECK(fm08_uefa_runtime_activate_phases(&reseed,plans,phase_random,&rng,phase_log)&&rng.calls==calls,
            "same completed annual phase transition cannot reroll slot assignments");
        fm08_uefa_runtime_read_status(&state);
        CHECK(!state.last_error&&!state.event_sequence&&!state.completed_stages[0]&&!state.completed_stages[1]
            &&!state.completed_stages[2],"new phase books clear old stage masks and match-event counters atomically");
        CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.event_sequence==455&&full.retired_events==414
            &&full.phase_season==2008&&full.annual_flags==3&&full.annual.completed==0x7FFFFu,
            "phase reset keeps an increasing whole-world revision and retains the completed qualifiers");
        CHECK(write_full_image(output,"full-new-phases-2008.bin",&full),"retain exact native ABI2 post-reset dynamic field");
        CHECK(full_capture_matches(&full),"post-reset pre-save capture retains retired results and all completed qualifiers at watermark455");
        for(i=0;i<3;++i){
            const int cup_uid=i==0?1301394:i==1?1301396:99000001;
            comp=objects[i==2?3:i];index=0;list.count=0;
            CHECK(fm08_uefa_runtime_stage_ready(comp,index)==1
                &&!fm08_uefa_runtime_stage_ready(comp,1),
                "new phase becomes constructible after atomic activation while its knockout still waits");
            CHECK(fm08_uefa_runtime_collect(comp,NULL,&index,&list)&&list.count==36,
                "new league-phase collector now supplies freshly drawn actual qualifiers");
            for(j=0;j<36;++j){
                int seen=0,t=*(int *)((byte *)list.data[j]+0x14),z;
                for(z=0;z<36;++z)if(reseed.teams[i][z].uid==t)seen=1;
                CHECK(seen,"new phase slot belongs to that cup's earned qualifying field");
            }
            CHECK(fm08_uefa_runtime_read_cards(cup_uid,&ledger)&&!ledger.count&&!ledger.problem,
                "old season's card events do not survive in the fresh annual phase");
            points=-777;
            CHECK(!fm08_uefa_runtime_discipline(comp,*(int *)((byte *)list.data[0]+0x14),&points)&&points==-777,
                "new season cannot borrow the previous year's complete disciplinary coverage");
        }
        bad=reseed;bad.teams[0][0].coefficient_milli++;
        CHECK(!fm08_uefa_runtime_activate_phases(&bad,plans,phase_random,&rng,phase_log)&&rng.calls==calls,
            "changed metadata cannot replace an already frozen annual phase transition");
        if(forecast==2){
            static fm08_uefa_runtime_full_snapshot before_handoff,after_handoff;
            fm08_uefa_qualifying_state next_plan,tampered;
            fm08_uefa_qualifier_metadata next_metadata=metadata;
            int remove=0,removed,holder[3],before_rng=qualifier_rng.calls;
            CHECK(!fm08_uefa_runtime_acknowledge_qualifying(&current,sizeof current,full.phase.status.world_epoch,455),
                "qualifier history cannot retire while the current year's phases have not finished");
            if(complete_owned_phase_year())return 1;
            CHECK(fm08_uefa_runtime_export_full(&before_handoff,sizeof before_handoff)
                &&fm08_uefa_runtime_read_qualifying(&current,sizeof current),"retain the exact completed annual book before next-year handoff");
            CHECK(write_full_image(output,"full-next-finals-2008.bin",&before_handoff),"retain closed second-year phase and qualifying history before retirement");
            for(i=0;i<3;++i)holder[i]=before_handoff.phase.knockout[i].winners[22];
            while(remove<fresh[0]&&(direct[0][remove]==holder[0]||direct[0][remove]==holder[1]||direct[0][remove]==holder[2]))++remove;
            CHECK(remove<fresh[0],"owned next year changes a non-titleholder entrant");
            removed=direct[0][remove];direct[0][remove]=1500;
            CHECK(fm08_uefa_qualifying_init_forecast(2009,shape,&direct[0][0],&next_plan),
                "a distinct2009 country allocation is a fresh qualifying graph");
            next_metadata.season=2009;
            for(i=0;i<next_metadata.count;++i)if(next_metadata.clubs[i].uid==removed)next_metadata.clubs[i].uid=1500;
            CHECK(!fm08_uefa_runtime_prepare_seeded_qualifying(&next_plan,&next_metadata,phase_random,&qualifier_rng,phase_log)
                &&qualifier_rng.calls==before_rng,"next annual allocation waits for the managed history receipt without consuming RNG");
            tampered=current;tampered.winners[0][0]=999999;
            CHECK(!fm08_uefa_runtime_acknowledge_qualifying(&tampered,sizeof tampered,before_handoff.phase.status.world_epoch,869)
                &&!fm08_uefa_runtime_acknowledge_qualifying(&current,sizeof current,before_handoff.phase.status.world_epoch+1,869)
                &&!fm08_uefa_runtime_acknowledge_qualifying(&current,sizeof current,before_handoff.phase.status.world_epoch,870),
                "history acknowledgement binds exact prior pairs/results, current lifecycle and cumulative watermark");
            CHECK(fm08_uefa_runtime_acknowledge_qualifying(&current,sizeof current,before_handoff.phase.status.world_epoch,869),
                "managed owner can acknowledge the exact closed2008 annual book after all three finals");
            missing_uid=1500;
            CHECK(!fm08_uefa_runtime_prepare_seeded_qualifying(&next_plan,&next_metadata,phase_random,&qualifier_rng,phase_log)
                &&fm08_uefa_runtime_export_full(&after_handoff,sizeof after_handoff)
                &&!memcmp(&before_handoff,&after_handoff,sizeof after_handoff),
                "missing new entrant cannot retire prior history or partly replace an acknowledged annual plan");
            missing_uid=0;
            CHECK(fm08_uefa_runtime_prepare_seeded_qualifying(&next_plan,&next_metadata,phase_random,&qualifier_rng,phase_log)
                &&fm08_uefa_runtime_export_full(&after_handoff,sizeof after_handoff)&&after_handoff.retired_events==455
                &&after_handoff.event_sequence==870&&after_handoff.phase_season==2008&&after_handoff.annual.season==2009
                &&!after_handoff.annual_flags&&!memcmp(&before_handoff.phase,&after_handoff.phase,sizeof before_handoff.phase),
                "next year retires only acknowledged qualifying events, preserves2008 finals and stages the changed2009 cohort atomically");
            CHECK(write_full_image(output,"full-next-prepared-2009.bin",&after_handoff)&&full_capture_matches(&after_handoff),
                "the actual save capture includes the second annual transition at monotonic watermark870");
            CHECK(fm08_uefa_runtime_prepare_seeded_qualifying(&next_plan,&next_metadata,phase_random,&qualifier_rng,phase_log)
                &&qualifier_rng.calls==before_rng&&!fm08_uefa_runtime_acknowledge_qualifying(&current,sizeof current,
                    before_handoff.phase.status.world_epoch,869),"repeated plan preparation is idempotent and the old history receipt cannot be replayed");
            CHECK(fm08_uefa_runtime_draw_qualifying(0)&&qualifier_rng.calls>before_rng
                &&fm08_uefa_runtime_export_full(&after_handoff,sizeof after_handoff)&&after_handoff.event_sequence==871
                &&after_handoff.annual.direct[0][remove]==1500,
                "the second annual cycle draws its new field instead of reusing the previous participants");
            CHECK(write_full_image(output,"full-next-drawn-2009.bin",&after_handoff),"retain the first frozen2009 draw for separate-process restore");
        }
    }
    annual_reentry=allow_annual_teams=0;return 0;
}

static int initial_restore_roundtrip(const fm08_uefa_runtime_full_snapshot *saved,
    const fm08_uefa_qualifier_metadata *metadata,phase_rng_state *rng,group *g)
{
    static fm08_uefa_runtime_full_snapshot bad,again;
    fm08_uefa_runtime_status state;unsigned int epoch;int i,calls=rng->calls;
    fm08_uefa_runtime_read_status(&state);epoch=state.world_epoch+1;
    CHECK(fm08_uefa_runtime_begin_world((void *)0x123400,epoch),"initial World restore starts new paused epoch");
    CHECK(!fm08_uefa_runtime_enable_initial_qualifying(),"load lifecycle cannot masquerade as fresh NEW-career enable");
    CHECK(!fm08_uefa_runtime_prepare_restore_full(saved,sizeof *saved,epoch,annual_draw,(void *)0xA110)
        &&!fm08_uefa_runtime_prepare_restore_seeded(saved,sizeof *saved,epoch,metadata,phase_random,rng,phase_log),
        "ordinary Full2 restore channels refuse initial flags4/6");
    memcpy(&bad,saved,sizeof bad);bad.annual_flags=5;
    CHECK(!fm08_uefa_runtime_prepare_restore_initial(&bad,sizeof bad,epoch,metadata,phase_random,rng,phase_log),
        "initial restore rejects impossible active+pending flags");
    memcpy(&bad,saved,sizeof bad);bad.phase.status.completed_stages[0]=63;
    CHECK(!fm08_uefa_runtime_prepare_restore_initial(&bad,sizeof bad,epoch,metadata,phase_random,rng,phase_log),
        "initial restore cannot smuggle old phase finals");
    memcpy(&bad,saved,sizeof bad);bad.retired_events++;
    if((saved->annual_flags&5u)==4u)bad.event_sequence++;
    CHECK(!fm08_uefa_runtime_prepare_restore_initial(&bad,sizeof bad,epoch,metadata,phase_random,rng,phase_log),
        "pending restore forbids retired events; active provenance still enforces event arithmetic");
    memcpy(&bad,saved,sizeof bad);bad.proposal.teams[0][0].uid=-1;
    CHECK(!fm08_uefa_runtime_prepare_restore_initial(&bad,sizeof bad,epoch,metadata,phase_random,rng,phase_log),
        "initial restore rejects absent or foreign retained CL titleholder");
    if(saved->annual.abi&&saved->annual_flags==4){
        memcpy(&bad,saved,sizeof bad);bad.proposal.teams[0][0].coefficient_milli=1;
        CHECK(!fm08_uefa_runtime_prepare_restore_initial(&bad,sizeof bad,epoch,metadata,phase_random,rng,phase_log),
            "minimal pending proposal cannot hide coefficient data");
        memcpy(&bad,saved,sizeof bad);bad.plans[2].uid=99000001;
        CHECK(!fm08_uefa_runtime_prepare_restore_initial(&bad,sizeof bad,epoch,metadata,phase_random,rng,phase_log),
            "minimal pending proposal requires zero plans");
    }
    CHECK(!fm08_uefa_runtime_prepare_restore_initial(saved,sizeof *saved,epoch-1,metadata,phase_random,rng,phase_log),
        "initial explicit route still requires current paused lifecycle epoch");
    CHECK(fm08_uefa_runtime_prepare_restore_initial(saved,sizeof *saved,epoch,metadata,phase_random,rng,phase_log)
        &&rng->calls==calls&&!fm08_uefa_runtime_ready(),"explicit initial restore stages exact book without RNG");
    reset(g,0);fm08_uefa_runtime_setup(g);
    for(i=0;i<3;++i)*(unsigned short *)(objects[i==2?3:i]+0xD8)=(unsigned short)saved->phase_season;
    CHECK(fm08_uefa_runtime_finish_load(epoch,saved->event_sequence)&&fm08_uefa_runtime_ready(),
        "authenticated pending World resumes only after reconstructed canonical cups");
    CHECK(fm08_uefa_runtime_export_full(&again,sizeof again)&&again.annual_flags==saved->annual_flags
        &&again.event_sequence==saved->event_sequence&&again.phase.status.world_epoch==epoch
        &&!memcmp(&again.annual,&saved->annual,sizeof again.annual)
        &&!memcmp(&again.proposal,&saved->proposal,sizeof again.proposal)
        &&!memcmp(again.plans,saved->plans,sizeof again.plans)&&again.retired_events==saved->retired_events,
        "initial pending/attempted roundtrip preserves all frozen inputs and progression");
    CHECK(fm08_uefa_runtime_stage_ready(objects[0],0)==((saved->annual_flags&5u)==4u?0:1)
        &&!fm08_uefa_runtime_export(&again.phase,sizeof again.phase),
        "restored provenance distinguishes pending and active phase0, blocks phase-only downgrade");
    return 0;
}
static int initial_host_checks(const char *output,int fail_phase,group *g,int pristine)
{
    static const int shape[4]={42,10,24,106},fresh[22]={28,10,0,4,4,6,0,12,12,3,0,5,52,54,0,5,0,0,0,29,13,0};
    static fm08_uefa_runtime_full_snapshot full,before,after;
    static fm08_uefa_qualifier_metadata metadata,wrong_metadata;
    fm08_uefa_qualifying_state plan,current,wrong_plan;
    fm08_uefa_qualifying_node info;phase_rng_state rng={847u,0};
    team_list list={team_vt,team_data,0,128};int direct[22][128],pairs[128],field[36];
    int i,j,c,node,uid=1001,holder,index,calls;char path[1024];FILE *file;
    allow_annual_teams=1;for(i=0;i<512;++i)*(int *)(team_objects[i]+0x14)=1001+i;
    CHECK(!fm08_uefa_runtime_enable_initial_qualifying(),"initial enable is closed after setup consumers");
    if(pristine){
        CHECK(fm08_uefa_runtime_initial_source_pending(),"unpublished untouched first owner defers SuperCup source");
        for(c=0;c<3;++c)*(unsigned short *)(objects[c==2?3:c]+0xD8)=0;
        CHECK(fm08_uefa_runtime_initial_source_pending(),"constructor years do not determine source readiness");
        CHECK(!fm08_uefa_runtime_export_full(&full,sizeof full),"unbound startup still refuses a fictitious full season");
        *(int *)(objects[0]+0x14)=123456;*(unsigned short *)(objects[1]+0xD8)=2008;
        CHECK(fm08_uefa_runtime_initial_source_pending(),"deferral never dereferences transient constructor identity");
        *(int *)(objects[0]+0x14)=1301394;
        for(c=0;c<3;++c)*(unsigned short *)(objects[c==2?3:c]+0xD8)=2007;
    }else CHECK(!fm08_uefa_runtime_initial_source_pending(),"earlier failed collector probe cannot authorize pristine-source exception");
    CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.annual_flags==4&&!full.annual.abi
        &&!full.event_sequence&&!full.retired_events&&full.phase_season==2007,
        "armed fresh mode exports explicit initial marker without fake old phase events");
    CHECK(write_full_image(output,"initial-pending.bin",&full),"retain actual C32 pending no-plan image");
    CHECK(initial_restore_roundtrip(&full,NULL,&rng,g)==0,"no-plan pending World roundtrip");
    CHECK(!fm08_uefa_runtime_initial_source_pending(),"loaded no-plan world cannot use fresh-source exception");
    CHECK(!fm08_uefa_runtime_stage_ready(objects[0],0)&&!fm08_uefa_runtime_stage_ready(objects[0],6),
        "initial mode blocks both phase0 and qualifiers until authenticated allocation");
    index=0;CHECK(!fm08_uefa_runtime_collect(objects[0],NULL,&index,&list)&&!list.count,
        "collector cannot fall through to placeholder fixed36 in initial mode");
    CHECK(!fm08_uefa_runtime_table(1301394,full.phase.slot_uids[0],0)
        &&!fm08_uefa_runtime_winners(1301394,full.phase.slot_uids[0],8),"pending bootstrap cannot invent phase rank or winners");
    memset(direct,0,sizeof direct);memset(&metadata,0,sizeof metadata);
    for(i=0;i<22;++i)for(j=0;j<fresh[i];++j)direct[i][j]=uid++;
    holder=direct[19][0];
    CHECK(fm08_uefa_qualifying_init_forecast(2007,shape,&direct[0][0],&plan),"first qualifying plan uses actual current COMP year2007");
    metadata.abi=1;metadata.bytes=sizeof metadata;metadata.season=2007;
    for(i=0;i<22;++i)for(j=0;j<fresh[i];++j){
        fm08_uefa_qualifier_club *club=&metadata.clubs[metadata.count++];
        club->uid=direct[i][j];club->nation=500+(metadata.count-1)%12;club->order=metadata.count;
        club->coefficient_milli=200000-club->order*100;
    }
    CHECK(fm08_uefa_runtime_export_full(&before,sizeof before),"retain unchanged pending source before rejected inputs");
    CHECK(!fm08_uefa_runtime_prepare_qualifying(&plan,annual_draw,(void *)0xA110)
        &&!fm08_uefa_runtime_prepare_seeded_qualifying(&plan,&metadata,phase_random,&rng,phase_log),
        "ordinary renewal APIs cannot bypass explicit initial route");
    wrong_plan=plan;wrong_metadata=metadata;wrong_plan.season=2008;wrong_metadata.season=2008;
    CHECK(!fm08_uefa_runtime_prepare_initial_qualifying(&wrong_plan,&wrong_metadata,holder,phase_random,&rng,phase_log),
        "first allocation rejects year+1 rather than requiring year-1 finals");
    CHECK(!fm08_uefa_runtime_prepare_initial_qualifying(&plan,&metadata,direct[0][0],phase_random,&rng,phase_log),
        "CL holder must occupy an authenticated direct league-phase place");
    missing_uid=uid-1;
    CHECK(!fm08_uefa_runtime_prepare_initial_qualifying(&plan,&metadata,holder,phase_random,&rng,phase_log),
        "missing annual TEAM refuses before initial plan commit");missing_uid=0;
    CHECK(!rng.calls&&fm08_uefa_runtime_export_full(&after,sizeof after)&&!memcmp(&before,&after,sizeof before),
        "invalid initial plans cause no state writes or RNG");
    CHECK(fm08_uefa_runtime_prepare_initial_qualifying(&plan,&metadata,holder,phase_random,&rng,phase_log)
        &&fm08_uefa_runtime_prepare_initial_qualifying(&plan,&metadata,holder,phase_random,&rng,phase_log)&&!rng.calls,
        "initial plan binds once without fake finals or drawing early");
    CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.annual_flags==4&&full.event_sequence==1
        &&full.phase_season==full.annual.season&&full.proposal.teams[0][0].uid==holder,
        "prepared initial book and minimal holder proposal have one annual event");
    CHECK(write_full_image(output,"initial-prepared.bin",&full),"retain first prepared current-year plan");
    snprintf(path,sizeof path,"%s/initial-metadata.bin",output);file=fopen(path,"wbx");
    CHECK(file&&fwrite(&metadata,sizeof metadata,1,file)==1&&fclose(file)==0,"retain exact first-season metadata");
    CHECK(initial_restore_roundtrip(&full,&metadata,&rng,g)==0,"prepared initial World roundtrip");
    for(node=0;node<19;++node)CHECK(fm08_uefa_runtime_draw_qualifying(node),"first-season native seeded draw freezes once");
    CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.event_sequence==20&&full.annual.drawn==0x7FFFFu,
        "19 first-season draws persist without any previous-season results");
    CHECK(write_full_image(output,"initial-drawn.bin",&full),"retain forecast pairs before first result");
    calls=rng.calls;
    CHECK(initial_restore_roundtrip(&full,&metadata,&rng,g)==0&&rng.calls==calls,"drawn initial World reload never rerolls");
    for(node=0;node<19;++node){
        void *comp;
        CHECK(fm08_uefa_runtime_read_qualifying(&current,sizeof current)
            &&fm08_uefa_qualifying_node_info(&current,node,&info),"first-year node maps to native sparse stage");
        if(!info.teams)continue;
        comp=objects[info.cup==2?3:info.cup];index=info.native_stage;list.count=0;
        CHECK(fm08_uefa_runtime_stage_ready(comp,index)==1
            &&fm08_uefa_runtime_collect(comp,NULL,&index,&list)&&list.count==info.teams,
            "first-year native qualifier builds only resolved actual TEAM sides");
        CHECK(fm08_uefa_runtime_read_qualifying(&current,sizeof current)
            &&fm08_uefa_qualifying_pair_uids(&current,node,pairs,128)==info.teams,"first-year frozen pairs resolve actual feeder outcomes");
        memset(live_stage,0,sizeof live_stage);memset(live_rules,0,sizeof live_rules);memset(live_ties,0,sizeof live_ties);
        memset(live_seats,0,sizeof live_seats);memset(live_round,0,sizeof live_round);
        *(void ***)live_stage=live_cup_vt;live_stage[0x18]=(byte)index;live_stage[0x20]=1;
        *(void **)(live_stage+0x30)=comp;*(void **)(live_stage+0x34)=live_rules;*(void **)(live_stage+0x38)=live_seats;
        *(short *)(live_stage+0x3C)=(short)info.teams;*(void **)(live_stage+0x40)=round_buffers;round_buffers[0]=live_ties;
        *(void ***)(live_rules+0x0C)=round_vt;round_vt[11]=(void *)fake_round_at;live_rules[0x14]=1;
        *(short *)(live_round+0x2A)=(short)(info.teams/2);
        for(i=0;i<info.teams;++i)*(void **)(live_seats+i*8)=team_objects[pairs[i]-1001];
        for(i=0;i<info.teams/2;++i){*(short *)(live_ties+i*0x46)=(short)(2*i);
            *(short *)(live_ties+i*0x46+8)=(short)(2*i+1);live_ties[i*0x46+0x10]=(byte)(i&1);}
        fm08_uefa_runtime_complete(comp,NULL,live_stage);
        CHECK(fm08_uefa_runtime_read_qualifying(&current,sizeof current)&&(current.completed&(1u<<node)),
            "first-year native completion publishes decided qualifier winners and losers");
        if(node==0){
            CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&write_full_image(output,"initial-partial.bin",&full),
                "retain first-year partial qualification checkpoint");
            CHECK(initial_restore_roundtrip(&full,&metadata,&rng,g)==0,"partial initial book resumes through explicit World route");
        }
    }
    CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.event_sequence==39
        &&full.annual.completed==0x7FFFFu&&full.annual_flags==4&&!full.retired_events,
        "all19 first-year qualifiers finish at39 events with no fake old phase");
    CHECK(write_full_image(output,"initial-qualified.bin",&full),"retain earned cohorts before their first phase draw");
    CHECK(initial_restore_roundtrip(&full,&metadata,&rng,g)==0,"completed initial qualifications survive reload");
    calls=rng.calls;
    if(fail_phase){
        CHECK(!fm08_uefa_runtime_activate_seeded_phases(phase_bad_random,&rng,phase_log)
            &&fm08_uefa_runtime_export_full(&full,sizeof full)&&full.annual_flags==6&&full.event_sequence==40
            &&full.proposal.teams[0][0].uid==holder,"failed first phase draw retains bit6 and original holder");
        CHECK(write_full_image(output,"initial-failed.bin",&full),"retain initial failed attempt without earned phase publication");
        CHECK(initial_restore_roundtrip(&full,&metadata,&rng,g)==0,"failed initial phase draw persists through World reload");
        calls=rng.calls;
        CHECK(!fm08_uefa_runtime_activate_seeded_phases(phase_random,&rng,phase_log)&&rng.calls==calls,
            "loaded initial failed draw is sticky, no reroll");
        return 0;
    }
    CHECK(fm08_uefa_runtime_activate_seeded_phases(phase_random,&rng,phase_log)&&rng.calls>calls,
        "earned first-year36x3 activate normally without old phase finals");
    calls=rng.calls;
    CHECK(fm08_uefa_runtime_export_full(&full,sizeof full)&&full.annual_flags==7&&full.event_sequence==41
        &&!full.retired_events&&full.proposal.teams[0][0].uid==holder,
        "successful activation retains active provenance7 and authenticated proposal holder");
    for(i=0;i<36&&full.phase.slot_uids[0][i]!=holder;++i){}
    CHECK(i<9&&full.phase.slot_uids[0][0]!=holder,
        "holder belongs to first pot; this actual solver fixture proves holder need not occupy physical slot0");
    for(c=0;c<3;++c){
        CHECK(fm08_uefa_qualifying_field(&full.annual,19+c,field,36)==36,"first active field comes from completed qualifiers");
        for(i=0;i<36;++i){for(j=0;j<36&&field[j]!=full.phase.slot_uids[c][i];++j){}
            CHECK(j<36,"every published first-year phase entrant earned its place");}
    }
    CHECK(write_full_image(output,"initial-active.bin",&full),"retain first earned active phase Full2 for World3 interop");
    CHECK(initial_restore_roundtrip(&full,&metadata,&rng,g)==0,"active provenance7 restores using retained holder, not actual slot0");
    CHECK(fm08_uefa_runtime_activate_seeded_phases(phase_random,&rng,phase_log)&&rng.calls==calls,
        "first activation repeats idempotently without RNG or losing original holder");
    CHECK(fm08_uefa_runtime_stage_ready(objects[0],0)==1&&!fm08_uefa_runtime_enable_initial_qualifying(),
        "earned active phase opens phase0 but cannot rearm initial mode");
    // Restore an existing actual normal annual-qualified C32 fixture in the
    // same selected private configuration. This proves future normal renewal
    // activation keeps provenance7 without claiming the fixtures are one FM.
    snprintf(path,sizeof path,"%s/next-qualified-source.bin",output);file=fopen(path,"rb");
    CHECK(file&&fread(&before,sizeof before,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0,
        "read retained normal next-year qualified fixture for selected-mode lifecycle check");
    snprintf(path,sizeof path,"%s/next-metadata-source.bin",output);file=fopen(path,"rb");
    CHECK(file&&fread(&metadata,sizeof metadata,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0,
        "read retained next-year metadata without fabricating coefficients");
    snprintf(path,sizeof path,"%s/legacy-active-source.bin",output);file=fopen(path,"rb");
    CHECK(file&&fread(&after,sizeof after,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0&&after.annual_flags==3,
        "read ordinary historical active3 frame for selected-configuration compatibility");
    {
        fm08_uefa_runtime_status state;unsigned int epoch;
        fm08_uefa_runtime_read_status(&state);epoch=state.world_epoch+1;
        CHECK(fm08_uefa_runtime_begin_world((void *)0x123400,epoch)
            &&fm08_uefa_runtime_prepare_restore_seeded(&after,sizeof after,epoch,&metadata,phase_random,&rng,phase_log),
            "selected configuration accepts a normal active3 historical restore through its ordinary route");
        reset(g,0);fm08_uefa_runtime_setup(g);
        for(c=0;c<3;++c)*(unsigned short *)(objects[c==2?3:c]+0xD8)=(unsigned short)after.phase_season;
        CHECK(fm08_uefa_runtime_finish_load(epoch,after.event_sequence)&&fm08_uefa_runtime_export_full(&full,sizeof full)
            &&full.annual_flags==3&&!memcmp(&full.proposal,&after.proposal,sizeof full.proposal),
            "mode selection never relabels restored historical3 as provenance7 or rewrites its holder");
    }
    {
        fm08_uefa_runtime_status state;unsigned int epoch;
        fm08_uefa_runtime_read_status(&state);epoch=state.world_epoch+1;holder=before.phase.knockout[0].winners[22];
        CHECK(fm08_uefa_runtime_begin_world((void *)0x123400,epoch)
            &&fm08_uefa_runtime_prepare_restore_seeded(&before,sizeof before,epoch,&metadata,phase_random,&rng,phase_log),
            "selected private configuration can restore an ordinary pending annual frame");
        reset(g,0);fm08_uefa_runtime_setup(g);
        for(c=0;c<3;++c)*(unsigned short *)(objects[c==2?3:c]+0xD8)=(unsigned short)before.annual.season;
        CHECK(fm08_uefa_runtime_finish_load(epoch,before.event_sequence),"normal completed qualifiers resume under their actual next COMP year");
    }
    CHECK(fm08_uefa_runtime_activate_seeded_phases(phase_random,&rng,phase_log)
        &&fm08_uefa_runtime_export_full(&full,sizeof full)&&full.annual_flags==7
        &&full.proposal.teams[0][0].uid==holder&&full.retired_events==414&&full.event_sequence==455,
        "selected mode survives renewal/load and future activation retains real holder-first proposal/provenance7");
    CHECK(write_full_image(output,"selected-next-active.bin",&full),"retain actual subsequent selected-mode activation");
    CHECK(initial_restore_roundtrip(&full,&metadata,&rng,g)==0,"subsequent active provenance7 restores all normal retired phase events");
    return 0;
}
static int runtime_checks(const char *mode, const char *output,const char *roundtrip_output,const char *metadata_source,
    const char *receipt_source,const char *next_source,const char *next_metadata_source)
{
    fm08_uefa_runtime_config input;
    fm08_uefa_runtime_status state;
    static fm08_uefa_runtime_snapshot image, partial, restored;
    group g;
    team_list list;
    int i, stage = 0;
    unsigned int save_gate[16] = {1,1};
    fm08_uefa_private_load_api load_api={(void *)0x123400,load_token,load_date,load_yield,annual_draw,(void *)0xA110,NULL,NULL,NULL};
    reset(&g, 0);
    memset(&input, 0, sizeof input);
    input.abi = 4; input.factory.abi = 1;
    input.factory.allocate = fake_alloc; input.factory.release_unconstructed = fake_release;
    input.factory.construct = fake_ctor; input.factory.base_vtable = object_vt;
    input.database = (void *)0x123400; input.team_lookup = fake_lookup;
    input.stage_index = fake_stage; input.original_collector = fake_original;
    input.original_completion = fake_completed; input.discipline = fake_discipline;
    input.league_vtable = live_league_vt; input.cup_vtable = live_cup_vt;
    input.original_result = fake_result;
    input.competition_lookup = fake_comp_lookup; marker_vt[4] = (void *)fake_marker_uid;
    for (i = 0; i < 108; ++i) {
        input.slot_uids[i / 36][i % 36] = 1001 + i;
        *(int *)(team_objects[i] + 0x14) = 1001 + i;
        input.phase_seed[i / 36][i % 36].uid = 1001 + i;
        input.phase_seed[i / 36][i % 36].disciplinary_points = -1;
        input.phase_seed[i / 36][i % 36].coefficient_milli = (i % 36) * 1000;
        input.phase_seed[i / 36][i % 36].coefficient_tie_order = 36 - i % 36;
    }
    for (i = 0; i < 3; ++i) {
        int circle[36], day, k;
        circle[0] = 0; circle[35] = 1;
        for (k = 1; k < 35; ++k) circle[k] = k + 1;
        for (day = 0; day < (i == 2 ? 6 : 8); ++day) {
            int last;
            for (k = 0; k < 18; ++k) {
                int a = circle[k], b = circle[35 - k];
                input.phase_seed[i][a].opponent_uids[day] = 1001 + i * 36 + b;
                input.phase_seed[i][b].opponent_uids[day] = 1001 + i * 36 + a;
            }
            last = circle[35]; for (k = 35; k > 1; --k) circle[k] = circle[k - 1]; circle[1] = last;
        }
    }
    input.slot_uids[2][35] = input.slot_uids[0][0];
    CHECK(!fm08_uefa_runtime_configure(&input), "cross-cup duplicate prevents runtime configuration");
    input.slot_uids[2][35] = 1108;
    CHECK(!fm08_uefa_runtime_enable_initial_qualifying(),"unconfigured runtime cannot arm initial NEW-career mode");
    CHECK(fm08_uefa_runtime_configure(&input), "one owned copy of valid three-cup configuration");
    if(!strncmp(mode,"initial-",8))CHECK(fm08_uefa_runtime_enable_initial_qualifying()
        &&fm08_uefa_runtime_enable_initial_qualifying(),"trusted initial mode arms only before setup/consumer boundary");
    CHECK(!fm08_uefa_runtime_configure(&input), "runtime cannot be rebound under native objects");
    input.slot_uids[0][0] = -1;
    list.vt = team_vt; list.data = team_data; list.count = 0; list.capacity = 36;
    if(strcmp(mode,"initial-bootstrap"))CHECK(!fm08_uefa_runtime_collect(source[0], NULL, &stage, &list) && !list.count,
        "modern entries refused before setup boundary");
    else CHECK(!fm08_uefa_runtime_initial_source_pending(),"no deferral before modern setup boundary");
    marker_missing = !strcmp(mode, "classic");
    marker_wrong = !strcmp(mode, "bad-marker");
    if (!strcmp(mode, "missing-team")) missing_uid = 1108;
    if (!strcmp(mode, "wrong-team")) corrupt_uid = 1108;
    fm08_uefa_runtime_setup(&g);
    fm08_uefa_runtime_read_status(&state);
    if(!strcmp(mode,"dependency")){
        static byte dependency_stage[0x48],foreign_copy[0x48];static void *dependency_slots[13];
        const void *candidate;int forwarded;
        dependency_lookup=1;for(i=0;i<4;++i)dependency_canonical[i]=objects[i];
        objects[0][0xE9]=21;objects[1][0xE9]=objects[3][0xE9]=22;
        *(void **)dependency_stage=live_cup_vt;dependency_stage[0x18]=6;dependency_stage[0x20]=1;
        *(void **)(dependency_stage+0x30)=objects[0];dependency_slots[6]=dependency_stage;
        *(void **)(objects[0]+0xD0)=dependency_slots;objects[0][0xD4]=7;
        CHECK(fm08_uefa_runtime_export(&image,sizeof image),"dependency sporting BEFORE");
        candidate=fm08_uefa_completed_dependency(objects[3],dependency_stage,object_vt,live_league_vt,live_cup_vt);
        CHECK(candidate==objects[0],"completed canonical source-stage candidate for another cup");
        CHECK(!fm08_uefa_completed_dependency(objects[0],dependency_stage,object_vt,live_league_vt,live_cup_vt),"own stage never treated as dependency");
        fm08_uefa_runtime_complete(objects[3],NULL,dependency_stage);fm08_uefa_runtime_read_status(&state);
        CHECK(!state.last_error&&completion_calls==1,"foreign completed CL stage forwards Conference native dependency callback");
        CHECK(fm08_uefa_runtime_export(&restored,sizeof restored)&&!state.event_sequence
            &&!memcmp(image.status.completed_stages,state.completed_stages,sizeof state.completed_stages)
            &&!memcmp((byte *)&image+84,(byte *)&restored+84,sizeof image-84),"dependency never changes target sporting rows/bracket/cards/masks/watermark");
        fm08_uefa_runtime_complete(objects[3],NULL,dependency_stage);fm08_uefa_runtime_read_status(&state);
        CHECK(!state.last_error&&completion_calls==2&&!state.event_sequence,"repeat notification forwards without duplicate sporting event");
        forwarded=completion_calls;dependency_stage[0x20]=0;
        fm08_uefa_runtime_complete(objects[3],NULL,dependency_stage);fm08_uefa_runtime_read_status(&state);
        CHECK(state.last_error==3&&completion_calls==forwarded,"unfinished foreign stage rejected");dependency_stage[0x20]=1;
        *(short *)(objects[0]+0xD8)=2008;
        CHECK(!fm08_uefa_completed_dependency(objects[3],dependency_stage,object_vt,live_league_vt,live_cup_vt),"wrong source season rejected");*(short *)(objects[0]+0xD8)=2007;
        memcpy(foreign_copy,dependency_stage,sizeof foreign_copy);
        CHECK(!fm08_uefa_completed_dependency(objects[3],foreign_copy,object_vt,live_league_vt,live_cup_vt),"unowned stage alias rejected");
        dependency_canonical[0]=source[0];fm08_uefa_runtime_complete(objects[3],NULL,dependency_stage);
        CHECK(completion_calls==forwarded,"noncanonical source cannot forward dependency");
        CHECK(!callback_lock_failures,"native dependency callbacks run outside Runtime lock");
        return 0;
    }
    if(!strncmp(mode,"initial-",8))return initial_host_checks(output,!strcmp(mode,"initial-failure"),&g,!strcmp(mode,"initial-bootstrap"));
    CHECK(!fm08_uefa_runtime_enable_initial_qualifying(),"existing setup cannot be reclassified as a fresh first career");
    if(!strcmp(mode,"restore-full")||!strcmp(mode,"restore-seeded")||!strcmp(mode,"restore-receipt")){
        static fm08_uefa_runtime_full_snapshot saved,bad,again;
        static fm08_uefa_runtime_full_snapshot next_frame;
        static fm08_uefa_qualifier_metadata metadata;
        static fm08_uefa_qualifier_metadata next_metadata;
        const unsigned int restore_epoch=17;
        fm08_uefa_qualifying_state q;phase_rng_state rng={12345u,0};FILE *file=output?fopen(output,"rb"):NULL;
        CHECK(file&&fread(&saved,sizeof saved,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0,"read exact new full-frame file in a separate owned process");
        if(!strcmp(mode,"restore-seeded")||!strcmp(mode,"restore-receipt")){
            file=metadata_source?fopen(metadata_source,"rb"):NULL;
            CHECK(file&&fread(&metadata,sizeof metadata,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0
                &&fm08_uefa_qualifier_metadata_valid(&saved.annual,&metadata),"seeded native restore authenticates the complete managed metadata packet");
            load_api.qualifying_draw=NULL;load_api.qualifying_context=NULL;
            load_api.random=phase_random;load_api.random_context=&rng;load_api.log=phase_log;load_metadata=&metadata;
        }
        if(!strcmp(mode,"restore-receipt")&&next_source){
            file=fopen(next_source,"rb");
            CHECK(file&&fread(&next_frame,sizeof next_frame,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0
                &&next_frame.annual.season==saved.annual.season+1&&!fm08_uefa_qualifying_revision(&next_frame.annual),
                "read the separate fresh next-year allocation, not a restored replacement world");
            file=next_metadata_source?fopen(next_metadata_source,"rb"):NULL;
            CHECK(file&&fread(&next_metadata,sizeof next_metadata,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0
                &&fm08_uefa_qualifier_metadata_valid(&next_frame.annual,&next_metadata),"typed next-year metadata covers the exact changed cohort");
        }
        {
            int packet_uids[512],n=0,c,t,z,uid;
            allow_packet_teams=1;memset(team_objects,0,sizeof team_objects);
            for(c=0;c<3;++c)for(t=0;t<36;++t)packet_uids[n++]=saved.phase.slot_uids[c][t];
            if(saved.annual.abi)for(c=0;c<22;++c)for(t=0;t<128;++t){
                uid=saved.annual.direct[c][t];if(!uid)continue;
                for(z=0;z<n&&packet_uids[z]!=uid;++z){}
                if(z<n)continue;
                CHECK(n<512,"full native fixture only allocates its bounded owned TEAM objects");packet_uids[n++]=uid;
            }
            if(next_frame.annual.abi)for(c=0;c<22;++c)for(t=0;t<128;++t){
                uid=next_frame.annual.direct[c][t];if(!uid)continue;
                for(z=0;z<n&&packet_uids[z]!=uid;++z){}
                if(z<n)continue;
                CHECK(n<512,"owned fixture database also retains actual newly allocated clubs");packet_uids[n++]=uid;
            }
            for(t=0;t<n;++t)*(int *)(team_objects[t]+0x14)=packet_uids[t];
        }
        CHECK(fm08_uefa_runtime_begin_world((void *)0x123400,restore_epoch),"combined restore starts at a fresh paused lifecycle boundary");
        CHECK(!fm08_uefa_runtime_prepare_restore_full(&saved,sizeof saved,restore_epoch-1,annual_draw,(void *)0xA110),"saved or stale lifecycle epoch cannot authorize combined restore");
        bad=saved;bad.event_sequence++;
        CHECK(!fm08_uefa_runtime_prepare_restore_full(&bad,sizeof bad,restore_epoch,annual_draw,(void *)0xA110),"full restore rejects corrupt cumulative watermark before any commit");
        bad=saved;bad.phase_season=saved.annual.abi?saved.phase_season+1:2201;
        CHECK(!fm08_uefa_runtime_prepare_restore_full(&bad,sizeof bad,restore_epoch,annual_draw,(void *)0xA110),"full restore rejects mismatched phase and annual years or saved final coverage");
        if(saved.annual.abi){
            bad=saved;bad.annual.revision++;
            CHECK(!fm08_uefa_runtime_prepare_restore_full(&bad,sizeof bad,restore_epoch,annual_draw,(void *)0xA110),"corrupt qualifying progression cannot partially restore the old phase");
            CHECK(!fm08_uefa_runtime_prepare_restore_full(&saved,sizeof saved,restore_epoch,NULL,NULL),"callbacks are trusted fresh input rather than addresses from a saved image");
        }
        if(saved.annual_flags){
            bad=saved;bad.plans[2].plan[0]=(signed char)-bad.plans[2].plan[0];
            CHECK(!fm08_uefa_runtime_prepare_restore_full(&bad,sizeof bad,restore_epoch,annual_draw,(void *)0xA110),"full restore binds frozen phase plans to the compiled XML matrix");
        }
        bad=saved;bad.phase.cards[2].problem=1;
        CHECK(!fm08_uefa_runtime_prepare_restore_full(&bad,sizeof bad,restore_epoch,annual_draw,(void *)0xA110),"late corrupt card ledger rejects combined restore after candidate field validation");
        CHECK((load_metadata?fm08_uefa_runtime_prepare_restore_seeded(&saved,sizeof saved,restore_epoch,&metadata,phase_random,&rng,phase_log)
            :fm08_uefa_runtime_prepare_restore_full(&saved,sizeof saved,restore_epoch,annual_draw,(void *)0xA110))
            &&!fm08_uefa_runtime_ready(),"valid phase and annual state stage together before archive reconstruction");
        CHECK(!fm08_uefa_runtime_export(&restored,sizeof restored),"a fully restored ABI2 world cannot downgrade through the old phase-only exporter");
        CHECK(!fm08_uefa_runtime_prepare_restore_full(&saved,sizeof saved,restore_epoch,annual_draw,(void *)0xA110),"a second restore cannot replace an already staged zero-result new season");
        reset(&g,0);fm08_uefa_runtime_setup(&g);
        for(i=0;i<3;++i)*(unsigned short *)(objects[i==2?3:i]+0xD8)=(unsigned short)saved.phase_season;
        if(saved.annual.abi){
            missing_uid=saved.annual.direct[0][0];
            CHECK(!fm08_uefa_runtime_finish_load(restore_epoch,saved.event_sequence),"missing annual participant after small-database reconstruction prevents gameplay release");
            missing_uid=0;
        }
        CHECK(!fm08_uefa_runtime_finish_load(restore_epoch,saved.event_sequence+1)
            &&fm08_uefa_runtime_finish_load(restore_epoch,saved.event_sequence)&&fm08_uefa_runtime_ready(),"only the matching whole-world watermark releases all reconstructed cups");
        CHECK(fm08_uefa_runtime_export_full(&again,sizeof again)&&again.event_sequence==saved.event_sequence&&again.phase.status.world_epoch==restore_epoch
            &&again.phase_season==saved.phase_season&&again.annual_flags==saved.annual_flags
            &&!memcmp(&again.annual,&saved.annual,sizeof saved.annual)
            &&!memcmp(again.phase.slot_uids,saved.phase.slot_uids,sizeof saved.phase.slot_uids)
            &&!memcmp(again.phase.phase_seed,saved.phase.phase_seed,sizeof saved.phase.phase_seed)
            &&!memcmp(again.phase.cards,saved.phase.cards,sizeof saved.phase.cards)
            &&!memcmp(again.phase.knockout,saved.phase.knockout,sizeof saved.phase.knockout)
            &&!memcmp(&again.proposal,&saved.proposal,sizeof saved.proposal)&&!memcmp(again.plans,saved.plans,sizeof saved.plans),
            "actual C32 full export restore export preserves all annual and dynamic phase data in a fresh world");
        if(saved.annual.abi)CHECK(fm08_uefa_runtime_read_qualifying(&q,sizeof q)&&!memcmp(&q,&saved.annual,sizeof q),"in-progress and completed qualifying rounds survive actual native restore");
        if(saved.annual_flags){
            i=fm08_uefa_runtime_activate_phases(&saved.proposal,saved.plans,phase_random,&rng,phase_log);
            CHECK(i==((saved.annual_flags&1u)!=0)&&!rng.calls,"loading an activated or failed draw cannot redraw or spend RNG again");
        }
        CHECK(write_full_image(roundtrip_output,"full-restored.bin",&again),"retain restored full frame for managed interoperability checks");
        CHECK(full_capture_matches(&again),"fully restored world uses actual ABI2 pre-save producer and matching barrier watermark");
        load_full_image=&saved;
        CHECK(fm08_uefa_private_load_control.abi==3&&fm08_uefa_private_load_control.bytes==99276,
            "native load control declares the complete ABI2 restoration slot");
        CHECK(fm08_uefa_load_begin_with_api(0,&load_api)==1
            &&fm08_uefa_load_open_with_api(L"C:\\Owned\\full-state.fm",L"rb",(void *)1,&load_api)==1
            &&fm08_uefa_private_load_control.expected_events==saved.event_sequence,
            "actual native full-load callbacks preload the exact combined phase and annual state before archive reconstruction");
        reset(&g,0);fm08_uefa_runtime_setup(&g);
        for(i=0;i<3;++i)*(unsigned short *)(objects[i==2?3:i]+0xD8)=(unsigned short)saved.phase_season;
        CHECK(fm08_uefa_load_end_with_api(&load_api)==1&&fm08_uefa_runtime_ready()
            &&fm08_uefa_runtime_export_full(&again,sizeof again)&&again.phase.status.world_epoch==restore_epoch+1
            &&again.event_sequence==saved.event_sequence&&!memcmp(&again.annual,&saved.annual,sizeof saved.annual),
            "native finish-load verifies cumulative state and releases a fresh full-frame world");
        CHECK(write_full_image(roundtrip_output,"full-after-native-load.bin",&again),"retain the actual post-archive current epoch for the managed receipt");
        CHECK(!rng.calls,"metadata staging, native archive reconstruction and load release never draw or seed the RNG");
        if(!strcmp(mode,"restore-receipt")){
            struct { int season;unsigned int epoch,watermark;fm08_uefa_qualifying_state history; } receipt,wrong;
            fm08_uefa_runtime_full_snapshot unchanged;
            file=receipt_source?fopen(receipt_source,"rb"):NULL;
            CHECK(sizeof receipt==25976&&file&&fread(&receipt,sizeof receipt,1,file)==1
                &&fgetc(file)==EOF&&fclose(file)==0,"read exact detached publisher history receipt in the fresh native process");
            CHECK(receipt.season==saved.annual.season&&receipt.epoch==restore_epoch+1&&receipt.watermark==saved.event_sequence,
                "managed receipt targets the actually reconstructed native lifecycle and event watermark");
            wrong=receipt;wrong.epoch--;
            CHECK(!fm08_uefa_runtime_acknowledge_qualifying(&wrong.history,sizeof wrong.history,wrong.epoch,wrong.watermark),
                "a stored-source or earlier native epoch cannot authorize history retirement after load");
            wrong=receipt;wrong.history.winners[0][0]=999999;
            CHECK(!fm08_uefa_runtime_acknowledge_qualifying(&wrong.history,sizeof wrong.history,wrong.epoch,wrong.watermark),
                "native acknowledgement rejects a forged history payload despite matching receipt header");
            CHECK(fm08_uefa_runtime_acknowledge_qualifying(&receipt.history,sizeof receipt.history,receipt.epoch,receipt.watermark)
                &&fm08_uefa_runtime_export_full(&unchanged,sizeof unchanged)&&!memcmp(&unchanged,&again,sizeof again),
                "actual managed publisher receipt authorizes native history retention without changing gameplay state or the watermark");
            if(next_frame.annual.abi){
                CHECK(fm08_uefa_runtime_prepare_seeded_qualifying(&next_frame.annual,&next_metadata,phase_random,&rng,phase_log)
                    &&fm08_uefa_runtime_export_full(&again,sizeof again)&&again.event_sequence==870
                    &&again.annual.season==2009&&again.phase.status.world_epoch==receipt.epoch,
                    "loaded native world accepts the changed next allocation only after the actual publisher receipt");
                CHECK(write_full_image(roundtrip_output,"full-publisher-prepared-2009.bin",&again),"retain the actual post-receipt allocation export");
                CHECK(fm08_uefa_runtime_draw_qualifying(0)&&fm08_uefa_runtime_export_full(&again,sizeof again)
                    &&again.event_sequence==871&&write_full_image(roundtrip_output,"full-publisher-drawn-2009.bin",&again),
                    "post-receipt native draw belongs to the new season and survives its complete export");
            }
        }
        if(load_metadata&&saved.annual.abi){
            fm08_uefa_qualifying_state before_draw,after_draw;int field[128],node,found=0;
            CHECK(fm08_uefa_runtime_read_qualifying(&before_draw,sizeof before_draw),"restored seeded adapter exposes the unchanged saved progression");
            for(node=0;node<19;++node){
                int count;
                if(before_draw.drawn&(1u<<node))continue;
                count=before_draw.abi==2?fm08_uefa_qualifying_forecast_field(&before_draw,node,field,128)
                    :fm08_uefa_qualifying_field(&before_draw,node,field,128);
                if(count<2)continue;
                if(fm08_uefa_qualifying_failed_node(&before_draw)>=0){
                    CHECK(!fm08_uefa_runtime_draw_qualifying(node)&&!rng.calls,
                        "loaded failed qualifying attempt cannot retry through the seeded production-capable adapter");break;
                }
                found=fm08_uefa_runtime_draw_qualifying(node);
                if(!found||!rng.calls){fm08_uefa_runtime_status diagnostic;fm08_uefa_runtime_read_status(&diagnostic);
                    printf("POSTLOAD_DRAW node%d result%d rng%d ABI%u failed%d world%d setup%d ready%d log[%s]\n",node,found,rng.calls,
                        before_draw.abi,fm08_uefa_qualifying_failed_node(&before_draw),diagnostic.world_mode,
                        diagnostic.setup_status,fm08_uefa_runtime_ready(),phase_error);}
                CHECK(found&&rng.calls>0
                    &&fm08_uefa_runtime_read_qualifying(&after_draw,sizeof after_draw)
                    &&(after_draw.drawn&(1u<<node)),"first new draw after native reload uses frozen metadata through the actual seeded runtime adapter");
                found=rng.calls;
                CHECK(fm08_uefa_runtime_draw_qualifying(node)&&rng.calls==found,
                    "repeating that post-load draw cannot spend RNG twice");break;
            }
        }
        load_full_image=NULL;
        return 0;
    }
    if (!strcmp(mode, "restore-file")) {
        FILE *saved = output ? fopen(output, "rb") : NULL;
        CHECK(saved && fread(&image, sizeof image, 1, saved) == 1 && fgetc(saved) == EOF && fclose(saved) == 0,
            "read exact managed-companion transport from an owned new test file");
        CHECK(fm08_uefa_runtime_restore(&image, sizeof image, state.world_epoch)
            && fm08_uefa_runtime_export(&restored, sizeof restored) && restored.status.event_sequence == 414,
            "actual x86 runtime accepts the396-match image restored through managed companion storage");
        CHECK(!memcmp(image.cards, restored.cards, sizeof image.cards)
            && !memcmp(image.knockout, restored.knockout, sizeof image.knockout),
            "native managed native roundtrip preserves all three exact ledgers and final winner chains");
        return 0;
    }
    if (strcmp(mode, "enhanced")&&strcmp(mode,"annual-draw-failure")&&strcmp(mode,"annual-forecast")&&strcmp(mode,"annual-seeded")) {
        CHECK(fm08_uefa_private_capture(save_gate) == (marker_missing ? 2 : 0)
            && !fm08_uefa_private_transport_address()->serial, "classic/rejected world never exports enhanced save data");
        CHECK(!allocations && !constructors && !destroys && g.count == 4 && g.data == old_data,
            "classic or invalid enhanced world cannot mutate the native group");
        if (marker_missing) {
            CHECK(state.world_mode == 1 && !state.last_error, "classic marker absence is not a setup error");
            CHECK(fm08_uefa_runtime_collect(source[0], NULL, &stage, &list) == 77 && original_calls == 1,
                "classic CL collector delegates unchanged exactly once");
            fm08_uefa_runtime_complete(source[0], NULL, NULL);
            CHECK(completion_calls == 1, "classic completion delegates without interpreting modern stages");
        } else {
            CHECK(state.world_mode == 3 && state.last_error == 9, "bad marker or field is a rejected enhanced world");
            CHECK(!fm08_uefa_runtime_collect(source[0], NULL, &stage, &list) && !list.count && !original_calls,
                "incomplete enhanced field never falls back to domestic selectors");
        }
        fm08_uefa_runtime_result_from_caller(source[0], NULL, FM08_UEFA_RESULT_CALLER);
        fm08_uefa_runtime_read_status(&state);
        CHECK(native_result_calls == 1 && !state.result_calls, "inactive result hook delegates without reading match data");
        memset(&image, 0x6A, sizeof image);
        CHECK(!fm08_uefa_runtime_export(&image, sizeof image) && image.abi == 0x6A6A6A6A,
            "classic or rejected worlds cannot publish an enhanced snapshot");
        CHECK(!callback_lock_failures, "stock callbacks run outside runtime lock even on another thread");
        return 0;
    }
    CHECK(state.configured && state.setup_status == UEFA_FACTORY_OK && state.setup_calls == 1,
        "setup callback uses checked generic factory");
    CHECK(fm08_uefa_runtime_export(&image, sizeof image) && write_image(output, "snapshot-initial.bin", &image),
        "initial actual native transport available to the managed bridge fixture");
    CHECK(fm08_uefa_private_capture(save_gate) == 1 && fm08_uefa_private_transport_address()->abi == 2
        && fm08_uefa_private_transport_address()->bytes==64396
        && fm08_uefa_private_transport_address()->serial == 1 && fm08_uefa_private_transport_address()->epoch == 1
        && !save_gate[10] && !save_gate[11], "game-thread capture publishes initial snapshot and exact gate watermark");
    save_gate[1] = 0;
    CHECK(!fm08_uefa_private_capture(save_gate) && fm08_uefa_private_transport_address()->serial == 1,
        "capture refuses without the pre-save gate lock");
    save_gate[1] = 1;
    for (i = 0; i < 3; ++i) {
        list.count = 0;
        CHECK(fm08_uefa_runtime_collect(objects[i == 2 ? 3 : i], NULL, &stage, &list)
            && list.count == 36 && list.data[0] == team_objects[i * 36]
            && list.data[35] == team_objects[i * 36 + 35], "each UEFA cup routes its copied slot UID list");
    }
    CHECK(fm08_uefa_runtime_collect(source[3], NULL, &stage, &list) == 77 && original_calls == 1,
        "Super Cup/nonmodern collector follows original exactly once");
    list.count = 0; stage = 1;
    CHECK(!fm08_uefa_runtime_collect(objects[0], NULL, &stage, &list) && !list.count && original_calls == 1,
        "unsupported modern KO never falls back to stock selectors");
    stage = 0; missing_uid = 1036;
    CHECK(!fm08_uefa_runtime_collect(objects[0], NULL, &stage, &list) && !list.count,
        "runtime missing last TEAM refuses before publishing");
    fm08_uefa_runtime_read_status(&state);
    CHECK(state.entry_calls == 6 && state.entries[0] == 1 && state.entries[1] == 1
        && state.entries[2] == 1 && state.last_error == 4, "runtime exposes stage/error and per-cup event counts");
    missing_uid = 0;
    for (i = 0; i < 3; ++i) {
        static const int ids[3] = {1301394, 1301396, 99000001};
        fm08_uefa_card_ledger ledger;
        void *owner = objects[i == 2 ? 3 : i];
        int s, t, points = -1;
        memset(result_stats, 0, sizeof result_stats); memset(result_fixture, 0, sizeof result_fixture);
        memset(result_players, 0, sizeof result_players);
        *(unsigned int *)result_stats = 0x01238B84; *(void **)(result_stats + 8) = result_fixture;
        *(void **)(result_fixture + 8) = owner;
        *(void **)(result_fixture + 0x1C) = team_objects[i * 36];
        *(void **)(result_fixture + 0x28) = team_objects[i * 36 + 1];
        for (s = 0; s < 2; ++s) {
            byte *team = result_stats + 0x98 + s * 0x14C;
            *(unsigned int *)team = 0x01586E44; team[0x0C] = 23;
            *(void **)(team + 0xFC) = result_players[s];
            for (t = 0; t < 23; ++t) {
                *(unsigned int *)(result_players[s] + t * 0x5C) = 0x015105F4;
                *(int *)(result_players[s] + t * 0x5C + 8) = s * 100 + t;
            }
        }
        result_players[0][0x21] = result_players[0][0x22] = result_players[0][0x30] = 1; //Y+direct=4
        result_players[1][22 * 0x5C + 0x21] = 2; result_players[1][22 * 0x5C + 0x22] = 1; //2Y=3
        fm08_uefa_runtime_result_from_caller(owner, result_stats, 0x123400);
        CHECK(fm08_uefa_runtime_read_cards(ids[i], &ledger) && !ledger.count,
            "nonpostmatch caller cannot create a card event");
        fm08_uefa_runtime_result_from_caller(owner, result_stats, FM08_UEFA_RESULT_CALLER);
        CHECK(fm08_uefa_runtime_read_cards(ids[i], &ledger) && ledger.count == 1 && !ledger.problem
            && ledger.points[0] == 4 && ledger.points[1] == 3 && ledger.games[0] == 1 && ledger.games[1] == 1,
            "native-layout postmatch callback records exact per-team points before original result processing");
        fm08_uefa_runtime_result_from_caller(owner, result_stats, FM08_UEFA_RESULT_CALLER);
        CHECK(fm08_uefa_runtime_read_cards(ids[i], &ledger) && ledger.count == 1 && ledger.points[0] == 4
            && native_result_calls == (i + 1) * 3, "duplicate callback credits cards once and calls native handler once per invocation");
        CHECK(!fm08_uefa_runtime_discipline(owner, 1001 + i * 36, &points) && points == -1,
            "partial match coverage is never a final discipline total");
    }
    CHECK(fm08_uefa_runtime_export(&partial, sizeof partial) && partial.status.event_sequence == 3,
        "partial league-phase state includes one exact card event in each cup");
    CHECK(write_image(output, "snapshot-partial.bin", &partial), "partial actual x86 transport retained for cross-language roundtrip");
    CHECK(fm08_uefa_runtime_begin_world((void *)0x123400, 2), "verified lifecycle can clear old-world state before restore");
    CHECK(!fm08_uefa_runtime_export(&image, sizeof image), "load reset revokes modern publication until new setup");
    reset(&g, 0); fm08_uefa_runtime_setup(&g);
    image = partial; image.cards[2].fixtures[0].cards.points[1]++;
    CHECK(!fm08_uefa_runtime_restore(&image, sizeof image, 2)
        && fm08_uefa_runtime_export(&restored, sizeof restored) && !restored.status.event_sequence
        && !restored.cards[0].count, "invalid last-cup points refuse the whole restore without partial first-cup data");
    image = partial; image.phase_seed[0][0].coefficient_milli++;
    CHECK(!fm08_uefa_runtime_restore(&image, sizeof image, 2), "saved coefficient/rules inputs must match this frozen configuration");
    CHECK(!fm08_uefa_runtime_restore(&partial, sizeof partial, 1), "stale load epoch cannot restore into the current world");
    CHECK(fm08_uefa_runtime_restore(&partial, sizeof partial, 2)
        && fm08_uefa_runtime_export(&restored, sizeof restored) && restored.status.world_epoch == 2
        && restored.status.event_sequence == 3 && !memcmp(partial.cards, restored.cards, sizeof partial.cards),
        "all three exact partial card ledgers survive a world reset and restore");
    CHECK(!fm08_uefa_runtime_restore(&partial, sizeof partial, 2), "restore never overwrites already active world events");
    // Complete the real frozen synthetic opponent graph, not fabricated game
    // counts. This permits testing completed-state restore's full coverage gate.
    for (i = 0; i < 3; ++i) {
        int slot, k, points;
        void *owner = objects[i == 2 ? 3 : i];
        for (slot = 0; slot < 36; ++slot) for (k = 0; k < (i == 2 ? 6 : 8); ++k) {
            int a = input.phase_seed[i][slot].uid, b = input.phase_seed[i][slot].opponent_uids[k];
            if (a >= b || (a == 1001 + i * 36 && b == a + 1)) continue;
            *(void **)(result_fixture + 8) = owner;
            *(void **)(result_fixture + 0x1C) = team_objects[a - 1001];
            *(void **)(result_fixture + 0x28) = team_objects[b - 1001];
            fm08_uefa_runtime_result_from_caller(owner, result_stats, FM08_UEFA_RESULT_CALLER);
        }
        CHECK(fm08_uefa_runtime_discipline(owner, 1001 + i * 36, &points) && points > 0,
            "exact discipline provider becomes available only after every scheduled match is recorded");
    }
    for (i = 0; i < 3; ++i) {
        static const int ids[3] = {1301394, 1301396, 99000001};
        static const int starts[5] = {0, 8, 16, 20, 22}, sizes[5] = {16, 16, 8, 4, 2};
        fm08_uefa_runtime_knockout saved;
        int ranked[36], wins[23] = {0}, pairs[16], round, t;
        for (t = 0; t < 36; ++t) ranked[t] = 1001 + i * 36 + (35 - t);
        ranked[0] = 99999;
        CHECK(!fm08_uefa_runtime_table(ids[i], ranked, 0), "foreign club cannot enter frozen modern table");
        ranked[0] = 1001 + i * 36 + 35;
        CHECK(fm08_uefa_runtime_table(ids[i], ranked, 0)
            && fm08_uefa_runtime_read_knockout(ids[i], &saved), "completed table builds pointer-free bracket per cup");
        CHECK(!fm08_uefa_runtime_table(ids[i], ranked, 1), "published bracket cannot silently change its draw");
        memset(live_stage, 0, sizeof live_stage); memset(live_rules, 0, sizeof live_rules);
        memset(live_rows, 0, sizeof live_rows);
        *(void ***)live_stage = live_league_vt; live_stage[0x20] = 1; live_stage[0x38] = 36;
        *(void **)(live_stage + 0x30) = objects[i == 2 ? 3 : i];
        *(void **)(live_stage + 0x34) = live_rows; *(void **)(live_stage + 0x3C) = live_rules;
        live_rules[0x0B] = 36; live_rules[0x10] = (byte)(i == 2 ? 6 : 8);
        for (t = 0; t < 36; ++t) {
            *(void **)(live_rows + t * 0x50) = team_objects[i * 36 + t];
            live_rows[t * 0x50 + 0x14] = live_rules[0x10];
            *(short *)(live_rows + t * 0x50 + 0x1E) = live_rules[0x10];
        }
        {
            int before = completion_calls;
            discipline_unavailable = 1;
            fm08_uefa_runtime_complete(objects[i == 2 ? 3 : i], NULL, live_stage);
            CHECK(completion_calls == before, "missing exact card data blocks native advancement instead of inventing zeros");
            discipline_unavailable = 0;
            fm08_uefa_runtime_complete(objects[i == 2 ? 3 : i], NULL, live_stage);
            CHECK(completion_calls == before + 1 && reentries == i * 5 + 1,
                "completion publishes final native table before original reenters playoff selector");
        }
        for (round = 0; round < 5; ++round) {
            stage = round + 1; list.count = 0;
            CHECK(fm08_uefa_bracket_round(&saved.bracket, round, wins, starts[round], pairs, sizes[round])
                && fm08_uefa_runtime_collect(objects[i == 2 ? 3 : i], NULL, &stage, &list)
                && list.count == sizes[round], "native array populated for each of five KO stages");
            for (t = 0; t < sizes[round]; ++t) {
                if (list.data[t] != team_objects[pairs[t] - 1001]) { puts("FAIL exact KO pair order"); return 1; }
            }
            for (t = 0; t < sizes[round] / 2; ++t) wins[starts[round] + t] = pairs[t * 2];
            if (round != 4) {
                ++stage; list.count = 0;
                CHECK(!fm08_uefa_runtime_collect(objects[i == 2 ? 3 : i], NULL, &stage, &list) && !list.count,
                    "next KO stage waits for actual prior winners");
            }
            memset(live_stage, 0, sizeof live_stage); memset(live_rules, 0, sizeof live_rules);
            memset(live_ties, 0, sizeof live_ties); memset(live_seats, 0, sizeof live_seats);
            *(void ***)live_stage = live_cup_vt; live_stage[0x18] = (byte)(round + 1); live_stage[0x20] = 1;
            *(void **)(live_stage + 0x30) = objects[i == 2 ? 3 : i];
            *(void **)(live_stage + 0x34) = live_rules; *(void **)(live_stage + 0x38) = live_seats;
            *(short *)(live_stage + 0x3C) = (short)sizes[round];
            round_buffers[0] = live_ties; *(void **)(live_stage + 0x40) = round_buffers;
            round_vt[11] = (void *)fake_round_at; *(void ***)(live_rules + 0x0C) = round_vt; live_rules[0x14] = 1;
            *(short *)(live_round + 0x2A) = (short)(sizes[round] / 2);
            for (t = 0; t < sizes[round]; ++t) *(void **)(live_seats + t * 8) = team_objects[pairs[t] - 1001];
            for (t = 0; t < sizes[round] / 2; ++t) {
                *(short *)(live_ties + t * 0x46) = (short)(t * 2);
                *(short *)(live_ties + t * 0x46 + 8) = (short)(t * 2 + 1);
            }
            fm08_uefa_runtime_complete(objects[i == 2 ? 3 : i], NULL, live_stage);
            CHECK(fm08_uefa_runtime_read_knockout(ids[i], &saved)
                && saved.completed == starts[round] + sizes[round] / 2,
                "real-layout completed cup stage publishes winners before next stage reentry");
        }
        wins[0] = 99999;
        CHECK(!fm08_uefa_runtime_winners(ids[i], wins, 23)
            && fm08_uefa_runtime_read_knockout(ids[i], &saved) && saved.completed == 23
            && saved.winners[0] != 99999, "conflicting completed prefix cannot replace verified winners");
    }
    fm08_uefa_runtime_read_status(&state);
    CHECK(completion_calls == 18 && reentries == 15 && state.event_sequence == 414
        && state.completed_stages[0] == 63 && state.completed_stages[1] == 63 && state.completed_stages[2] == 63,
        "all three table-to-final completion chains recorded with one event per stage");
    memset(&image, 0x6A, sizeof image);
    CHECK(fm08_uefa_runtime_snapshot_size() == sizeof image, "published transport size matches the x86 header");
    list.count = 0; stage = 0;
    CHECK(!fm08_uefa_runtime_collect(source[0], NULL, &stage, &list) && !list.count,
        "stale/foreign native COMP cannot route modern entries by matching UID alone");
    CHECK(!fm08_uefa_runtime_export(&image, sizeof image - 4) && image.abi == 0x6A6A6A6A,
        "wrong native transport capacity leaves caller buffer untouched");
    CHECK(fm08_uefa_runtime_export(&image, sizeof image) && image.abi == 1 && image.bytes == sizeof image
        && image.status.event_sequence == 414 && image.status.world_mode == 2,
        "one synchronized snapshot publishes matching header and event watermark");
    for (i = 0; i < 3; ++i) {
        CHECK(image.slot_uids[i][0] == 1001 + i * 36 && image.phase_seed[i][0].uid == 1001 + i * 36
            && image.knockout[i].completed == 23 && image.status.completed_stages[i] == 63,
            "snapshot contains copied field, seed metadata and complete native winner prefix");
        CHECK(image.cards[i].count == (i == 2 ? 108 : 144) && image.cards[i].points[0] > 0 && image.cards[i].points[1] > 0
            && image.cards[i].fixtures[0].cards.second_yellow[1] == 1,
            "snapshot keeps exact straight-red and second-yellow event information");
    }
    CHECK(!callback_lock_failures, "all native original callbacks execute outside the snapshot lock");
    CHECK(fm08_uefa_private_capture(save_gate) == 1 && save_gate[10] == 414 && !save_gate[11]
        && fm08_uefa_private_transport_address()->watermark == 414 && !fm08_uefa_private_transport_address()->writing
        && !memcmp(fm08_uefa_private_transport_address()->snapshot.phase.cards, image.cards, sizeof image.cards),
        "game-thread capture publishes all396 completed card events before requesting a native save");
    CHECK(write_image(output, "snapshot-final.bin", &image), "complete actual x86 transport retained for managed save/load tests");
    if(annual_host_checks(output,!strcmp(mode,"annual-draw-failure"),!strcmp(mode,"annual-seeded")?2:!strcmp(mode,"annual-forecast")))return 1;
    if(!strcmp(mode,"annual-draw-failure")||!strcmp(mode,"annual-forecast")||!strcmp(mode,"annual-seeded"))return 0;
    CHECK(fm08_uefa_runtime_begin_world((void *)0x123400, 3), "next load clears completed brackets and ledgers");
    {fm08_uefa_qualifying_state discarded;CHECK(!fm08_uefa_runtime_read_qualifying(&discarded,sizeof discarded),"world load retires the previous annual qualifier plan");}
    reset(&g, 0); fm08_uefa_runtime_setup(&g);
    partial = image; partial.knockout[2].winners[22] = 99999;
    CHECK(!fm08_uefa_runtime_restore(&partial, sizeof partial, 3), "foreign final winner refuses restore atomically");
    partial = image; partial.cards[2].count--;
    CHECK(!fm08_uefa_runtime_restore(&partial, sizeof partial, 3), "completed league phase requires complete matching card coverage");
    CHECK(fm08_uefa_runtime_restore(&image, sizeof image, 3)
        && fm08_uefa_runtime_export(&restored, sizeof restored) && restored.status.event_sequence == 414
        && restored.status.world_epoch == 3 && !memcmp(image.cards, restored.cards, sizeof image.cards)
        && !memcmp(image.knockout, restored.knockout, sizeof image.knockout),
        "all 396 match ledgers and three final winner chains roundtrip in a new epoch");
    CHECK(write_image(output, "snapshot-restored.bin", &restored), "restored epoch transport retained without changing prior snapshots");
    CHECK(!fm08_uefa_runtime_begin_world((void *)0x123400, 3), "old lifecycle epoch cannot clear restored state");
    CHECK(fm08_uefa_runtime_begin_world((void *)0x123400, 4)
        && fm08_uefa_runtime_prepare_restore(&image, sizeof image, 4)
        && !fm08_uefa_runtime_ready(), "verified mod state can be staged before native competition reconstruction");
    CHECK(!fm08_uefa_runtime_finish_load(4, 414), "staged state cannot release load before native runtime objects are bound");
    reset(&g, 0); fm08_uefa_runtime_setup(&g);
    list.count = 0; stage = 5;
    CHECK(fm08_uefa_runtime_collect(objects[0], NULL, &stage, &list) && list.count == 2,
        "native phase reconstruction can use the prestaged final bracket immediately after setup");
    fm08_uefa_runtime_result_from_caller(objects[3], NULL, FM08_UEFA_RESULT_CALLER);
    CHECK(fm08_uefa_runtime_export(&restored, sizeof restored) && !restored.status.result_calls
        && !memcmp(image.cards, restored.cards, sizeof image.cards), "native archive result replay cannot add or poison disciplinary credits during load");
    CHECK(!fm08_uefa_private_capture(save_gate), "save capture remains blocked until full load verification completes");
    CHECK(!fm08_uefa_runtime_finish_load(4, 413) && fm08_uefa_runtime_finish_load(4, 414)
        && fm08_uefa_runtime_ready(), "only matching epoch and event watermark release the reconstructed enhanced world");
    CHECK(fm08_uefa_private_capture(save_gate) == 1 && fm08_uefa_private_transport_address()->epoch == 4,
        "new saves resume with the loaded world's current epoch after verification");
    CHECK(fm08_uefa_runtime_begin_world((void *)0x123400, 5), "next classic load resets previous modern state");
    reset(&g, 0); marker_missing = 1; fm08_uefa_runtime_setup(&g);
    CHECK(!fm08_uefa_runtime_ready() && fm08_uefa_runtime_finish_load(5, 0)
        && fm08_uefa_private_capture(save_gate) == 2, "verified classic world resumes native passthrough without retaining modern events");
    load_image=&image;
    fm08_uefa_private_load_begin(1);fm08_uefa_private_load_end();
    fm08_uefa_runtime_read_status(&state);
    CHECK(state.world_epoch==5&&!fm08_uefa_private_load_control.active&&!fm08_uefa_private_load_control.generation,
        "production header callbacks never reset the current world or request a companion");
    CHECK(fm08_uefa_load_begin_with_api(0,&load_api)==1&&fm08_uefa_private_load_control.phase==2,
        "full-load begin waits for owner retirement then resets native mod state");
    CHECK(fm08_uefa_load_begin_with_api(1,&load_api)==1
        &&fm08_uefa_load_open_with_api(L"C:\\Owned\\header.fm",L"rb",NULL,&load_api)==1
        &&fm08_uefa_load_end_with_api(&load_api)==1&&fm08_uefa_private_load_control.phase==2,
        "nested header preview cannot capture a source or complete the outer full load");
    CHECK(fm08_uefa_load_open_with_api(L"C:\\Owned\\modern.fm",L"rb",(void *)1,&load_api)==1
        &&fm08_uefa_private_load_control.phase==4&&fm08_uefa_private_load_control.has_companion,
        "read-open callback copies source and stages the verified companion before archive reading");
    reset(&g,0);marker_missing=0;fm08_uefa_runtime_setup(&g);
    CHECK(fm08_uefa_load_end_with_api(&load_api)==1&&fm08_uefa_private_load_control.phase==7
        &&!fm08_uefa_private_load_control.active&&fm08_uefa_runtime_ready()
        &&fm08_uefa_private_load_control.token==338370&&fm08_uefa_private_load_control.date==0x07D700B4,
        "enhanced full-load end verifies native identity before releasing reconstructed state");
    load_without_companion=1;
    CHECK(fm08_uefa_load_begin_with_api(0,&load_api)==1
        &&fm08_uefa_load_open_with_api(L"C:\\Owned\\classic.fm",L"rb",(void *)1,&load_api)==1,
        "source without companion remains unclassified until native reconstruction completes");
    reset(&g,0);marker_missing=1;fm08_uefa_runtime_setup(&g);
    CHECK(fm08_uefa_load_end_with_api(&load_api)==1&&fm08_uefa_private_load_control.phase==6&&fm08_uefa_runtime_ready(),
        "actual classic world without companion resumes native behavior");
    CHECK(fm08_uefa_load_begin_with_api(0,&load_api)==1
        &&fm08_uefa_load_open_with_api(L"C:\\Owned\\missing-state.fm",L"rb",(void *)1,&load_api)==1,
        "missing companion never fabricates an empty modern book");
    reset(&g,0);marker_missing=0;fm08_uefa_runtime_setup(&g);
    CHECK(fm08_uefa_load_end_with_api(&load_api)==-24&&!fm08_uefa_runtime_ready(),
        "enhanced world without companion cannot pass final load verification");
    CHECK(fm08_uefa_runtime_begin_world((void *)0x123400,9),"fresh world for actual native template-adoption regression");
    reset(&g,0);marker_missing=0;fm08_uefa_runtime_setup(&g);
    for(i=0;i<4;++i){memcpy(canonical_objects[i],objects[i],0x240);canonical_objects[i][0xE9]=(byte)(i==0?21:i==2?4:22);}
    canonical_enabled=1;stage=0;list.count=0;
    canonical_objects[3][0xE9]=21;
    CHECK(!fm08_uefa_runtime_collect(canonical_objects[0],NULL,&stage,&list)&&!list.count,
        "canonical adoption refuses one wrong competition type without publishing any entrant");
    canonical_objects[3][0xE9]=22;
    CHECK(!fm08_uefa_runtime_collect(objects[0],NULL,&stage,&list)&&!list.count,
        "old template is not accepted when the native canonical receiver differs");
    for(i=0;i<3;++i){list.count=0;CHECK(fm08_uefa_runtime_collect(canonical_objects[i==2?3:i],NULL,&stage,&list)&&list.count==36,
        "native-adopted canonical COMP routes its36 entrants after atomic four-object validation");}
    list.count=0;CHECK(!fm08_uefa_runtime_collect(objects[0],NULL,&stage,&list)&&!list.count,
        "post-binding stale template remains rejected despite a matching UID");
    {
        byte label[0x20] = {0}, foreign_team[0x30] = {0};
        void *stages[1] = {live_stage};
        memset(live_stage, 0, sizeof live_stage); memset(live_rules, 0, sizeof live_rules);
        memset(result_fixture, 0, sizeof result_fixture);
        *(void ***)live_stage = live_league_vt; live_stage[0x38] = 36;
        *(void **)(live_stage + 0x30) = canonical_objects[0];
        *(void **)(live_stage + 0x3C) = live_rules; live_rules[0x10] = 8;
        *(void **)(canonical_objects[0] + 0xD0) = stages; canonical_objects[0][0xD4] = 6;
        *(int *)(label + 0x14) = 145;
        *(void **)(result_fixture + 8) = canonical_objects[0];
        *(void **)(result_fixture + 0x54) = label;
        *(void **)(result_fixture + 0x1C) = team_objects[0];
        *(void **)(result_fixture + 0x28) = team_objects[1];
        CHECK(!fm08_uefa_runtime_single_table_match(result_fixture), "subgroup compatibility remains off during load");
        CHECK(fm08_uefa_runtime_finish_load(9, 0), "finish canonical test world before fixture compatibility");
        CHECK(fm08_uefa_runtime_single_table_match(result_fixture), "actual modern CL single-table shape bypasses obsolete subgroup filter");
        *(void **)(result_fixture + 0x5C) = label;
        CHECK(!fm08_uefa_runtime_single_table_match(result_fixture), "existing subgroup follows original instructions");
        *(void **)(result_fixture + 0x5C) = NULL; result_fixture[0x68] = 1;
        CHECK(!fm08_uefa_runtime_single_table_match(result_fixture), "knockout fixture follows original subgroup logic");
        result_fixture[0x68] = 0; *(int *)(label + 0x14) = 17;
        CHECK(!fm08_uefa_runtime_single_table_match(result_fixture), "nonleague round label is not reclassified");
        *(int *)(label + 0x14) = 145; *(void **)(result_fixture + 8) = objects[0];
        CHECK(!fm08_uefa_runtime_single_table_match(result_fixture), "old COMP with same UID cannot enter compatibility path");
        *(void **)(result_fixture + 8) = canonical_objects[1];
        CHECK(!fm08_uefa_runtime_single_table_match(result_fixture), "Europa League does not enter CL-only compatibility path");
        *(void **)(result_fixture + 8) = canonical_objects[0];
        *(int *)(foreign_team + 0x14) = 1002; *(void **)(result_fixture + 0x28) = foreign_team;
        CHECK(!fm08_uefa_runtime_single_table_match(result_fixture), "matching UID with foreign TEAM pointer is refused");
        *(void **)(result_fixture + 0x28) = team_objects[36];
        CHECK(!fm08_uefa_runtime_single_table_match(result_fixture), "cross-cup opponent is refused");
        *(void **)(result_fixture + 0x28) = team_objects[1]; live_rules[0x10] = 6;
        CHECK(!fm08_uefa_runtime_single_table_match(result_fixture), "unexpected phase format does not bypass original code");
        live_rules[0x10] = 8;
        CHECK(fm08_uefa_runtime_single_table_match(result_fixture), "compatibility checks are read-only and recover after rejected probes");
    }
    return 0;
}

static int seed_initialization_checks(void)
{
    byte seed[0xA0],before[0xA0];int count;
    memset(seed,0,sizeof seed);
    CHECK(fm08_uefa_private_seed_initialization_state(NULL)==0,"missing native seeder defers first owner");
    CHECK(fm08_uefa_private_seed_initialization_state(seed)==-1,"wrong native seeder type refuses");
    *(void **)seed=(void *)0x0160E5E4;*(void **)(seed+0x54)=(void *)0x0160E568;
    CHECK(fm08_uefa_private_seed_initialization_state(seed)==0,"constructed empty seeder defers before allocation capture");
    *(void **)(seed+0x58)=seed;*(short *)(seed+0x60)=53;
    CHECK(fm08_uefa_private_seed_initialization_state(seed)==0,"reserved empty seeder still defers");
    for(count=1;count<=54;++count){
        *(short *)(seed+0x5C)=(short)count;*(short *)(seed+0x60)=(short)count;
        memcpy(before,seed,sizeof seed);
        CHECK(fm08_uefa_private_seed_initialization_state(seed)==(count==53?1:-1),"only complete53-row seeder permits first owner");
        CHECK(!memcmp(seed,before,sizeof seed),"readiness gate neither synthesizes nor changes ranking");
    }
    *(short *)(seed+0x5C)=53;*(short *)(seed+0x60)=65;
    CHECK(fm08_uefa_private_seed_initialization_state(seed)==-1,"unbounded seeder capacity refuses");
    *(short *)(seed+0x60)=52;
    CHECK(fm08_uefa_private_seed_initialization_state(seed)==-1,"truncated seeder capacity refuses");
    *(short *)(seed+0x60)=53;*(void **)(seed+0x58)=NULL;
    CHECK(fm08_uefa_private_seed_initialization_state(seed)==-1,"populated count without ranking rows refuses");
    return 0;
}
int main(int argc, char **argv)
{
    group g;
    fm08_uefa_factory_api api;
    fm08_uefa_factory_result result;
    team_list list;
    int uid[36], i, extra;
    SetUnhandledExceptionFilter(owned_exception);
    if (match_guard_machine_checks()) return 1;
    if (stage_guard_machine_checks()) return 1;
    CHECK(fm08_uefa_private_install(NULL, 0) == -1 && fm08_uefa_private_install_status() == -1,
        "private installer refuses this non-FM executable before reading pinned vtables or changing code");
    api.abi = 1; api.allocate = fake_alloc; api.release_unconstructed = fake_release;
    api.construct = fake_ctor; api.base_vtable = object_vt;
    for (extra = 0; extra < 2; ++extra) {
        reset(&g, extra);
        CHECK(fm08_uefa_upgrade_group(&g, &api, &result) == UEFA_FACTORY_OK, "upgrade four stock entries, with optional extra");
        CHECK(allocations == 4 && constructors == 4 && destroys == 3 && unconstructed == 0, "four240byte base allocations; three original native destructors");
        CHECK(g.count == 5 + extra && g.data != old_data && g.data[3] == source[3]
            && (!extra || g.data[4] == source[4]), "native reallocation handled; Super Cup and extra entry preserved");
        CHECK(kinds[0] == 21 && kinds[1] == 22 && kinds[2] == 4 && kinds[3] == 22
            && levels[0] == -1 && levels[3] == -1, "actual ctor argument ABI ret0C");
        CHECK(!memcmp((byte *)result.objects[0] + 0xC8, source[0] + 0xC8, 4)
            && !memcmp((byte *)result.objects[3] + 0xC8, source[1] + 0xC8, 4), "FM08 season windows inherited by UID");
        CHECK(fm08_uefa_upgrade_group(&g, &api, &result) == UEFA_FACTORY_ALREADY_GENERIC && allocations == 4,
            "repeated generic setup does not duplicate Conference");
    }
    for (i = 1; i <= 4; ++i) {
        reset(&g, 0); fail_alloc = i;
        CHECK(fm08_uefa_upgrade_group(&g, &api, &result) == UEFA_FACTORY_ALLOCATION_FAILED
            && g.count == 4 && g.data == old_data && destroys == i - 1, "each allocation failure preserves stock group");
        reset(&g, 0); fail_ctor = i;
        CHECK(fm08_uefa_upgrade_group(&g, &api, &result) == UEFA_FACTORY_CONSTRUCTION_FAILED
            && g.count == 4 && g.data == old_data && destroys == i - 1 && unconstructed == 1,
            "each null constructor result preserves stock group and pool ownership");
    }
    reset(&g, 0); source[0][0xD4] = 1;
    CHECK(fm08_uefa_upgrade_group(&g, &api, &result) == UEFA_FACTORY_BAD_GROUP && !allocations,
        "existing played stages are never converted");
    reset(&g, 0); *(int *)(source[2] + 0x14) = 1301394;
    CHECK(fm08_uefa_upgrade_group(&g, &api, &result) == UEFA_FACTORY_BAD_GROUP && !allocations,
        "duplicate/missing competition identity refused before allocation");
    reset(&g, 0); refuse_append = 1;
    CHECK(fm08_uefa_upgrade_group(&g, &api, &result) == UEFA_FACTORY_APPEND_REFUSED
        && g.count == 4 && g.data == old_data && destroys == 4, "atomic native Add refusal releases only prepared objects");
    for (i = 0; i < 36; ++i) { uid[i] = 1036 - i; *(int *)(team_objects[i] + 0x14) = 1001 + i; }
    team_vt[0] = (void *)fake_team_add; list.vt = team_vt; list.data = team_data; list.count = 0; list.capacity = 36;
    CHECK(fm08_uefa_select_entrants(&list, (void *)0x123400, fake_lookup, uid, 36) && list.count == 36
        && list.data[0] == team_objects[35] && list.data[35] == team_objects[0], "native TEAM list follows exact draw slot order");
    list.count = 0; missing_uid = 1001;
    CHECK(!fm08_uefa_select_entrants(&list, (void *)0x123400, fake_lookup, uid, 36) && list.count == 0,
        "last missing UID refuses before any entry is appended");
    missing_uid = 0; corrupt_uid = 1036;
    CHECK(!fm08_uefa_select_entrants(&list, (void *)0x123400, fake_lookup, uid, 36) && list.count == 0,
        "lookup identity mismatch refuses before publication");
    corrupt_uid = 0; uid[35] = uid[0];
    CHECK(!fm08_uefa_select_entrants(&list, (void *)0x123400, fake_lookup, uid, 36) && list.count == 0,
        "duplicate draw entrant refuses before publication");
    if (seed_initialization_checks()) return 1;
    if (qualifier_field_checks()) return 1;
    if (runtime_checks(argc > 1 ? argv[1] : "enhanced", argc > 2 ? argv[2] : NULL,argc > 3 ? argv[3] : NULL,
        argc > 4 ? argv[4] : NULL,argc > 5 ? argv[5] : NULL,argc > 6 ? argv[6] : NULL,argc > 7 ? argv[7] : NULL)) return 1;
    printf("PASS %d native host checks; mock native objects, actual x86 DLL calls; no FM process\n", checks);
    return 0;
}
