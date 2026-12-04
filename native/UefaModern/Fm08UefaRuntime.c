#include "Fm08UefaRuntime.h"
#include "Fm08UefaStage.h"
#include "Fm08UefaPhasePlans.h" // generated from the same pinned matrix as the XML resources
#include <string.h>
#include <intrin.h>
#include <windows.h>
#include <limits.h>
#pragma intrinsic(_ReturnAddress)

int __cdecl fm08_uefa_runtime_loaded_state_equal(const fm08_uefa_runtime_full_snapshot *a,
    const fm08_uefa_runtime_full_snapshot *b)
{return fm08_uefa_loaded_state_equal(a,b);}

// Recursive because completion invokes the validated table/winner helpers.
// Original FM callbacks always run AFTER leaving this lock; native reentry or
// worker waits must not hold our state lock across native competition logic.
static INIT_ONCE lock_once = INIT_ONCE_STATIC_INIT;
static CRITICAL_SECTION state_lock;
static BOOL CALLBACK initialize_lock(PINIT_ONCE once, PVOID parameter, PVOID *context)
{
    (void)once; (void)parameter; (void)context;
    return InitializeCriticalSectionEx(&state_lock, 0, 0);
}
static int enter_state(void)
{
    if (!InitOnceExecuteOnce(&lock_once, initialize_lock, NULL, NULL)) return 0;
    EnterCriticalSection(&state_lock); return 1;
}
static fm08_uefa_runtime_config config,startup_config;
static fm08_uefa_runtime_status status;
static fm08_uefa_factory_result setup;
static fm08_uefa_runtime_knockout knockout[3];
static fm08_uefa_card_ledger cards[3];
static int load_paused;
static fm08_uefa_qualifying_state qualifying;
static uefa_qualifying_draw_callback qualifying_draw;
static void *qualifying_context;
static fm08_uefa_qualifier_metadata qualifying_metadata;
static compdraw_rnd_t qualifying_random;
static void *qualifying_random_context;
static complg_log_t qualifying_log;
static int annual_phases_active,annual_phase_draw_attempted;
static int initial_qualifying,initial_mode_selected,annual_holder_provenance;
static fm08_uefa_phase_reseed annual_phase_input;
static complg_draw_t annual_phase_plans[3];
static int phase_season,full_state_restored;
static unsigned int retired_events;
static unsigned int history_ack_epoch,history_ack_events;
static int whole_watermark(unsigned int *out);

int __cdecl fm08_uefa_runtime_read_club_info(int team,int nation,fm08_uefa_club_info_value *out)
{
    static const int cups[3]={1301394,1301396,99000001};
    fm08_uefa_club_info_value value={0};int result=-1,c,aligned=1;
    if(!out||!enter_state())return -1;
    if(status.configured&&status.world_mode==2&&status.world_epoch&&status.setup_status>0
        &&!status.last_error&&!load_paused&&qualifying.abi&&whole_watermark(&value.events)){
        /* phase_season deliberately keeps last year's completed phase while
         * the next qualifying graph is active. Only canonical COMP years can
         * distinguish active qualifiers from a merely staged future plan. */
        for(c=0;c<3;++c){const unsigned char *comp=setup.objects[c==2?3:c];
            if(!comp||*(void *const *)comp!=config.factory.base_vtable
                ||*(const int *)(comp+0x14)!=cups[c]
                ||*(const unsigned short *)(comp+0xD8)!=qualifying.season)aligned=0;}
        if(aligned)result=fm08_uefa_club_info_project(&qualifying,&qualifying_metadata,team,nation,&value.cup_uid);
        if(result==1){value.team=team;value.nation=nation;value.season=qualifying.season;
            value.epoch=status.world_epoch;*out=value;}
    }
    LeaveCriticalSection(&state_lock);return result;
}

int __cdecl fm08_uefa_runtime_read_allocation(fm08_uefa_allocation_view *out,unsigned int *epoch)
{
    fm08_uefa_allocation_view view;int result=0;
    if(!out||!epoch||!enter_state())return 0;
    if(status.configured&&status.world_mode==2&&status.world_epoch&&status.setup_status>0
        &&!status.last_error&&!load_paused&&qualifying.abi
        &&fm08_uefa_allocation_project(&qualifying,&qualifying_metadata,&view)){
        *out=view;*epoch=status.world_epoch;result=1;
    }
    LeaveCriticalSection(&state_lock);return result;
}

static int bytes_zero(const void *input,unsigned int count);
static int empty_phase_sport(void)
{
    return !status.event_sequence&&!retired_events
        &&bytes_zero(status.completed_stages,sizeof status.completed_stages)
        &&bytes_zero(knockout,sizeof knockout)&&bytes_zero(cards,sizeof cards);
}
static int initial_holder_valid(const fm08_uefa_qualifying_state *plan,int uid)
{
    fm08_uefa_qualifying_node node;int i;
    if(uid<=0||!fm08_uefa_qualifying_node_info(plan,19,&node))return 0;
    for(i=0;i<node.direct;++i)if(plan->direct[19][i]==uid)return 1;
    return 0;
}

static int whole_watermark(unsigned int *out)
{
    unsigned __int64 value=(unsigned __int64)retired_events+status.event_sequence;
    if(qualifying.abi)value+=1u+fm08_uefa_qualifying_revision(&qualifying)+(annual_phase_draw_attempted?1u:0u)+(annual_phases_active?1u:0u);
    if(value>UINT_MAX)return 0;
    *out=(unsigned int)value;return 1;
}

static int current_phase_season(void)
{
    int c,year=phase_season;
    if(year)return year;
    for(c=0;c<3;++c){
        const unsigned char *comp=setup.objects[c==2?3:c];
        int found;
        if(!comp)return 0;
        found=*(const unsigned short *)(comp+0xD8);
        if(found<1900||found>2200||(c&&found!=year))return 0;
        year=found;
    }
    return year;
}
int __cdecl fm08_uefa_runtime_initial_source_pending(void)
{
    int result=0;
    if(!enter_state())return 0;
    if(!initial_mode_selected||!initial_qualifying||load_paused||full_state_restored||phase_season
        ||!status.configured||status.world_mode!=2||status.setup_status<1||!status.world_epoch||status.last_error
        ||status.entry_calls||status.result_calls||status.completion_calls||status.duplicate_results
        ||!bytes_zero(status.entries,sizeof status.entries)||!empty_phase_sport()
        ||!bytes_zero(&qualifying,sizeof qualifying)||annual_holder_provenance
        ||annual_phases_active||annual_phase_draw_attempted
        ||!bytes_zero(&annual_phase_input,sizeof annual_phase_input)
        ||!bytes_zero(annual_phase_plans,sizeof annual_phase_plans))goto done;
    // A zero/event-free unpublished first owner is sufficient to DEFER a
    // modern source request. The initial owner separately validates/adopts
    // canonical database cups before publication. Constructor-time pointers
    // are not proof of canonical identity and can already have been reused.
    result=1;
done:LeaveCriticalSection(&state_lock);return result;
}

static int qualifying_node(int cup,int stage)
{
    fm08_uefa_qualifying_node info;int node;
    for(node=0;node<19;++node)if(fm08_uefa_qualifying_node_info(&qualifying,node,&info)
        &&info.cup==cup&&info.native_stage==stage)return node;
    return -1;
}
static int __cdecl seeded_qualifying_draw(void *context,int season,int node,const int *field,int teams,
    int *pairs,int *extra,int *extra_count)
{
    fm08_uefa_qualifier_side sides[128];fm08_uefa_qualifier_draw_result result;int i,count;
    if(context!=&qualifying_metadata||season!=qualifying.season||!qualifying_random||!qualifying_log)return 0;
    count=fm08_uefa_qualifier_field_sides(&qualifying,&qualifying_metadata,node,sides,128);
    if(count!=teams){qualifying_log("UEFA %d qualifying node%d: frozen metadata/field rejected (%d vs%d)\n",season,node,count,teams);return 0;}
    for(i=0;i<count;++i)if(sides[i].token!=field[i]){
        qualifying_log("UEFA %d qualifying node%d: frozen token order changed at%d\n",season,node,i);return 0;}
    if(!fm08_uefa_qualifier_draw(node,sides,count,node==0?44-qualifying.shape[0]:0,1,
        qualifying_random,qualifying_random_context,&result)){
        qualifying_log("UEFA %d qualifying node%d: draw failed; no automatic retry\n",season,node);return 0;
    }
    memcpy(pairs,result.pairs,(size_t)count*sizeof *pairs);memcpy(extra,result.extra_ties,sizeof result.extra_ties);
    *extra_count=result.extra_count;
    if(result.association_fallback)qualifying_log("UEFA %d qualifying node%d: EXCEPTION same-country pairing permitted after country-safe search failed\n",season,node);
    return result.association_fallback?2:1;
}
static int phase_metadata_matches(const fm08_uefa_phase_reseed *p,const fm08_uefa_qualifier_metadata *m)
{
    int cup,i,j,k,order;
    if(!p||!m||p->season!=m->season)return 0;
    for(cup=0;cup<3;++cup)for(i=0;i<36;++i){
        const fm08_uefa_phase_seed_team *t=&p->teams[cup][i];
        for(j=0;j<m->count&&m->clubs[j].uid!=t->uid;++j){}
        if(j==m->count||t->nation!=m->clubs[j].nation||t->coefficient_milli!=m->clubs[j].coefficient_milli)return 0;
        order=1;
        for(k=0;k<m->count;++k)if(m->clubs[k].order<m->clubs[j].order){
            int s;for(s=0;s<36;++s)if(p->teams[cup][s].uid==m->clubs[k].uid)++order;
        }
        if(t->tie_order!=order)return 0;
    }
    return 1;
}
static int draw_qualifying_locked(int node)
{
    int field[128],pairs[128],extra[16]={0},extra_count=0,count,result;
    if(!qualifying_draw||node<0||node>=19||load_paused)return 0;
    if(qualifying.drawn&(1u<<node))return 1;
    if(fm08_uefa_qualifying_failed_node(&qualifying)>=0)return 0;
    count=qualifying.abi==2?fm08_uefa_qualifying_forecast_field(&qualifying,node,field,128)
        :fm08_uefa_qualifying_field(&qualifying,node,field,128);
    if(count<2)return 0;
    result=qualifying_draw(qualifying_context,qualifying.season,node,field,count,pairs,extra,&extra_count);
    if((result==1||result==2)&&fm08_uefa_qualifying_draw_marked(&qualifying,node,pairs,count,extra,extra_count,result==2))return 1;
    if(qualifying.abi==2)fm08_uefa_qualifying_fail_attempt(&qualifying,node);
    return 0;
}

static int collect_qualifying(void *comp,int cup,int stage,void *array)
{
    int node=qualifying_node(cup,stage),field[128],pairs[128],count;
    if(node<0||!qualifying_draw||*(const unsigned short *)((const unsigned char *)comp+0xD8)!=qualifying.season)return 0;
    count=fm08_uefa_qualifying_field(&qualifying,node,field,128);
    if(count<2)return 0;
    if(!(qualifying.drawn&(1u<<node))&&!draw_qualifying_locked(node))return 0;
    if(fm08_uefa_qualifying_pair_uids(&qualifying,node,pairs,128)!=count)return 0;
    return fm08_uefa_select_qualifier(array,config.database,config.team_lookup,pairs,count);
}

static int complete_qualifying(void *comp,int cup,void *stage,int index)
{
    int node=qualifying_node(cup,index),winners[64],pairs[128];fm08_uefa_qualifying_node info;
    if(node<0||!fm08_uefa_qualifying_node_info(&qualifying,node,&info)||!(qualifying.drawn&(1u<<node))
        ||fm08_uefa_qualifying_pair_uids(&qualifying,node,pairs,128)!=info.teams
        ||!fm08_uefa_read_qualifier_winners(stage,comp,config.cup_vtable,qualifying.season,index,
            pairs,info.teams,winners,64))return 0;
    return fm08_uefa_qualifying_complete(&qualifying,qualifying.season,cup,index,winners,info.teams/2);
}

static int cup_index(int uid)
{
    return uid == 1301394 ? 0 : uid == 1301396 ? 1 : uid == 99000001 ? 2 : -1;
}

static int single_table_match_locked(const unsigned char *fixture)
{
    const unsigned char *comp, *stage, *rules, *name, *home, *away;
    const unsigned char *const *stages;
    int i, a, b;
    if (!status.configured || status.world_mode != 2 || status.setup_status < 1
        || load_paused || initial_qualifying || !fixture || fixture[0x68] != 0
        || *(const void *const *)(fixture + 0x5C)) return 0;
    comp = *(const unsigned char *const *)(fixture + 8);
    name = *(const unsigned char *const *)(fixture + 0x54);
    if (!comp || comp != setup.objects[0] || *(void *const *)comp != config.factory.base_vtable
        || *(const int *)(comp + 0x14) != 1301394 || comp[0xE9] != 21
        || config.competition_lookup(config.database, NULL, 1301394) != comp
        || !name || *(const int *)(name + 0x14) != 145 || !comp[0xD4]) return 0;
    stages = *(const unsigned char *const *const *)(comp + 0xD0);
    if (!stages || !(stage = stages[0]) || *(const void *const *)stage != config.league_vtable
        || stage[0x18] != 0 || *(const void *const *)(stage + 0x30) != comp
        || stage[0x38] != 36 || !(rules = *(const unsigned char *const *)(stage + 0x3C))
        || rules[0x10] != 8) return 0;
    home = *(const unsigned char *const *)(fixture + 0x1C);
    away = *(const unsigned char *const *)(fixture + 0x28);
    if (!home || !away || home == away) return 0;
    a = *(const int *)(home + 0x14); b = *(const int *)(away + 0x14);
    if (a == b || config.team_lookup(config.database, NULL, a) != home
        || config.team_lookup(config.database, NULL, b) != away) return 0;
    for (i = 0; i < 36; ++i) if (config.phase_seed[0][i].uid == a) {
        int j;
        for (j = 0; j < 8; ++j) if (config.phase_seed[0][i].opponent_uids[j] == b) return 1;
    }
    return 0;
}

int __cdecl fm08_uefa_runtime_single_table_match(const void *fixture)
{
    int r;
    if (!enter_state()) return 0;
    r = single_table_match_locked((const unsigned char *)fixture);
    LeaveCriticalSection(&state_lock); return r;
}

static int __cdecl table_locked(int uid, const int *ranked, unsigned int bits)
{
    fm08_uefa_bracket candidate;
    int cup = cup_index(uid), i, j;
    if (!status.configured || initial_qualifying || status.setup_status < 1 || cup < 0
        || !fm08_uefa_bracket_build(uid, ranked, 36, bits, &candidate)) return 0;
    for (i = 0; i < 36; ++i) {
        for (j = 0; j < 36 && ranked[i] != config.slot_uids[cup][j]; ++j) {}
        if (j == 36) return 0;
    }
    if (knockout[cup].bracket.abi) return !memcmp(&candidate, &knockout[cup].bracket, sizeof candidate);
    knockout[cup].bracket = candidate;
    return 1;
}

static int __cdecl winners_locked(int uid, const int *wins, int count)
{
    int cup = cup_index(uid), round, pairs[16];
    fm08_uefa_runtime_knockout *k;
    if (!status.configured || initial_qualifying || cup < 0 || !wins) return 0;
    k = &knockout[cup];
    if (!k->bracket.abi || count < k->completed || (k->completed && memcmp(wins, k->winners, (size_t)k->completed * sizeof(int)))) return 0;
    round = count == 8 ? 1 : count == 16 ? 2 : count == 20 ? 3 : count == 22 || count == 23 ? 4 : -1;
    if (round < 0 || !fm08_uefa_bracket_round(&k->bracket, round, wins, count == 23 ? 22 : count,
        pairs, round == 1 ? 16 : round == 2 ? 8 : round == 3 ? 4 : 2)) return 0;
    if (count == 23 && wins[22] != pairs[0] && wins[22] != pairs[1]) return 0;
    memcpy(k->winners, wins, (size_t)count * sizeof(int)); k->completed = count;
    return 1;
}

static int __cdecl read_knockout_locked(int uid, fm08_uefa_runtime_knockout *out)
{
    int cup = cup_index(uid);
    if (!status.configured || cup < 0 || !out || !knockout[cup].bracket.abi) return 0;
    memcpy(out, &knockout[cup], sizeof *out); return 1;
}

static int __cdecl configure_locked(const fm08_uefa_runtime_config *input)
{
    int i, j;
    // No reconfiguration after native state can refer to this configuration.
    if (status.configured || !input || input->abi != 4 || input->factory.abi != 1
        || !input->factory.allocate || !input->factory.release_unconstructed || !input->factory.construct
        || !input->factory.base_vtable || !input->factory.base_vtable[0]
        || !input->database || !input->team_lookup || !input->stage_index || !input->original_collector
        || !input->original_completion || !input->league_vtable || !input->cup_vtable
        || !input->discipline || !input->original_result || !input->competition_lookup) return 0;
    for (i = 0; i < 108; ++i) {
        int uid = input->slot_uids[i / 36][i % 36];
        if (uid <= 0) return 0;
        for (j = 0; j < i; ++j) if (uid == input->slot_uids[j / 36][j % 36]) return 0;
    }
    for (i = 0; i < 3; ++i) {
        if (input->bracket_decisions[i] > 4095u) return 0;
        for (j = 0; j < 36; ++j) {
            int k;
            for (k = 0; k < 36 && input->phase_seed[i][j].uid != input->slot_uids[i][k]; ++k) {}
            if (k == 36) return 0;
            for (k = 0; k < j; ++k) if (input->phase_seed[i][k].uid == input->phase_seed[i][j].uid) return 0;
        }
    }
    // Copy both live and immutable startup configurations directly from the
    // validated input. Do not chain large static-struct assignments here.
    memcpy(&startup_config, input, sizeof startup_config);
    memcpy(&config, input, sizeof config);
    status.configured = 1;
    status.world_epoch = 1;
    return 1;
}

static void __cdecl setup_locked(void *group)
{
    typedef int (__fastcall *record_uid)(void *, void *);
    void *marker;
    int i, mode;
    ++status.setup_calls;
    if (!status.configured) { status.last_error = 1; return; }
    // DATABASE records expose UID through virtual slot4. They are not runtime
    // COMP objects, so their identity must not be read at runtime COMP+14.
    marker = config.competition_lookup(config.database, NULL, 99000001);
    mode = marker ? 2 : 1;
    if (status.world_mode == 3 || (status.world_mode && status.world_mode != mode)) {
        status.world_mode = 3; status.last_error = 9; status.setup_status = 0; return;
    }
    status.world_mode = mode;
    if (!marker) { status.setup_status = 0; status.last_error = 0; return; } // untouched stock setup
    if (!*(void ***)marker || !(*(void ***)marker)[4]
        || ((record_uid)(*(void ***)marker)[4])(marker, NULL) != 99000001) {
        status.world_mode = 3; status.last_error = 9; status.setup_status = 0; return;
    }
    // Resolve the complete field before allocating or replacing a single COMP.
    for (i = 0; i < 108; ++i) {
        int uid = config.slot_uids[i / 36][i % 36];
        const unsigned char *team = config.team_lookup(config.database, NULL, uid);
        if (!team || *(const int *)(team + 0x14) != uid) {
            status.world_mode = 3; status.last_error = 9; status.setup_status = 0; return;
        }
    }
    status.setup_status = fm08_uefa_upgrade_group(group, &config.factory, &setup);
    status.last_error = status.setup_status < 1 ? 2 : 0;
}

// FM adopts the freshly constructed generic templates into its canonical
// DATABASE objects before asking for stage entrants. Template heap addresses
// are not durable runtime identities (actual X42 readback, 18 November).
// Bind the complete set atomically at that boundary; never accept a foreign
// receiver just because it has a matching UID or rebind after play has begun.
static int adopt_canonical_objects(void *receiver, int cup)
{
    static const int uids[4] = {1301394,1301396,1301398,99000001};
    static const int kinds[4] = {21,22,4,22};
    void *actual[4];
    int i,j;
    if (status.world_mode != 2 || status.setup_status < 1
        || (!load_paused && (status.event_sequence || status.entries[0] || status.entries[1] || status.entries[2]))) return 0;
    for (i=0;i<4;++i) {
        const unsigned char *object=config.competition_lookup(config.database,NULL,uids[i]);
        if (!object || *(void ***)object != config.factory.base_vtable
            || *(const int *)(object+0x14)!=uids[i] || object[0xE9]!=kinds[i]) return 0;
        actual[i]=(void *)object;
        for(j=0;j<i;++j)if(actual[j]==actual[i])return 0;
    }
    if (receiver && (cup<0 || cup>2 || receiver!=actual[cup==2?3:cup])) return 0;
    // Canonical registration must remain stable across the full validation.
    for(i=0;i<4;++i)if(config.competition_lookup(config.database,NULL,uids[i])!=actual[i])return 0;
    memcpy(setup.objects,actual,sizeof actual);
    return 1;
}
int __cdecl fm08_uefa_runtime_select_initial_season(unsigned int current_date,unsigned int entry_date)
{
    static const int uids[3]={1301394,1301396,99000001};
    static const unsigned char window[4]={6,0,5,1};
    unsigned char *objects[3];int i,year=0,target,result=0;
    if(!enter_state())return 0;
    if(!initial_mode_selected||!initial_qualifying||qualifying.abi||load_paused||full_state_restored
        ||!status.configured||status.world_mode!=2||status.setup_status<1||phase_season
        ||status.entry_calls||status.result_calls||status.completion_calls
        ||annual_phases_active||annual_phase_draw_attempted||!empty_phase_sport())goto done;
    // The explicit schema2 initial bundle covers native2006 and2007. Current
    // simulation may be earlier than the chosen entry (including a July start
    // being constructed in January), but never choose from that clock alone.
    result=-1;
    if((entry_date>>16)!=2007u||(entry_date&65535u)>364u
        ||((current_date>>16)!=2006u&&(current_date>>16)!=2007u)
        ||(current_date&65535u)>364u||current_date>entry_date)goto done;
    /* Pinned EUR settings E1A680 -> D637C0(7,5) store raw update day157
     * using common year1999. In native2007 this is June7, NOT July1.
     * Summer entry after that boundary must start the reviewed2007 cohort;
     * replaying2006 first would roll into a reputation-selected2007 cohort
     * before the manager sees the career (observed June30 entry).
     * January/February still use2006 and simulate earlier matches normally. */
    target=(entry_date&65535u)<157u?2006:2007;
    for(i=0;i<3;++i){
        int found;objects[i]=config.competition_lookup(config.database,NULL,uids[i]);
        if(!objects[i]||*(void ***)objects[i]!=config.factory.base_vtable
            ||*(int *)(objects[i]+0x14)!=uids[i]||objects[i][0xE9]!=(i?22:21)
            ||objects[i][0xD4]||memcmp(objects[i]+0xC8,window,4)
            ||objects[i][0xE5]!=1||*(unsigned short *)(objects[i]+0xE6)!=2000)goto done;
        found=*(unsigned short *)(objects[i]+0xD8);
        if((found!=2007&&found!=target)||(i&&found!=year))goto done;year=found;
    }
    // Preflight every identity before publishing even one word. No callbacks,
    // collectors, allocations, RNG or native history rotation in this commit.
    for(i=0;i<3;++i)if(setup.objects[i==2?3:i]!=objects[i]
        ||config.competition_lookup(config.database,NULL,uids[i])!=objects[i]
        ||*(unsigned short *)(objects[i]+0xD8)!=year)goto done;
    if(year==target){result=1;goto done;}
    for(i=0;i<3;++i)*(unsigned short *)(objects[i]+0xD8)=(unsigned short)target;
    result=2;
done:LeaveCriticalSection(&state_lock);return result;
}
int __cdecl fm08_uefa_runtime_bind_initial_cups(void)
{
    static const int uids[3]={1301394,1301396,99000001};
    const unsigned char *objects[3];int i,year=0,result=0;
    if(!enter_state())return 0;
    if(!initial_mode_selected||!initial_qualifying||qualifying.abi||load_paused||full_state_restored
        ||!status.configured||status.world_mode!=2||status.setup_status<1||!empty_phase_sport())goto done;
    for(i=0;i<3;++i){
        int found;objects[i]=config.competition_lookup(config.database,NULL,uids[i]);
        if(!objects[i]||*(void *const *)objects[i]!=config.factory.base_vtable)goto done; // another cup still registering its plain DB marker
        if(*(const int *)(objects[i]+0x14)!=uids[i]||objects[i][0xE9]!=(i?22:21)){result=-1;goto done;}
        found=*(const unsigned short *)(objects[i]+0xD8);
        if(found<1900)goto done;
        if(found>2200||(i&&found!=year)){result=-1;goto done;}year=found;
    }
    for(i=0;i<3;++i)if(config.competition_lookup(config.database,NULL,uids[i])!=objects[i]
        ||*(const unsigned short *)(objects[i]+0xD8)!=year){result=-1;goto done;}
    result=adopt_canonical_objects(NULL,-1)?1:-1;
done:LeaveCriticalSection(&state_lock);return result;
}

static int __fastcall collect_locked(void *comp, void *unused, void *node, void *array, int *passthrough)
{
    static const int starts[5] = {0, 8, 16, 20, 22}, sizes[5] = {16, 16, 8, 4, 2};
    int uid, cup;
    void *canonical;
    (void)unused;
    if (!status.configured) { status.last_error = 1; return 0; }
    if (!comp) { status.last_error = 4; return 0; }
    uid = *(int *)((unsigned char *)comp + 0x14);
    cup = cup_index(uid);
    // Preserve the original ABI and behavior for every other competition.
    if (cup < 0 || status.world_mode == 1) { *passthrough = 1; return 0; }
    ++status.entry_calls; status.last_uid = uid;
    status.last_stage = node ? config.stage_index(node, NULL) : -1;
    if (status.setup_status < 1) { status.last_error = 2; return 0; }
    canonical=config.competition_lookup(config.database,NULL,uid);
    if(canonical && *(void ***)canonical==config.factory.base_vtable && canonical!=comp) {
        status.last_error=9;return 0;
    }
    if (comp != setup.objects[cup == 2 ? 3 : cup]
        && (status.last_stage != 0 || !adopt_canonical_objects(comp,cup))) { status.last_error = 9; return 0; }
    if(status.last_stage>=6&&status.last_stage<=126){
        if(!qualifying.abi||!collect_qualifying(comp,cup,status.last_stage,array)){status.last_error=10;return 0;}
        ++status.entries[cup];status.last_error=0;return 1;
    }
    if(initial_qualifying){status.last_error=10;return 0;}
    if(qualifying.abi&&!annual_phases_active&&*(const unsigned short *)((const unsigned char *)comp+0xD8)==qualifying.season){
        // Annual league-phase publication needs a fresh solver seed and atomic
        // three-cup reset. Never fall through to last year's fixed108 field.
        status.last_error=10;return 0;
    }
    if (status.last_stage < 0 || status.last_stage > 5) {
        status.last_error = 3; return 0;
    }
    if (status.last_stage != 0) {
        int round = status.last_stage - 1, pairs[16];
        fm08_uefa_runtime_knockout *k = &knockout[cup];
        if (!k->bracket.abi || k->completed < starts[round]
            || !fm08_uefa_bracket_round(&k->bracket, round, k->winners, starts[round], pairs, sizes[round])) {
            status.last_error = 5; return 0;
        }
        if (!fm08_uefa_select_knockout(array, config.database, config.team_lookup, pairs, sizes[round])) {
            status.last_error = 4; return 0;
        }
    } else if (!fm08_uefa_select_entrants(array, config.database, config.team_lookup, config.slot_uids[cup], 36)) {
        status.last_error = 4; return 0;
    }
    ++status.entries[cup];
    return 1;
}

static void __cdecl read_status_locked(fm08_uefa_runtime_status *output)
{
    if (output) memcpy(output, &status, sizeof status);
}

int __cdecl fm08_uefa_runtime_read_final_pair(const void *comp,fm08_uefa_runtime_final_pair *out)
{
    static const int uids[3]={1301394,1301396,99000001};
    const unsigned char *p=comp,*stage;const void *const *stages;
    fm08_uefa_runtime_knockout *k;fm08_uefa_runtime_final_pair result={0};
    int c,pairs[2],actual[1],ok=0;
    if(!p||!out||!enter_state())return 0;
    for(c=0;c<3&&*(const int *)(p+0x14)!=uids[c];++c){}
    if(c<3&&status.configured&&status.world_mode==2&&status.setup_status>0&&!status.last_error
        &&status.world_epoch&&!load_paused&&!initial_qualifying&&*(const void *const *)p==config.factory.base_vtable
        &&comp==setup.objects[c==2?3:c]&&*(const unsigned short *)(p+0xD8)==phase_season
        &&(status.completed_stages[c]&(1u<<5))&&p[0xD4]>5){
        k=&knockout[c];stages=*(const void *const *const *)(p+0xD0);stage=stages?stages[5]:NULL;
        if(k->completed==23&&k->bracket.abi&&stage&&stage[0x18]==5&&stage[0x20]==1
            &&fm08_uefa_bracket_round(&k->bracket,4,k->winners,22,pairs,2)
            &&fm08_uefa_read_cup_winners(stage,comp,config.cup_vtable,pairs,2,actual)
            &&actual[0]==k->winners[22]&&(actual[0]==pairs[0]||actual[0]==pairs[1])){
            result.season=phase_season;result.epoch=status.world_epoch;result.winner=actual[0];
            result.runner=pairs[actual[0]==pairs[0]?1:0];
            if(result.winner>0&&result.runner>0&&result.winner!=result.runner){*out=result;ok=1;}
        }
    }
    LeaveCriticalSection(&state_lock);return ok;
}

static int __fastcall complete_locked(void *comp, void *unused, void *raw_stage)
{
    static const int starts[5] = {0, 8, 16, 20, 22}, sizes[5] = {16, 16, 8, 4, 2};
    const unsigned char *stage = (const unsigned char *)raw_stage;
    int uid, cup, index, games, i;
    (void)unused;
    if (!status.configured || !comp) { status.last_error = 1; return 0; }
    uid = *(int *)((unsigned char *)comp + 0x14); cup = cup_index(uid);
    if (cup < 0 || status.world_mode == 1) return 1;
    ++status.completion_calls;
    if (status.setup_status < 1) { status.last_error = 2; return 0; }
    if (comp != setup.objects[cup == 2 ? 3 : cup]) { status.last_error = 9; return 0; }
    {
        const void *source=fm08_uefa_completed_dependency(comp,stage,config.factory.base_vtable,
            config.league_vtable,config.cup_vtable);
        if(source&&config.competition_lookup(config.database,NULL,
            *(const int *)((const unsigned char *)source+0x14))==source)return 1;
        // The native dependency notification must reach original D7CFB0, but
        // never publish this OTHER cup's winners, masks, money or completion.
    }
    if (!stage || stage[0x20] != 1 || *(void *const *)(stage + 0x30) != comp)
        { status.last_error = 3; return 0; }
    index=stage[0x18];
    if(index>=6&&index<=126){
        if(load_paused&&qualifying.abi&&qualifying_node(cup,index)>=0)return 1;
        if(!qualifying.abi||!complete_qualifying(comp,cup,raw_stage,index)){status.last_error=10;return 0;}
        status.last_error=0;return 1; // publish transfers before generic stage dependencies reenter
    }
    if(index>5){status.last_error=3;return 0;}
    if(initial_qualifying){status.last_error=10;return 0;}
    if (index == 0) {
        fm08_uefa_rank_row seed[36], rows[36];
        fm08_uefa_bracket candidate;
        int ranked[36];
        memcpy(seed, config.phase_seed[cup], sizeof seed);
        for (i = 0; i < 36; ++i) {
            if (!config.discipline(comp, seed[i].uid, &seed[i].disciplinary_points)
                || seed[i].disciplinary_points < 0) { status.last_error = 7; return 0; }
        }
        games = cup == 2 ? 6 : 8;
        if (!fm08_uefa_read_league_statistics(stage, comp, config.league_vtable, games, seed, rows)
            || !fm08_uefa_rank_table(rows, 36, games, ranked)
            || !fm08_uefa_bracket_build(uid, ranked, 36, config.bracket_decisions[cup], &candidate)
            || (knockout[cup].bracket.abi && memcmp(&candidate, &knockout[cup].bracket, sizeof candidate))) {
            status.last_error = 6; return 0;
        }
        if (!fm08_uefa_apply_league_order(raw_stage, comp, config.league_vtable, games, ranked)
            || !fm08_uefa_runtime_table(uid, ranked, config.bracket_decisions[cup])) { status.last_error = 6; return 0; }
    } else {
        int round = index - 1, pairs[16], winners[8], combined[23];
        fm08_uefa_runtime_knockout *k = &knockout[cup];
        if (!k->bracket.abi || k->completed < starts[round]
            || !fm08_uefa_bracket_round(&k->bracket, round, k->winners, starts[round], pairs, sizes[round])
            || !fm08_uefa_read_cup_winners(stage, comp, config.cup_vtable, pairs, sizes[round], winners)) {
            status.last_error = 8; return 0;
        }
        memcpy(combined, k->winners, sizeof combined);
        memcpy(combined + starts[round], winners, (size_t)(sizes[round] / 2) * sizeof(int));
        // A duplicate notification must agree with the entire frozen prefix.
        if (!fm08_uefa_runtime_winners(uid, combined,
            k->completed > starts[round] + sizes[round] / 2 ? k->completed : starts[round] + sizes[round] / 2)) {
            status.last_error = 8; return 0;
        }
    }
    if (!(status.completed_stages[cup] & (1u << index))) {
        status.completed_stages[cup] |= 1u << index; ++status.event_sequence;
    }
    // Publish the table/winners BEFORE generic completion evaluates requirements
    // and reenters our collector for the next native stage.
    return 1;
}

static int __cdecl read_cards_locked(int uid, fm08_uefa_card_ledger *output)
{
    int cup = cup_index(uid);
    if (!status.configured || cup < 0 || !output) return 0;
    memcpy(output, &cards[cup], sizeof *output); return 1;
}

static int __cdecl discipline_locked(void *comp, int uid, int *points)
{
    int cup, i;
    if (!status.configured || !comp || !points) return 0;
    cup = cup_index(*(int *)((unsigned char *)comp + 0x14));
    if (cup < 0 || status.world_mode != 2 || status.setup_status < 1
        || comp != setup.objects[cup == 2 ? 3 : cup] || cards[cup].problem) return 0;
    for (i = 0; i < 36 && config.slot_uids[cup][i] != uid; ++i) {}
    if (i == 36 || cards[cup].games[i] != (cup == 2 ? 6 : 8)) return 0;
    *points = cards[cup].points[i]; return 1;
}

static int note_cards(int cup, void *comp, const unsigned char *stats)
{
    const unsigned char *fixture, *home, *away;
    fm08_uefa_card_fixture candidate;
    fm08_uefa_card_ledger *book = &cards[cup];
    int a, b, ia, ib, i, k, found;
    if (book->problem || !stats) return -1;
    if (*(const unsigned int *)stats != 0x01238B84 && *(const unsigned int *)stats != 0x01586E5C) return -1;
    fixture = *(const unsigned char *const *)(stats + 8);
    if (!fixture || *(void *const *)(fixture + 8) != comp) return -1;
    if (fixture[0x68] != 0) return 0; // discipline criterion is league-phase only
    home = *(const unsigned char *const *)(fixture + 0x1C);
    away = *(const unsigned char *const *)(fixture + 0x28);
    if (!home || !away || !fm08_uefa_read_match_cards(stats, &candidate.cards)) return -1;
    a = *(const int *)(home + 0x14); b = *(const int *)(away + 0x14);
    if (a == b) return -1;
    for (ia = 0; ia < 36 && config.slot_uids[cup][ia] != a; ++ia) {}
    for (ib = 0; ib < 36 && config.slot_uids[cup][ib] != b; ++ib) {}
    if (ia == 36 || ib == 36) return -1;
    found = 0;
    for (i = 0; i < 36; ++i) if (config.phase_seed[cup][i].uid == a)
        for (k = 0; k < (cup == 2 ? 6 : 8); ++k) if (config.phase_seed[cup][i].opponent_uids[k] == b) found = 1;
    if (!found) return -1;
    candidate.team_a = a < b ? a : b; candidate.team_b = a < b ? b : a;
    if (a > b) {
        int *pairs[5] = {candidate.cards.yellow, candidate.cards.straight_red, candidate.cards.second_yellow,
            candidate.cards.points, candidate.cards.players};
        for (i = 0; i < 5; ++i) { int t = pairs[i][0]; pairs[i][0] = pairs[i][1]; pairs[i][1] = t; }
    }
    for (i = 0; i < book->count; ++i) {
        if (book->fixtures[i].team_a == candidate.team_a && book->fixtures[i].team_b == candidate.team_b) {
            if (memcmp(&book->fixtures[i], &candidate, sizeof candidate)) return -1;
            ++status.duplicate_results; return 0;
        }
    }
    if (book->count >= (cup == 2 ? 108 : 144) || book->games[ia] >= (cup == 2 ? 6 : 8)
        || book->games[ib] >= (cup == 2 ? 6 : 8) || (status.completed_stages[cup] & 1u)) return -1;
    book->fixtures[book->count++] = candidate;
    book->points[ia] += candidate.cards.points[a < b ? 0 : 1];
    book->points[ib] += candidate.cards.points[a < b ? 1 : 0];
    ++book->games[ia]; ++book->games[ib]; ++status.event_sequence;
    return 1;
}

static void __cdecl result_from_caller_locked(void *comp, void *stats, unsigned int caller)
{
    int cup;
    if (!status.configured || !comp) { status.last_error = 1; return; }
    cup = cup_index(*(int *)((unsigned char *)comp + 0x14));
    if (!load_paused && cup >= 0 && status.world_mode == 2 && status.setup_status > 0 && caller == FM08_UEFA_RESULT_CALLER) {
        if (comp != setup.objects[cup == 2 ? 3 : cup]) { status.last_error = 9; return; }
        if(initial_qualifying)return; // no phase0 cards/results in pending first qualifiers
        ++status.result_calls;
        if (note_cards(cup, comp, (const unsigned char *)stats) < 0) {
            cards[cup].problem = 1; status.last_error = 7;
        }
    }
    // Always preserve native match processing exactly once. A failed collector
    // makes the discipline provider unavailable; it never invents zero points.

}

void __fastcall fm08_uefa_runtime_result(void *comp, void *unused, void *stats)
{
    (void)unused;
    fm08_uefa_runtime_result_from_caller(comp, stats, (unsigned int)_ReturnAddress());
}


int __cdecl fm08_uefa_runtime_configure(const fm08_uefa_runtime_config *input)
{ int r; if (!enter_state()) return 0; r = configure_locked(input); LeaveCriticalSection(&state_lock); return r; }
void __cdecl fm08_uefa_runtime_setup(void *group)
{ if (!enter_state()) return; setup_locked(group); LeaveCriticalSection(&state_lock); }
int __fastcall fm08_uefa_runtime_collect(void *comp, void *unused, void *node, void *array)
{
    int r, passthrough = 0;
    uefa_entrant_collector original;
    if (!enter_state()) return 0;
    r = collect_locked(comp, unused, node, array, &passthrough); original = config.original_collector;
    LeaveCriticalSection(&state_lock);
    return passthrough ? original(comp, NULL, node, array) : r;
}
void __fastcall fm08_uefa_runtime_complete(void *comp, void *unused, void *stage)
{
    int forward;
    uefa_stage_complete original;
    if (!enter_state()) return;
    forward = complete_locked(comp, unused, stage); original = config.original_completion;
    LeaveCriticalSection(&state_lock);
    if (forward) original(comp, NULL, stage);
}
void __cdecl fm08_uefa_runtime_result_from_caller(void *comp, void *stats, unsigned int caller)
{
    uefa_comp_result original;
    if (!enter_state()) return;
    result_from_caller_locked(comp, stats, caller);
    original = status.configured && comp ? config.original_result : NULL;
    LeaveCriticalSection(&state_lock);
    if (original) original(comp, NULL, stats);
}
int __cdecl fm08_uefa_runtime_table(int uid, const int *ranked, unsigned int bits)
{ int r; if (!enter_state()) return 0; r = table_locked(uid, ranked, bits); LeaveCriticalSection(&state_lock); return r; }
int __cdecl fm08_uefa_runtime_winners(int uid, const int *wins, int count)
{ int r; if (!enter_state()) return 0; r = winners_locked(uid, wins, count); LeaveCriticalSection(&state_lock); return r; }
int __cdecl fm08_uefa_runtime_read_knockout(int uid, fm08_uefa_runtime_knockout *out)
{ int r; if (!enter_state()) return 0; r = read_knockout_locked(uid, out); LeaveCriticalSection(&state_lock); return r; }
int __cdecl fm08_uefa_runtime_read_cards(int uid, fm08_uefa_card_ledger *out)
{ int r; if (!enter_state()) return 0; r = read_cards_locked(uid, out); LeaveCriticalSection(&state_lock); return r; }
int __cdecl fm08_uefa_runtime_discipline(void *comp, int uid, int *points)
{ int r; if (!enter_state()) return 0; r = discipline_locked(comp, uid, points); LeaveCriticalSection(&state_lock); return r; }
void __cdecl fm08_uefa_runtime_read_status(fm08_uefa_runtime_status *out)
{ if (!enter_state()) return; read_status_locked(out); LeaveCriticalSection(&state_lock); }
static void copy_phase_snapshot(fm08_uefa_runtime_snapshot *out)
{
    memset(out, 0, sizeof *out); out->abi = 1; out->bytes = sizeof *out;
    out->status = status;
    memcpy(out->slot_uids, config.slot_uids, sizeof out->slot_uids);
    memcpy(out->phase_seed, config.phase_seed, sizeof out->phase_seed);
    memcpy(out->bracket_decisions, config.bracket_decisions, sizeof out->bracket_decisions);
    memcpy(out->knockout, knockout, sizeof out->knockout);
    memcpy(out->cards, cards, sizeof out->cards);
}
int __cdecl fm08_uefa_runtime_export(fm08_uefa_runtime_snapshot *out, unsigned int capacity)
{
    if (!out || capacity != sizeof *out || !enter_state()) return 0;
    if (!status.configured || status.world_mode != 2 || status.setup_status < 1 || initial_qualifying || qualifying.abi || retired_events || full_state_restored) {
        LeaveCriticalSection(&state_lock); return 0;
    }
    copy_phase_snapshot(out);
    LeaveCriticalSection(&state_lock); return 1;
}

unsigned int __cdecl fm08_uefa_runtime_snapshot_size(void) { return sizeof(fm08_uefa_runtime_snapshot); }
unsigned int __cdecl fm08_uefa_runtime_full_snapshot_size(void) { return sizeof(fm08_uefa_runtime_full_snapshot); }

int __cdecl fm08_uefa_runtime_export_full(fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{
    int year;unsigned int watermark;
    if(!out||bytes!=sizeof *out||!enter_state())return 0;
    year=current_phase_season();
    if(!status.configured||status.world_mode!=2||status.setup_status<1||!year||!whole_watermark(&watermark)){
        LeaveCriticalSection(&state_lock);return 0;
    }
    memset(out,0,sizeof *out);out->abi=2;out->bytes=sizeof *out;out->phase_season=year;
    out->retired_events=retired_events;out->annual_flags=(annual_phases_active?1u:0u)|(annual_phase_draw_attempted?2u:0u)
        |((initial_qualifying||annual_holder_provenance)?4u:0u);
    out->event_sequence=watermark;copy_phase_snapshot(&out->phase);
    memcpy(&out->annual,&qualifying,sizeof qualifying);
    if(annual_phase_draw_attempted||(initial_qualifying&&qualifying.abi)){
        memcpy(&out->proposal,&annual_phase_input,sizeof annual_phase_input);
        memcpy(out->plans,annual_phase_plans,sizeof annual_phase_plans);
    }
    LeaveCriticalSection(&state_lock);return 1;
}

int __cdecl fm08_uefa_runtime_prepare_qualifying(const fm08_uefa_qualifying_state *plan,
    uefa_qualifying_draw_callback draw,void *context)
{
    int i,j,result=0;unsigned int current_events,retire_annual=0;
    if(!plan||!draw||!enter_state())return 0;
    if(!status.configured||initial_qualifying||status.world_mode!=2||status.setup_status<1||load_paused
        ||!fm08_uefa_qualifying_validate(plan))goto done;
    if(qualifying.abi){
        if(plan->season==qualifying.season){result=!memcmp(&qualifying,plan,sizeof qualifying)&&draw==qualifying_draw&&context==qualifying_context;goto done;}
        if(plan->season!=qualifying.season+1||phase_season!=qualifying.season||!annual_phases_active
            ||qualifying.completed!=0x7FFFFu||!whole_watermark(&current_events)
            ||history_ack_epoch!=status.world_epoch||history_ack_events!=current_events)goto done;
        retire_annual=1+fm08_uefa_qualifying_revision(&qualifying)+(annual_phase_draw_attempted?1u:0u)+1u;
        if((unsigned __int64)retired_events+retire_annual+status.event_sequence+1u>UINT_MAX)goto done;
    }
    if(fm08_uefa_qualifying_revision(plan)||fm08_uefa_qualifying_failed_node(plan)>=0)goto done;
    for(i=0;i<3;++i){
        const unsigned char *comp=setup.objects[i==2?3:i];
        if(status.completed_stages[i]!=63||!comp||*(const unsigned short *)(comp+0xD8)!=plan->season-1)goto done;
    }
    for(i=0;i<22;++i){
        fm08_uefa_qualifying_node node;
        if(!fm08_uefa_qualifying_node_info(plan,i,&node))goto done;
        for(j=0;j<node.direct;++j){
            const unsigned char *team=config.team_lookup(config.database,NULL,plan->direct[i][j]);
            if(!team||*(const int *)(team+0x14)!=plan->direct[i][j])goto done;
        }
    }
    phase_season=plan->season-1;
    retired_events+=retire_annual;
    annual_holder_provenance=annual_phases_active=annual_phase_draw_attempted=0;
    memset(&annual_phase_input,0,sizeof annual_phase_input);memset(annual_phase_plans,0,sizeof annual_phase_plans);
    history_ack_epoch=history_ack_events=0;
    qualifying=*plan;qualifying_draw=draw;qualifying_context=context;result=1;
done:
    LeaveCriticalSection(&state_lock);return result;
}

int __cdecl fm08_uefa_runtime_qualifying_round_size(const void *raw_comp,int stage,int *teams,int *matches)
{
    const unsigned char *comp=raw_comp;fm08_uefa_qualifying_node info;
    int cup,node,field[128],result=0;
    if(!teams||!matches||teams==matches||stage<6||fm08_uefa_runtime_stage_ready(comp,stage)!=1)return 0;
    if(!enter_state())return 0;
    cup=cup_index(*(const int *)(comp+0x14));node=qualifying_node(cup,stage);
    if(status.configured&&status.world_mode==2&&status.setup_status>0&&!load_paused&&qualifying.abi
        &&*(const unsigned short *)(comp+0xD8)==qualifying.season&&node>=0
        &&fm08_uefa_qualifying_node_info(&qualifying,node,&info)&&info.teams>=2&&info.teams<=128&&!(info.teams&1)
        &&fm08_uefa_qualifying_field(&qualifying,node,field,128)==info.teams){
        *teams=info.teams;*matches=info.teams/2;result=1;
    }
    LeaveCriticalSection(&state_lock);return result;
}
int __cdecl fm08_uefa_runtime_prepare_seeded_qualifying(const fm08_uefa_qualifying_state *plan,
    const fm08_uefa_qualifier_metadata *metadata,compdraw_rnd_t random,void *context,complg_log_t log)
{
    int result;fm08_uefa_qualifier_metadata old;compdraw_rnd_t old_random;
    void *old_context;complg_log_t old_log;
    if(!random||!log||!fm08_uefa_qualifier_metadata_valid(plan,metadata)||!enter_state())return 0;
    if(qualifying.abi&&plan->season==qualifying.season){
        result=!memcmp(metadata,&qualifying_metadata,sizeof *metadata)&&random==qualifying_random
            &&context==qualifying_random_context&&log==qualifying_log
            &&fm08_uefa_runtime_prepare_qualifying(plan,seeded_qualifying_draw,&qualifying_metadata);
        LeaveCriticalSection(&state_lock);return result;
    }
    old=qualifying_metadata;old_random=qualifying_random;old_context=qualifying_random_context;old_log=qualifying_log;
    qualifying_metadata=*metadata;qualifying_random=random;qualifying_random_context=context;qualifying_log=log;
    result=fm08_uefa_runtime_prepare_qualifying(plan,seeded_qualifying_draw,&qualifying_metadata);
    if(!result){qualifying_metadata=old;qualifying_random=old_random;qualifying_random_context=old_context;qualifying_log=old_log;}
    LeaveCriticalSection(&state_lock);return result;
}
int __cdecl fm08_uefa_runtime_enable_initial_qualifying(void)
{
    int result=0;
    if(!enter_state())return 0;
    if(status.configured&&!load_paused&&!full_state_restored&&!status.world_mode
        &&!status.setup_calls&&!status.entry_calls&&!status.completion_calls&&!status.result_calls
        &&!qualifying.abi&&!annual_phases_active&&!annual_phase_draw_attempted&&empty_phase_sport()){
        initial_qualifying=initial_mode_selected=1;result=1;
    }
    LeaveCriticalSection(&state_lock);return result;
}
int __cdecl fm08_uefa_runtime_prepare_initial_qualifying(const fm08_uefa_qualifying_state *plan,
    const fm08_uefa_qualifier_metadata *metadata,int holder,compdraw_rnd_t random,void *context,complg_log_t log)
{
    int c,i,j,result=0;
    if(!plan||!metadata||!random||!log||!enter_state())return 0;
    if(!initial_qualifying||!status.configured||status.world_mode!=2||status.setup_status<1||load_paused
        ||annual_phases_active||annual_phase_draw_attempted||!empty_phase_sport()
        ||!fm08_uefa_qualifier_metadata_valid(plan,metadata)||plan->drawn||plan->completed||plan->revision
        ||!initial_holder_valid(plan,holder)||current_phase_season()!=plan->season)goto done;
    if(qualifying.abi){
        result=!memcmp(plan,&qualifying,sizeof qualifying)&&!memcmp(metadata,&qualifying_metadata,sizeof *metadata)
            &&annual_phase_input.teams[0][0].uid==holder&&qualifying_random==random
            &&qualifying_random_context==context&&qualifying_log==log;
        goto done;
    }
    for(c=0;c<3;++c){
        const unsigned char *comp=setup.objects[c==2?3:c];
        if(!comp||*(const unsigned short *)(comp+0xD8)!=plan->season||comp[0xD4])goto done;
    }
    for(i=0;i<22;++i){
        fm08_uefa_qualifying_node node;
        if(!fm08_uefa_qualifying_node_info(plan,i,&node))goto done;
        for(j=0;j<node.direct;++j){
            int uid=plan->direct[i][j];const unsigned char *team=config.team_lookup(config.database,NULL,uid);
            if(!team||*(const int *)(team+0x14)!=uid)goto done;
        }
    }
    memcpy(&qualifying,plan,sizeof qualifying);memcpy(&qualifying_metadata,metadata,sizeof qualifying_metadata);
    qualifying_draw=seeded_qualifying_draw;qualifying_context=&qualifying_metadata;
    qualifying_random=random;qualifying_random_context=context;qualifying_log=log;
    phase_season=plan->season;
    memset(&annual_phase_input,0,sizeof annual_phase_input);annual_phase_input.abi=1;
    annual_phase_input.season=plan->season;annual_phase_input.teams[0][0].uid=holder;
    result=1;
done:LeaveCriticalSection(&state_lock);return result;
}
int __cdecl fm08_uefa_runtime_read_qualifying(fm08_uefa_qualifying_state *out,unsigned int bytes)
{
    int result=0;
    if(!out||bytes!=sizeof *out||!enter_state())return 0;
    if(qualifying.abi){*out=qualifying;result=1;}
    LeaveCriticalSection(&state_lock);return result;
}
int __cdecl fm08_uefa_runtime_draw_qualifying(int node)
{
    int result=0;if(!enter_state())return 0;
    if(status.configured&&status.world_mode==2&&status.setup_status>0&&qualifying.abi)result=draw_qualifying_locked(node);
    LeaveCriticalSection(&state_lock);return result;
}
int __cdecl fm08_uefa_runtime_acknowledge_qualifying(const fm08_uefa_qualifying_state *history,
    unsigned int bytes,unsigned int epoch,unsigned int watermark)
{
    unsigned int current;int i,result=0;
    if(!history||bytes!=sizeof *history||!enter_state())return 0;
    if(!status.configured||status.world_mode!=2||status.setup_status<1||load_paused
        ||epoch!=status.world_epoch||!qualifying.abi||!annual_phases_active
        ||phase_season!=qualifying.season||qualifying.completed!=0x7FFFFu
        ||memcmp(history,&qualifying,sizeof qualifying)||!whole_watermark(&current)||current!=watermark)goto done;
    for(i=0;i<3;++i)if(status.completed_stages[i]!=63||knockout[i].completed!=23)goto done;
    history_ack_epoch=epoch;history_ack_events=watermark;result=1;
done:LeaveCriticalSection(&state_lock);return result;
}

static int activate_phases(const fm08_uefa_phase_reseed *input,
    const complg_draw_t *plans,compdraw_rnd_t random,void *random_context,complg_log_t log,int draw_bracket)
{
    static const int uids[3]={1301394,1301396,99000001};
    fm08_uefa_runtime_config candidate;
    complg_draw_t accepted_plans[3];
    compdraw_team_t draw_teams[3][36];int placement[3][36],fields[3][36];
    int c,i,j,day,steps,result=0,holder;
    unsigned int old_watermark;
    if(!input||!plans||!random||!log||!enter_state())return 0;
    if(!status.configured||status.world_mode!=2||status.setup_status<1||load_paused||!qualifying.abi
        ||!fm08_uefa_qualifying_validate(&qualifying)||qualifying.completed!=0x7FFFFu
        ||input->abi!=1||input->season!=qualifying.season)goto done;
    if(annual_phases_active){
        result=!memcmp(input,&annual_phase_input,sizeof *input);
        for(c=0;c<3&&result;++c){
            complg_draw_t stored=annual_phase_plans[c];
            if(!memcmp(&plans[c],&stored,sizeof stored))continue;
            if(stored.have&FM08_UEFA_DRAW_POLICY_V1){stored.have=0x3F;stored.own=0;}
            if(memcmp(&plans[c],&stored,sizeof stored))result=0;
        }
        goto done;
    }
    if(annual_phase_draw_attempted||!whole_watermark(&old_watermark)||old_watermark>UINT_MAX-2u
        ||retired_events>UINT_MAX-status.event_sequence)goto done;
    if(qualifying_draw==seeded_qualifying_draw&&(!fm08_uefa_qualifier_metadata_valid(&qualifying,&qualifying_metadata)
        ||!phase_metadata_matches(input,&qualifying_metadata)))goto done;
    holder=initial_qualifying?annual_phase_input.teams[0][0].uid:knockout[0].winners[22];
    if(initial_qualifying&&(!empty_phase_sport()||!initial_holder_valid(&qualifying,holder)))goto done;
    if(input->teams[0][0].uid!=holder)goto done; // policyV1 retains the actual holder independent of shuffled slots
    // Validate all fields/matrices before the first call to the game RNG.
    for(c=0;c<3;++c){
        const unsigned char *comp=setup.objects[c==2?3:c];
        const void *const *stages;
        if(!comp||(!initial_qualifying&&(status.completed_stages[c]!=63||knockout[c].completed!=23))
            ||*(const unsigned short *)(comp+0xD8)!=input->season||input->bracket_decisions[c]>4095u
            ||plans[c].uid!=uids[c]||plans[c].stage!=0
            ||memcmp(plans[c].plan,fm08_uefa_phase_plan_cells[c],sizeof plans[c].plan)
            ||fm08_uefa_qualifying_field(&qualifying,19+c,fields[c],36)!=36)goto done;
        stages=*(const void *const *const *)(comp+0xD0);
        if(comp[0xD4]&&stages&&stages[0])goto done; // no reset over a built/live phase
        for(i=0;i<36;++i){
            const fm08_uefa_phase_seed_team *t=&input->teams[c][i];const unsigned char *team;
            int found=0;
            if(t->uid<=0||t->nation<=0||t->coefficient_milli<0||t->tie_order<1||t->tie_order>36)goto done;
            for(j=0;j<36;++j)if(fields[c][j]==t->uid)found=1;
            if(!found)goto done;
            for(j=0;j<i;++j)if(input->teams[c][j].uid==t->uid||input->teams[c][j].tie_order==t->tie_order)goto done;
            for(j=0;j<36;++j)if(t->coefficient_milli>input->teams[c][j].coefficient_milli
                &&t->tie_order>input->teams[c][j].tie_order)goto done;
            team=config.team_lookup(config.database,NULL,t->uid);
            if(!team||*(const int *)(team+0x14)!=t->uid)goto done;
            draw_teams[c][i].uid=t->uid;draw_teams[c][i].nation=t->nation;
            // Preserve actual coefficient separately. This rank-only sort key
            // supplies the frozen UEFA tie order to the draw solver,
            // avoiding its UID tiebreak; it is never written as a coefficient.
            draw_teams[c][i].coef=37-t->tie_order;
        }
        if(!fm08_uefa_draw_input_valid(&plans[c],draw_teams[c],36,log))goto done;
    }
    for(i=0;i<36&&fields[0][i]!=holder;++i){}
    if(i==36)goto done; // defending CL holder's verified direct place must exist
    annual_phase_draw_attempted=1; // no retry/reroll after spent RNG or solver failure
    memcpy(&annual_phase_input,input,sizeof annual_phase_input);memcpy(annual_phase_plans,plans,sizeof annual_phase_plans);
    if(draw_bracket)for(c=0;c<3;++c){
        int bits=random(random_context,4096);
        if(bits<0||bits>4095){status.last_error=11;log("UEFA %d phase bracket RNG failed; no automatic retry\n",input->season);goto done;}
        annual_phase_input.bracket_decisions[c]=(unsigned int)bits;
    }
    memcpy(&candidate,&config,sizeof candidate);
    for(c=0;c<3;++c){
        if(!fm08_uefa_draw_minimal(&plans[c],draw_teams[c],36,c==0?holder:0,random,random_context,
            placement[c],&steps,log,&accepted_plans[c])){status.last_error=11;goto done;}
        memset(candidate.phase_seed[c],0,sizeof candidate.phase_seed[c]);
        candidate.bracket_decisions[c]=annual_phase_input.bracket_decisions[c];
        for(i=0;i<36;++i)candidate.slot_uids[c][i]=input->teams[c][placement[c][i]].uid;
        for(i=0;i<36;++i){
            const fm08_uefa_phase_seed_team *t=&input->teams[c][placement[c][i]];
            fm08_uefa_rank_row *row=&candidate.phase_seed[c][i];
            row->uid=t->uid;row->disciplinary_points=-1;row->coefficient_milli=t->coefficient_milli;row->coefficient_tie_order=t->tie_order;
            for(day=0;day<plans[c].rows;++day){
                int other=plans[c].plan[day*COMPLG_DRAW_MAXSLOTS+i];if(other<0)other=-other;
                row->opponent_uids[day]=candidate.slot_uids[c][other-1];
            }
        }
    }
    // One commit after every cup's draw succeeded. No live native object is
    // modified here; generic construction now collects the fresh slot fields.
    retired_events+=status.event_sequence;phase_season=input->season;
    memcpy(annual_phase_plans,accepted_plans,sizeof accepted_plans);
    memcpy(&config,&candidate,sizeof config);memset(knockout,0,sizeof knockout);memset(cards,0,sizeof cards);
    memset(status.completed_stages,0,sizeof status.completed_stages);memset(status.entries,0,sizeof status.entries);
    status.event_sequence=0;status.result_calls=status.duplicate_results=0;status.last_error=0;
    annual_holder_provenance=initial_mode_selected;initial_qualifying=0;annual_phases_active=1;result=1;
done:
    LeaveCriticalSection(&state_lock);return result;
}

int __cdecl fm08_uefa_runtime_activate_phases(const fm08_uefa_phase_reseed *input,
    const complg_draw_t *plans,compdraw_rnd_t random,void *context,complg_log_t log)
{return activate_phases(input,plans,random,context,log,0);}

int __cdecl fm08_uefa_runtime_activate_seeded_phases(compdraw_rnd_t random,void *context,complg_log_t log)
{
    fm08_uefa_phase_reseed input;int fields[3][36],cup,i,j,k,result=0;
    if(!random||!log||!enter_state())return 0;
    if(!status.configured||status.world_mode!=2||status.setup_status<1||load_paused
        ||qualifying_draw!=seeded_qualifying_draw||!qualifying.abi||qualifying.completed!=0x7FFFFu
        ||!fm08_uefa_qualifier_metadata_valid(&qualifying,&qualifying_metadata))goto done;
    memset(&input,0,sizeof input);input.abi=1;input.season=qualifying.season;
    for(cup=0;cup<3;++cup){
        const unsigned char *owner=setup.objects[cup==2?3:cup];
        if(!owner||*(const unsigned short *)(owner+0xD8)!=qualifying.season)goto done;
        if(fm08_uefa_qualifying_field(&qualifying,19+cup,fields[cup],36)!=36)goto done;
        for(i=0;i<36;++i){
            fm08_uefa_phase_seed_team *out=&input.teams[cup][i];
            const fm08_uefa_qualifier_club *club;
            for(j=0;j<qualifying_metadata.count&&qualifying_metadata.clubs[j].uid!=fields[cup][i];++j){}
            if(j==qualifying_metadata.count)goto done;
            club=&qualifying_metadata.clubs[j];out->uid=club->uid;out->nation=club->nation;
            out->coefficient_milli=club->coefficient_milli;out->tie_order=1;
            for(j=0;j<qualifying_metadata.count;++j)if(qualifying_metadata.clubs[j].order<club->order)
                for(k=0;k<36;++k)if(fields[cup][k]==qualifying_metadata.clubs[j].uid)++out->tie_order;
        }
    }
    {
        int holder=(initial_qualifying||annual_phases_active)?annual_phase_input.teams[0][0].uid:knockout[0].winners[22];
        for(i=0;i<36&&input.teams[0][i].uid!=holder;++i){}
        if(i==36)goto done;
        if(i){fm08_uefa_phase_seed_team swap=input.teams[0][0];input.teams[0][0]=input.teams[0][i];input.teams[0][i]=swap;}
    }
    if(annual_phases_active)memcpy(input.bracket_decisions,annual_phase_input.bracket_decisions,sizeof input.bracket_decisions);
    result=activate_phases(&input,fm08_uefa_phase_draw_templates,random,context,log,1);
done:
    LeaveCriticalSection(&state_lock);return result;
}


int __cdecl fm08_uefa_runtime_begin_world(void *database, unsigned int epoch)
{
    if (!database || !epoch || !enter_state()) return 0;
    if (!status.configured || epoch <= status.world_epoch) { LeaveCriticalSection(&state_lock); return 0; }
    // This is a lifecycle reset, not permission to hot-reconfigure live objects.
    // No original callback runs here; lifecycle integration is still mandatory.
    memset(&status, 0, sizeof status); status.configured = 1; status.world_epoch = epoch;
    load_paused = 1;
    memset(&setup, 0, sizeof setup); memset(knockout, 0, sizeof knockout); memset(cards, 0, sizeof cards);
    memset(&qualifying,0,sizeof qualifying);qualifying_draw=NULL;qualifying_context=NULL;
    memset(&qualifying_metadata,0,sizeof qualifying_metadata);qualifying_random=NULL;qualifying_random_context=NULL;qualifying_log=NULL;
    // Loading an older career after an annual phase reseed must start from
    // the immutable startup configuration, not the most recently played year.
    memcpy(&config,&startup_config,sizeof config);config.database = database;
    initial_qualifying=annual_holder_provenance=annual_phases_active=annual_phase_draw_attempted=0;
    memset(&annual_phase_input,0,sizeof annual_phase_input);
    memset(annual_phase_plans,0,sizeof annual_phase_plans);
    phase_season=full_state_restored=0;retired_events=0;
    history_ack_epoch=history_ack_events=0;
    LeaveCriticalSection(&state_lock); return 1;
}

static int valid_saved_knockout(int cup, unsigned int mask, const fm08_uefa_runtime_knockout *saved)
{
    static const int uids[3] = {1301394, 1301396, 99000001};
    static const int totals[6] = {0,8,16,20,22,23}, sizes[5] = {16,16,8,4,2};
    fm08_uefa_bracket expected;
    int level = 0, i, j, round, pairs[16];
    if (mask > 63 || (mask && (mask & (mask + 1)))) return 0;
    if (!mask) {
        fm08_uefa_runtime_knockout empty;
        memset(&empty, 0, sizeof empty); return !memcmp(saved, &empty, sizeof empty);
    }
    for (i = 0; i < 6; ++i) if (mask & (1u << i)) level = i;
    if (saved->completed != totals[level]
        || !fm08_uefa_bracket_build(uids[cup], saved->bracket.ranked_uids, 36,
            config.bracket_decisions[cup], &expected)
        || memcmp(&expected, &saved->bracket, sizeof expected)) return 0;
    for (i = 0; i < 36; ++i) {
        for (j = 0; j < 36 && saved->bracket.ranked_uids[i] != config.slot_uids[cup][j]; ++j) {}
        if (j == 36) return 0;
    }
    for (round = 0; round < level; ++round) {
        int start = totals[round];
        if (!fm08_uefa_bracket_round(&expected, round, saved->winners, start, pairs, sizes[round])) return 0;
        for (i = 0; i < sizes[round] / 2; ++i)
            if (saved->winners[start + i] != pairs[i * 2] && saved->winners[start + i] != pairs[i * 2 + 1]) return 0;
    }
    for (i = saved->completed; i < 23; ++i) if (saved->winners[i]) return 0;
    return 1;
}

static int valid_saved_cards(int cup, unsigned int mask, const fm08_uefa_card_ledger *book)
{
    fm08_uefa_card_ledger rebuilt;
    int i, j, side, a, b, k, found, games = cup == 2 ? 6 : 8;
    if (book->problem || book->count < 0 || book->count > 36 * games / 2) return 0;
    memset(&rebuilt, 0, sizeof rebuilt);
    for (i = 0; i < book->count; ++i) {
        const fm08_uefa_card_fixture *event = &book->fixtures[i];
        if (event->team_a >= event->team_b) return 0;
        for (j = 0; j < i; ++j) if (book->fixtures[j].team_a == event->team_a && book->fixtures[j].team_b == event->team_b) return 0;
        for (a = 0; a < 36 && config.slot_uids[cup][a] != event->team_a; ++a) {}
        for (b = 0; b < 36 && config.slot_uids[cup][b] != event->team_b; ++b) {}
        if (a == 36 || b == 36) return 0;
        found = 0;
        for (j = 0; j < 36; ++j) if (config.phase_seed[cup][j].uid == event->team_a)
            for (k = 0; k < games; ++k) if (config.phase_seed[cup][j].opponent_uids[k] == event->team_b) found = 1;
        if (!found || ++rebuilt.games[a] > games || ++rebuilt.games[b] > games) return 0;
        for (side = 0; side < 2; ++side) {
            int yellow = event->cards.yellow[side], direct = event->cards.straight_red[side];
            int second = event->cards.second_yellow[side], points = event->cards.points[side];
            int players = event->cards.players[side];
            if (players < 1 || players > 23 || yellow < 0 || yellow > players * 2
                || direct < 0 || direct > players || second < 0 || second > players - direct
                || points < yellow + 3 * (direct + second) - 2 * second
                || points > yellow + 3 * (direct + second)) return 0;
        }
        rebuilt.points[a] += event->cards.points[0]; rebuilt.points[b] += event->cards.points[1];
        rebuilt.fixtures[rebuilt.count++] = *event;
    }
    if (memcmp(book, &rebuilt, sizeof rebuilt)) return 0;
    if (mask) for (i = 0; i < 36; ++i) if (book->games[i] != games) return 0;
    return 1;
}

static int restore_image(const fm08_uefa_runtime_snapshot *input,
    unsigned int bytes, unsigned int expected_epoch, int prepare)
{
    int i, j;
    unsigned int events = 0;
    if (!input || bytes != sizeof *input || !enter_state()) return 0;
    if (!status.configured || (prepare ? (!load_paused || status.world_mode == 3)
        : (status.world_mode != 2 || status.setup_status < 1))
        || expected_epoch != status.world_epoch || status.event_sequence
        || input->abi != 1 || input->bytes != sizeof *input || input->status.world_mode != 2
        || !input->status.configured || input->status.setup_status < 1
        || memcmp(input->slot_uids, config.slot_uids, sizeof config.slot_uids)
        || memcmp(input->phase_seed, config.phase_seed, sizeof config.phase_seed)
        || memcmp(input->bracket_decisions, config.bracket_decisions, sizeof config.bracket_decisions)) {
        LeaveCriticalSection(&state_lock); return 0;
    }
    for (i = 0; i < 3; ++i) {
        unsigned int mask = input->status.completed_stages[i];
        // Restore only into a fresh world, never over even manually frozen state.
        if (knockout[i].bracket.abi || cards[i].count || cards[i].problem
            || !valid_saved_knockout(i, mask, &input->knockout[i])
            || !valid_saved_cards(i, mask, &input->cards[i])) {
            LeaveCriticalSection(&state_lock); return 0;
        }
        events += (unsigned int)input->cards[i].count;
        for (j = 0; j < 6; ++j) if (mask & (1u << j)) ++events;
    }
    if (events != input->status.event_sequence) { LeaveCriticalSection(&state_lock); return 0; }
    // All three cups validated before the first state write. Runtime counters,
    // native pointers and current load epoch come from this process, not a file.
    memcpy(knockout, input->knockout, sizeof knockout); memcpy(cards, input->cards, sizeof cards);
    memcpy(status.completed_stages, input->status.completed_stages, sizeof status.completed_stages);
    status.event_sequence = events;
    if (!prepare) load_paused = 0;
    LeaveCriticalSection(&state_lock); return 1;
}

int __cdecl fm08_uefa_runtime_restore(const fm08_uefa_runtime_snapshot *input,
    unsigned int bytes, unsigned int expected_epoch)
{
    int result;if(!enter_state())return 0;
    result=!initial_qualifying&&restore_image(input,bytes,expected_epoch,0);
    LeaveCriticalSection(&state_lock);return result;
}

int __cdecl fm08_uefa_runtime_prepare_restore(const fm08_uefa_runtime_snapshot *input,
    unsigned int bytes, unsigned int expected_epoch)
{
    int result;if(!enter_state())return 0;
    result=!initial_qualifying&&restore_image(input,bytes,expected_epoch,1);
    LeaveCriticalSection(&state_lock);return result;
}

static int bytes_zero(const void *input,unsigned int count)
{
    const unsigned char *p=input;unsigned int i;
    for(i=0;i<count;++i)if(p[i])return 0;
    return 1;
}
static void full_check_log(const char *format,...){(void)format;}

static int valid_full_phase_seed(const fm08_uefa_runtime_snapshot *p)
{
    int c,i,j,k,day,games;
    for(c=0;c<3;++c){
        games=c==2?6:8;
        if(p->bracket_decisions[c]>4095u)return 0;
        for(i=0;i<36;++i){
            const fm08_uefa_rank_row *row=&p->phase_seed[c][i];int index=-1;
            if(p->slot_uids[c][i]<=0)return 0;
            for(j=0;j<c*36+i;++j)if(p->slot_uids[j/36][j%36]==p->slot_uids[c][i])return 0;
            for(j=0;j<36;++j)if(p->slot_uids[c][j]==row->uid)index=j;
            if(index<0||row->played||row->points||row->goals_for||row->goals_against||row->away_goals
                ||row->wins||row->away_wins||row->disciplinary_points!=-1||row->coefficient_milli<0
                ||row->coefficient_tie_order<1||row->coefficient_tie_order>36)return 0;
            for(j=0;j<i;++j)if(p->phase_seed[c][j].uid==row->uid
                ||p->phase_seed[c][j].coefficient_tie_order==row->coefficient_tie_order)return 0;
            for(j=0;j<36;++j)if(row->coefficient_milli>p->phase_seed[c][j].coefficient_milli
                &&row->coefficient_tie_order>p->phase_seed[c][j].coefficient_tie_order)return 0;
            for(day=0;day<games;++day){
                const fm08_uefa_rank_row *other=NULL;int reciprocal=0;
                if(row->opponent_uids[day]==row->uid)return 0;
                for(k=0;k<day;++k)if(row->opponent_uids[k]==row->opponent_uids[day])return 0;
                for(j=0;j<36;++j)if(p->phase_seed[c][j].uid==row->opponent_uids[day])other=&p->phase_seed[c][j];
                if(!other)return 0;
                for(k=0;k<games;++k)if(other->opponent_uids[k]==row->uid)reciprocal=1;
                if(!reciprocal)return 0;
            }
            for(day=games;day<8;++day)if(row->opponent_uids[day])return 0;
        }
    }
    return 1;
}

static int valid_full_proposal(const fm08_uefa_runtime_full_snapshot *p)
{
    static const int uids[3]={1301394,1301396,99000001};
    int c,i,j,day,field[36],slots[36];compdraw_team_t teams[36];
    if(!(p->annual_flags&2u)){
        if((p->annual_flags&4u)&&p->annual.abi){
            fm08_uefa_phase_reseed minimal;memset(&minimal,0,sizeof minimal);
            minimal.abi=1;minimal.season=p->annual.season;minimal.teams[0][0].uid=p->proposal.teams[0][0].uid;
            return initial_holder_valid(&p->annual,minimal.teams[0][0].uid)
                &&!memcmp(&minimal,&p->proposal,sizeof minimal)&&bytes_zero(p->plans,sizeof p->plans);
        }
        return bytes_zero(&p->proposal,sizeof p->proposal)&&bytes_zero(p->plans,sizeof p->plans);
    }
    if(p->annual.completed!=0x7FFFFu||p->proposal.abi!=1||p->proposal.season!=p->annual.season)return 0;
    if((p->annual_flags&4u)&&!initial_holder_valid(&p->annual,p->proposal.teams[0][0].uid))return 0;
    for(c=0;c<3;++c){
        const complg_draw_t *plan=&p->plans[c];
        if(plan->uid!=uids[c]||plan->stage!=0||p->proposal.bracket_decisions[c]>4095u
            ||memcmp(plan->plan,fm08_uefa_phase_plan_cells[c],sizeof plan->plan)
            ||fm08_uefa_qualifying_field(&p->annual,19+c,field,36)!=36)return 0;
        for(i=0;i<36;++i){
            const fm08_uefa_phase_seed_team *t=&p->proposal.teams[c][i];int found=0;
            if(t->uid<=0||t->nation<=0||t->coefficient_milli<0||t->tie_order<1||t->tie_order>36)return 0;
            for(j=0;j<36;++j)if(field[j]==t->uid)found=1;
            if(!found)return 0;
            for(j=0;j<i;++j)if(p->proposal.teams[c][j].uid==t->uid||p->proposal.teams[c][j].tie_order==t->tie_order)return 0;
            for(j=0;j<36;++j)if(t->coefficient_milli>p->proposal.teams[c][j].coefficient_milli
                &&t->tie_order>p->proposal.teams[c][j].tie_order)return 0;
            teams[i].uid=t->uid;teams[i].nation=t->nation;teams[i].coef=37-t->tie_order;
        }
        if(!fm08_uefa_draw_input_valid(plan,teams,36,full_check_log))return 0;
        if(!(p->annual_flags&1u))continue;
        if(p->phase.bracket_decisions[c]!=p->proposal.bracket_decisions[c])return 0;
        for(i=0;i<36;++i){
            const fm08_uefa_rank_row *row=NULL;
            for(j=0;j<36;++j)if(p->proposal.teams[c][j].uid==p->phase.slot_uids[c][i])break;
            if(j==36)return 0;slots[i]=j;
            for(j=0;j<36;++j)if(p->phase.phase_seed[c][j].uid==p->phase.slot_uids[c][i])row=&p->phase.phase_seed[c][j];
            if(!row||row->coefficient_milli!=p->proposal.teams[c][slots[i]].coefficient_milli
                ||row->coefficient_tie_order!=p->proposal.teams[c][slots[i]].tie_order)return 0;
            for(day=0;day<plan->rows;++day){
                int other=plan->plan[day*COMPLG_DRAW_MAXSLOTS+i];if(other<0)other=-other;
                if(row->opponent_uids[day]!=p->phase.slot_uids[c][other-1])return 0;
            }
        }
        // No RNG is consumed: verify the already frozen assignment. The
        // authenticated owner additionally binds the historical CL holder.
        if(!fm08_uefa_verify(plan,teams,36,c==0?(((p->annual_flags&4u)||(plan->have&FM08_UEFA_DRAW_POLICY_V1))
            ?p->proposal.teams[0][0].uid:p->phase.slot_uids[c][0]):0,
            slots,full_check_log))return 0;
    }
    return 1;
}

static int prepare_restore_full(const fm08_uefa_runtime_full_snapshot *p,
    unsigned int bytes,unsigned int expected_epoch,uefa_qualifying_draw_callback draw,void *context,int allow_initial)
{
    fm08_uefa_runtime_config original,candidate;
    unsigned __int64 events;int i,result=0;
    if(!p||bytes!=sizeof *p||!enter_state())return 0;
    if(!load_paused||full_state_restored||qualifying.abi||retired_events||phase_season
        ||p->abi!=2||p->bytes!=sizeof *p||p->phase_season<1900||p->phase_season>2200
        ||(p->annual_flags!=0&&p->annual_flags!=2&&p->annual_flags!=3
            &&(!allow_initial||(p->annual_flags!=4&&p->annual_flags!=6&&p->annual_flags!=7)))
        ||!valid_full_phase_seed(&p->phase))goto done;
    if((p->annual_flags&5u)==4u){
        if(p->retired_events||p->phase.status.event_sequence
            ||!bytes_zero(p->phase.status.completed_stages,sizeof p->phase.status.completed_stages)
            ||!bytes_zero(p->phase.knockout,sizeof p->phase.knockout)
            ||!bytes_zero(p->phase.cards,sizeof p->phase.cards))goto done;
    }
    events=(unsigned __int64)p->retired_events+p->phase.status.event_sequence;
    if(p->annual.abi){
        if(!draw||!fm08_uefa_qualifying_validate(&p->annual)
            ||p->annual.season!=p->phase_season+((p->annual_flags&5u)?0:1))goto done;
        events+=1u+fm08_uefa_qualifying_revision(&p->annual)+((p->annual_flags&2u)?1u:0u)+((p->annual_flags&1u)?1u:0u);
        if(!(p->annual_flags&5u))for(i=0;i<3;++i)
            if(p->phase.status.completed_stages[i]!=63||p->phase.knockout[i].completed!=23)goto done;
    }else if((p->annual_flags&&p->annual_flags!=4)||!bytes_zero(&p->annual,sizeof p->annual))goto done;
    if(events>UINT_MAX||p->event_sequence!=(unsigned int)events||!valid_full_proposal(p))goto done;
    memcpy(&original,&config,sizeof original);memcpy(&candidate,&config,sizeof candidate);
    memcpy(candidate.slot_uids,p->phase.slot_uids,sizeof candidate.slot_uids);
    memcpy(candidate.phase_seed,p->phase.phase_seed,sizeof candidate.phase_seed);
    memcpy(candidate.bracket_decisions,p->phase.bracket_decisions,sizeof candidate.bracket_decisions);
    // Recursive lock keeps candidate validation private. Legacy restore checks
    // every card/bracket before writing any result. On rejection restore the
    // config; no annual/phase book or RNG has changed.
    memcpy(&config,&candidate,sizeof config);
    if(!restore_image(&p->phase,sizeof p->phase,expected_epoch,1)){
        memcpy(&config,&original,sizeof config);goto done;
    }
    memcpy(&qualifying,&p->annual,sizeof qualifying);qualifying_draw=draw;qualifying_context=context;
    phase_season=p->phase_season;retired_events=p->retired_events;full_state_restored=1;
    annual_phases_active=(p->annual_flags&1u)!=0;annual_phase_draw_attempted=(p->annual_flags&2u)!=0;
    initial_qualifying=(p->annual_flags&5u)==4u;
    annual_holder_provenance=(p->annual_flags&5u)==5u;
    if(p->annual_flags&4u)initial_mode_selected=1;
    memcpy(&annual_phase_input,&p->proposal,sizeof annual_phase_input);
    memcpy(annual_phase_plans,p->plans,sizeof annual_phase_plans);result=1;
done:
    LeaveCriticalSection(&state_lock);return result;
}
int __cdecl fm08_uefa_runtime_prepare_restore_full(const fm08_uefa_runtime_full_snapshot *p,
    unsigned int bytes,unsigned int epoch,uefa_qualifying_draw_callback draw,void *context)
{return prepare_restore_full(p,bytes,epoch,draw,context,0);}

int __cdecl fm08_uefa_runtime_prepare_restore_seeded(const fm08_uefa_runtime_full_snapshot *p,
    unsigned int bytes,unsigned int epoch,const fm08_uefa_qualifier_metadata *metadata,
    compdraw_rnd_t random,void *context,complg_log_t log)
{
    fm08_uefa_qualifier_metadata old;compdraw_rnd_t old_random;void *old_context;complg_log_t old_log;int result;
    if(!p||bytes!=sizeof *p||(p->annual_flags&4u))return 0;
    if(!p->annual.abi)return fm08_uefa_runtime_prepare_restore_full(p,bytes,epoch,NULL,NULL);
    if(!random||!log||!fm08_uefa_qualifier_metadata_valid(&p->annual,metadata)||!enter_state())return 0;
    if(p->annual_flags&&!phase_metadata_matches(&p->proposal,metadata)){LeaveCriticalSection(&state_lock);return 0;}
    old=qualifying_metadata;old_random=qualifying_random;old_context=qualifying_random_context;old_log=qualifying_log;
    qualifying_metadata=*metadata;qualifying_random=random;qualifying_random_context=context;qualifying_log=log;
    result=fm08_uefa_runtime_prepare_restore_full(p,bytes,epoch,seeded_qualifying_draw,&qualifying_metadata);
    if(!result){qualifying_metadata=old;qualifying_random=old_random;qualifying_random_context=old_context;qualifying_log=old_log;}
    LeaveCriticalSection(&state_lock);return result;
}
int __cdecl fm08_uefa_runtime_prepare_restore_initial(const fm08_uefa_runtime_full_snapshot *p,
    unsigned int bytes,unsigned int epoch,const fm08_uefa_qualifier_metadata *metadata,
    compdraw_rnd_t random,void *context,complg_log_t log)
{
    fm08_uefa_qualifier_metadata old;compdraw_rnd_t old_random;void *old_context;complg_log_t old_log;int result;
    if(!p||bytes!=sizeof *p||(p->annual_flags!=4&&p->annual_flags!=6&&p->annual_flags!=7))return 0;
    if(!p->annual.abi)return prepare_restore_full(p,bytes,epoch,NULL,NULL,1);
    if(!random||!log||!fm08_uefa_qualifier_metadata_valid(&p->annual,metadata)||!enter_state())return 0;
    if((p->annual_flags&2u)&&!phase_metadata_matches(&p->proposal,metadata)){LeaveCriticalSection(&state_lock);return 0;}
    old=qualifying_metadata;old_random=qualifying_random;old_context=qualifying_random_context;old_log=qualifying_log;
    qualifying_metadata=*metadata;qualifying_random=random;qualifying_random_context=context;qualifying_log=log;
    result=prepare_restore_full(p,bytes,epoch,seeded_qualifying_draw,&qualifying_metadata,1);
    if(!result){qualifying_metadata=old;qualifying_random=old_random;qualifying_random_context=old_context;qualifying_log=old_log;}
    LeaveCriticalSection(&state_lock);return result;
}
int __cdecl fm08_uefa_runtime_finish_load(unsigned int epoch, unsigned int watermark)
{
    static const int uids[4] = {1301394,1301396,1301398,99000001};
    int i;unsigned int actual_watermark;
    if (!enter_state()) return 0;
    if (!whole_watermark(&actual_watermark)||!load_paused || !status.configured || status.world_epoch != epoch || actual_watermark != watermark
        || (status.world_mode != 1 && (status.world_mode != 2 || status.setup_status < 1))
        || (status.world_mode == 1 && watermark)) { LeaveCriticalSection(&state_lock); return 0; }
    if (status.world_mode == 2) for (i = 0; i < 4; ++i) {
        const unsigned char *object = setup.objects[i];
        // The native archive may have adopted fresh runtime objects. Resolve
        // ALL four canonical entries and validate their exact type/receiver.
        if (!object || *(void ***)object != config.factory.base_vtable || *(const int *)(object + 0x14) != uids[i]) {
            if(!adopt_canonical_objects(NULL,-1)){LeaveCriticalSection(&state_lock);return 0;}
            break;
        }
    }
    if(status.world_mode==2&&full_state_restored){
        for(i=0;i<3;++i){
            const unsigned char *object=setup.objects[i==2?3:i];int year=*(const unsigned short *)(object+0xD8);
            if(year!=phase_season&&(!qualifying.abi||annual_phases_active||year!=qualifying.season)){
                LeaveCriticalSection(&state_lock);return 0;
            }
            if(initial_qualifying){
                const void *const *stages=*(const void *const *const *)(object+0xD0);
                if(object[0xD4]&&stages&&stages[0]){LeaveCriticalSection(&state_lock);return 0;}
            }
        }
        if(qualifying.abi)for(i=0;i<22;++i){
            fm08_uefa_qualifying_node node;int j;
            if(!fm08_uefa_qualifying_node_info(&qualifying,i,&node)){LeaveCriticalSection(&state_lock);return 0;}
            for(j=0;j<node.direct;++j){
                int uid=qualifying.direct[i][j];const unsigned char *team=config.team_lookup(config.database,NULL,uid);
                if(!team||*(const int *)(team+0x14)!=uid){LeaveCriticalSection(&state_lock);return 0;}
            }
        }
    }
    load_paused = 0; LeaveCriticalSection(&state_lock); return 1;
}

int __cdecl fm08_uefa_runtime_ready(void)
{
    int ready;
    if (!enter_state()) return 0;
    ready = !load_paused && status.configured && (status.world_mode == 1 || (status.world_mode == 2 && status.setup_status > 0));
    LeaveCriticalSection(&state_lock); return ready;
}

int __cdecl fm08_uefa_runtime_stage_ready(const void *raw_comp,int stage)
{
    static const int required[5]={0,8,16,20,22};
    const unsigned char *comp=(const unsigned char *)raw_comp;
    fm08_uefa_qualifying_node info;
    int cup,year,node,field[128],result=-1;
    const void *canonical;
    if(!comp||!enter_state())return -1;
    if(!status.configured)goto done;
    cup=cup_index(*(const int *)(comp+0x14));
    if(cup<0||status.world_mode==1){result=2;goto done;}
    if(status.world_mode!=2||status.setup_status<1||load_paused)goto done;
    // Canonical identity can be validated before the first collector adopts
    // FM's runtime objects. This query must not perform that adoption itself.
    canonical=config.competition_lookup(config.database,NULL,*(const int *)(comp+0x14));
    // During initial registration this lookup may still name the plain DB
    // marker, not an ACTUAL_COMP. Match the existing collector's type guard;
    // a plain marker cannot displace our already-owned factory receiver.
    if(canonical&&*(void **const *)canonical!=config.factory.base_vtable)canonical=NULL;
    if((canonical&&canonical!=comp)
        ||(!canonical&&comp!=setup.objects[cup==2?3:cup])
        ||*(void **const *)comp!=config.factory.base_vtable)goto done;
    year=*(const unsigned short *)(comp+0xD8);
    if(year<1900||year>2200||stage<0||stage>(cup==1?10:12))goto done;
    if(stage>=6){
        result=0;
        if(!qualifying.abi||year!=qualifying.season)goto done;
        node=qualifying_node(cup,stage);
        if(node<0||!fm08_uefa_qualifying_node_info(&qualifying,node,&info)){result=-1;goto done;}
        if(!info.teams)goto done;
        // Forecast tokens suffice to freeze draws but NEVER to create native
        // fixtures. Every side must resolve to an actual club before creation.
        if(fm08_uefa_qualifying_field(&qualifying,node,field,128)!=info.teams)goto done;
        if(!(qualifying.drawn&(1u<<node))&&fm08_uefa_qualifying_failed_node(&qualifying)>=0)goto done;
        result=1;goto done;
    }
    if(initial_qualifying){result=0;goto done;}
    if(qualifying.abi&&year==qualifying.season){
        if(!annual_phases_active){result=0;goto done;}
    }else if((phase_season&&year!=phase_season)||(qualifying.abi&&year>qualifying.season))goto done;
    if(stage==0){result=1;goto done;}
    result=knockout[cup].bracket.abi&&knockout[cup].completed>=required[stage-1]?1:0;
done:
    LeaveCriticalSection(&state_lock);return result;
}
