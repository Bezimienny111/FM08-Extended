#include "FactoryObserver.h"
#include <intrin.h>
#include <string.h>
#include <limits.h>
#ifdef FM08_PRIVATE_NEWGEN_SHAPING
#include "IntakeTrial.h"
#endif

uint32_t fm08_newgen_factory_family(uint32_t caller)
{
    switch(caller) {
    case 0x8828FD: case 0x88295C: case 0x8829AC: case 0x8829FC:
    case 0x882A4C: case 0x882A9C: case 0x882AEE: case 0x882B3C:
        return FM08_NEWGEN_STARTUP;
    case 0x883BCD: case 0x883F0A: case 0x8840BA: case 0x8843B4: case 0x884496:
        return FM08_NEWGEN_SEASONAL;
    default: return 0;
    }
}

int fm08_newgen_factory_observe(fm08_newgen_factory_observer *state,
    const void *player, const void *tail_stack, uint32_t packed_date, uint32_t donor_candidate)
{
    fm08_newgen_factory_event event;
    const unsigned char *p=(const unsigned char *)player;
    const unsigned char *stack=(const unsigned char *)tail_stack;
    const unsigned char *attributes;
    uint32_t i, ordinal;
    unsigned short control_word;
    if(!state || state->abi!=FM08_NEWGEN_OBSERVER_ABI ||
       state->bytes!=sizeof(*state) || !state->enabled) return 0;

    memset(&event,0,sizeof(event));
    __asm { fnstcw control_word }
    event.x87_control=control_word;
    event.thread_id=__readfsdword(0x24);
    event.packed_date=packed_date;
    event.donor_present=(uint16_t)(donor_candidate!=0);
    /* Read only: no native virtual calls, RNG, heap allocation, file I/O,
     * waiting or PLAYER writes. SEH contains stale/null diagnostic inputs. */
    __try {
        if(!p || !stack || *(const uint32_t *)p!=0x015AB414 ||
           *(const uint32_t *)(p+4)!=0x015AB66C ||
           *(const uint32_t *)(p+0xEC)!=0x015AB12C) {
            InterlockedIncrement(&state->invalid_reads); return 0;
        }
        event.player=(uint32_t)p;
        event.person=(uint32_t)(p+0xEC);
        event.uid=*(const uint32_t *)(p+0xEC+0x14);
        event.person_index=*(const uint32_t *)(p+0xEC+0x18);
        event.ca=*(const int16_t *)(p+0x14);
        event.pa=*(const int16_t *)(p+0x16);
        event.caller=*(const uint32_t *)(stack+0x3C);
        memcpy(event.raw_arguments,stack+0x40,sizeof(event.raw_arguments));
        attributes=*(const unsigned char *const *)(p+0xCC);
        memcpy(event.attributes,attributes+0x1C,sizeof(event.attributes));
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        InterlockedIncrement(&state->invalid_reads); return 0;
    }
    event.flags=FM08_NEWGEN_TYPED;
    if(event.ca>=1 && event.ca<=event.pa && event.pa<=200)
        event.flags|=FM08_NEWGEN_VALID_ABILITY;
    event.flags|=FM08_NEWGEN_VALID_RAW;
    for(i=0;i<80;++i) {
        if((i<25 && event.attributes[i]>20) ||
           (i>=25 && (event.attributes[i]<1 || event.attributes[i]>100)))
            event.flags&=~FM08_NEWGEN_VALID_RAW;
    }
    event.family=fm08_newgen_factory_family(event.caller);
    if(InterlockedCompareExchange(&state->lock,1,0)!=0) {
        InterlockedIncrement(&state->busy_drops); return 0;
    }
    /* No signed sequence rollover and no unbounded append/allocation. */
    if(state->count<0 || state->count==LONG_MAX) {
        InterlockedIncrement(&state->busy_drops);
        InterlockedExchange(&state->lock,0); return 0;
    }
    ordinal=(uint32_t)state->count;
    event.sequence=ordinal+1;
    state->events[ordinal%FM08_NEWGEN_OBSERVER_CAPACITY]=event;
    if(ordinal>=FM08_NEWGEN_OBSERVER_CAPACITY)
        InterlockedIncrement(&state->overwritten);
    InterlockedExchange(&state->count,(LONG)event.sequence);
    InterlockedExchange(&state->lock,0);
    return 1;
}

static int registered_contract(const unsigned char *person, const unsigned char *club)
{
    const unsigned char *aggregate=person-*(const int32_t *)(person-4)+0x24;
    const unsigned char *table=*(const unsigned char *const *)(aggregate+4);
    const unsigned char *const *items;
    const unsigned char *contract;
    uint32_t vt;
    int count, i, full=0;
    if(!table || aggregate+*(const int32_t *)(table+4)+4!=person) return 0;
    vt=*(const uint32_t *)(aggregate+0x78);
    if(vt!=0x0159CA74u && vt!=0x0159CB1Cu && vt!=0x0159CC44u) return 0;
    count=*(const signed char *)(aggregate+0x80);
    items=*(const unsigned char *const *const *)(aggregate+0x7C);
    if(!items || count<1) return 0;
    for(i=0;i<count;++i) {
        contract=items[i];
        if(!contract) return 0;
        vt=*(const uint32_t *)contract;
        if(vt==0x0154CF9Cu || vt==0x0157908Cu || vt==0x015794BCu || vt==0x0159A8E4u) continue;
        if(vt!=0x012A7F74u || *(const void *const *)(contract+4)!=person ||
           *(const void *const *)(contract+8)!=club || contract[0x0C]!=0) return 0;
        ++full;
    }
    return full==1;
}

#ifdef FM08_PRIVATE_NEWGEN_SHAPING
static uint32_t apply_profile_trial(fm08_newgen_factory_event *event,const unsigned char *player,
    unsigned char *target,uint32_t club_uid)
{
    const uint32_t checked=FM08_NEWGEN_REG_TRIAL_CHECKED;
    unsigned char proposed[80];
    MEMORY_BASIC_INFORMATION memory;
    uintptr_t offset;
    int status,write_started=0;
    if(event->donor_present || event->flags!=7) return 0;
    if(!fm08_newgen_trial_matrix_matches()) return checked|FM08_NEWGEN_REG_TRIAL_REFUSED;
    status=fm08_newgen_trial_propose(event->attributes,event->ca,event->pa,
        event->uid,club_uid,event->packed_date,proposed);
    if(status!=1) return checked|(status<0?FM08_NEWGEN_REG_TRIAL_REFUSED:0);
    if(!VirtualQuery(target,&memory,sizeof(memory)) || memory.State!=MEM_COMMIT ||
       memory.Protect!=PAGE_READWRITE || memory.RegionSize<sizeof(proposed))
        return checked|FM08_NEWGEN_REG_TRIAL_REFUSED;
    offset=(uintptr_t)target-(uintptr_t)memory.BaseAddress;
    if(offset>memory.RegionSize-sizeof(proposed))
        return checked|FM08_NEWGEN_REG_TRIAL_REFUSED;
    __try {
        if(*(const unsigned char *const *)(player+0xCC)+0x1C!=target ||
           *(const int16_t *)(player+0x14)!=event->ca || *(const int16_t *)(player+0x16)!=event->pa ||
           memcmp(target,event->attributes,80)) return checked|FM08_NEWGEN_REG_TRIAL_REFUSED;
        write_started=1;
        memcpy(target,proposed,sizeof(proposed));
        if(*(const int16_t *)(player+0x14)==event->ca &&
           *(const int16_t *)(player+0x16)==event->pa && !memcmp(target,proposed,sizeof(proposed))) {
            event->applied_profile_hash=fm08_newgen_trial_profile_hash(proposed);
            return checked|FM08_NEWGEN_REG_TRIAL_APPLIED;
        }
        memcpy(target,event->attributes,80);
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        /* A changed or released region may no longer support rollback. */
        __try {
            if(write_started && *(const unsigned char *const *)(player+0xCC)+0x1C==target)
                memcpy(target,event->attributes,80);
        }
        __except(EXCEPTION_EXECUTE_HANDLER) { }
    }
    return checked|FM08_NEWGEN_REG_TRIAL_REFUSED;
}
#endif

void fm08_newgen_factory_registered(fm08_newgen_factory_observer *state,
    uint32_t site, const void *raw_person, const void *raw_club, uint32_t packed_date)
{
    const unsigned char *person=(const unsigned char *)raw_person;
    const unsigned char *club=(const unsigned char *)raw_club;
    const unsigned char *player, *attributes;
    const unsigned char *const *vtable;
    const unsigned char nation_getter[]={0x8B,0x81,0xDC,0,0,0,0xC3};
    unsigned char profile[80];
    int16_t ca, pa;
    uint32_t caller, uid, index, club_uid, flags, ordinal, limit, thread;
    fm08_newgen_factory_event *event;
    switch(site) {
    case 0x883F26: caller=0x883F0A; break;
    case 0x8840D5: caller=0x8840BA; break;
    case 0x8843CD: caller=0x8843B4; break;
    default: return;
    }
    if(!state || state->abi!=FM08_NEWGEN_OBSERVER_ABI ||
       state->bytes!=sizeof(*state) || !state->enabled) return;
    InterlockedIncrement(&state->registration_seen);
    __try {
        if(!person || !club || *(const uint32_t *)person!=0x015AB12Cu ||
           *(const int32_t *)(person-4)!=0) __leave;
        player=person-0xEC;
        if(*(const uint32_t *)player!=0x015AB414u ||
           *(const uint32_t *)(player+4)!=0x015AB66Cu) __leave;
        vtable=*(const unsigned char *const *const *)club;
        if(!vtable || !vtable[0x6C/4] ||
           memcmp(vtable[0x6C/4],nation_getter,sizeof(nation_getter))) __leave;
        uid=*(const uint32_t *)(person+0x14);
        index=*(const uint32_t *)(person+0x18);
        club_uid=*(const uint32_t *)(club+0x14);
        if(!uid || !club_uid || uid>INT_MAX || club_uid>INT_MAX) __leave;
        ca=*(const int16_t *)(player+0x14);
        pa=*(const int16_t *)(player+0x16);
        attributes=*(const unsigned char *const *)(player+0xCC);
        memcpy(profile,attributes+0x1C,sizeof(profile));
        flags=registered_contract(person,club)?FM08_NEWGEN_REG_FULL_CONTRACT:0;
        if(InterlockedCompareExchange(&state->lock,1,0)!=0) __leave;
        ordinal=(uint32_t)state->count;
        limit=ordinal>FM08_NEWGEN_OBSERVER_CAPACITY?ordinal-FM08_NEWGEN_OBSERVER_CAPACITY:0;
        thread=__readfsdword(0x24);
        while(ordinal>limit) {
            event=&state->events[(ordinal-1)%FM08_NEWGEN_OBSERVER_CAPACITY];
            if(event->thread_id==thread) {
                if(event->sequence==ordinal && event->caller==caller && !event->registration_site &&
                   event->packed_date==packed_date && event->person==(uint32_t)person &&
                   event->player==(uint32_t)player && event->uid==uid && event->person_index==index) {
                    if(event->ca==ca && event->pa==pa) flags|=FM08_NEWGEN_REG_SAME_ABILITY;
                    if(!memcmp(event->attributes,profile,sizeof(profile))) flags|=FM08_NEWGEN_REG_SAME_PROFILE;
#ifdef FM08_PRIVATE_NEWGEN_SHAPING
                    if(flags==7)
                        flags|=apply_profile_trial(event,player,(unsigned char *)attributes+0x1C,club_uid);
#endif
                    event->registration_site=site;
                    event->club_uid=club_uid;
                    event->registration_flags=flags;
                    InterlockedIncrement(&state->registration_matched);
                    InterlockedExchange(&state->lock,0);
                    return;
                }
                break;
            }
            --ordinal;
        }
        InterlockedExchange(&state->lock,0);
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        /* Only game reads before taking the owned diagnostic lock can fault. */
    }
    InterlockedIncrement(&state->registration_unmatched);
}
