#include "../../native/NewgenRoleShaping/FactoryObserver.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>

static fm08_newgen_factory_observer state;
static unsigned char player[0x200], attributes[0x1C+80], frame[0x60];
static unsigned char player_before[sizeof(player)], attributes_before[sizeof(attributes)];
static unsigned int checks;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;} } while(0)

int main(void)
{
    unsigned int i;
    const uint32_t startup[]={0x8828FD,0x88295C,0x8829AC,0x8829FC,
        0x882A4C,0x882A9C,0x882AEE,0x882B3C};
    const uint32_t seasonal[]={0x883BCD,0x883F0A,0x8840BA,0x8843B4,0x884496};
    for(i=0;i<8;++i) CHECK(fm08_newgen_factory_family(startup[i])==FM08_NEWGEN_STARTUP);
    for(i=0;i<5;++i) CHECK(fm08_newgen_factory_family(seasonal[i])==FM08_NEWGEN_SEASONAL);
    CHECK(fm08_newgen_factory_family(0x883BCC)==0);
    state.abi=FM08_NEWGEN_OBSERVER_ABI; state.bytes=sizeof(state); state.enabled=1;
    *(uint32_t *)player=0x015AB414; *(uint32_t *)(player+4)=0x015AB66C;
    *(uint32_t *)(player+0xEC)=0x015AB12C;
    *(uint32_t *)(player+0x100)=123456; *(uint32_t *)(player+0x104)=4321;
    *(int16_t *)(player+0x14)=90; *(int16_t *)(player+0x16)=140;
    *(void **)(player+0xCC)=attributes;
    for(i=0;i<80;++i) attributes[0x1C+i]=(unsigned char)(i<25?10:55);
    *(uint32_t *)(frame+0x3C)=seasonal[0];
    for(i=0;i<7;++i) ((uint32_t *)(frame+0x40))[i]=0xAA000000+i;
    memcpy(player_before,player,sizeof(player));
    memcpy(attributes_before,attributes,sizeof(attributes));
    CHECK(fm08_newgen_factory_observe(&state,player,frame,0x07D70065,0)==1);
    CHECK(state.count==1 && state.events[0].sequence==1 && !state.lock);
    CHECK(state.events[0].family==FM08_NEWGEN_SEASONAL && state.events[0].flags==7);
    CHECK(state.events[0].uid==123456 && state.events[0].person_index==4321);
    CHECK(state.events[0].ca==90 && state.events[0].pa==140);
    CHECK(state.events[0].donor_present==0);
    CHECK(state.events[0].raw_arguments[6]==0xAA000006);
    CHECK(state.events[0].thread_id==GetCurrentThreadId());
    CHECK(state.events[0].x87_control!=0 && state.events[0].packed_date==0x07D70065);
    CHECK(memcmp(player,player_before,sizeof(player))==0);
    CHECK(memcmp(attributes,attributes_before,sizeof(attributes))==0);
    *(uint32_t *)(frame+0x3C)=startup[0];
    CHECK(fm08_newgen_factory_observe(&state,player,frame,0,0xFFFFFFFF)==1);
    CHECK(state.events[1].family==FM08_NEWGEN_STARTUP && state.events[1].donor_present==1);
    *(uint32_t *)(frame+0x3C)=0xDEADBEEF;
    CHECK(fm08_newgen_factory_observe(&state,player,frame,0,0)==1);
    CHECK(state.events[2].family==0); /* Unknown stays a recorded unknown. */
    state.lock=1;
    CHECK(fm08_newgen_factory_observe(&state,player,frame,0,0)==0);
    CHECK(state.lock==1 && state.busy_drops==1 && state.count==3);
    state.lock=0;
    CHECK(fm08_newgen_factory_observe(&state,(void *)1,frame,0,0)==0);
    CHECK(fm08_newgen_factory_observe(&state,player,(void *)1,0,0)==0);
    CHECK(state.invalid_reads==2 && state.count==3 && !state.lock);
    state.enabled=0;
    CHECK(fm08_newgen_factory_observe(&state,(void *)1,(void *)1,0,0)==0);
    CHECK(state.invalid_reads==2); state.enabled=1;
    ++state.abi;
    CHECK(fm08_newgen_factory_observe(&state,player,frame,0,0)==0); --state.abi;
    /* Full ring is bounded and explicit; consumer must label partial evidence. */
    state.count=FM08_NEWGEN_OBSERVER_CAPACITY;
    CHECK(fm08_newgen_factory_observe(&state,player,frame,0,0)==1);
    CHECK(state.events[0].sequence==FM08_NEWGEN_OBSERVER_CAPACITY+1 && state.overwritten==1);
    state.count=LONG_MAX;
    CHECK(fm08_newgen_factory_observe(&state,player,frame,0,0)==0);
    CHECK(state.count==LONG_MAX && !state.lock && state.busy_drops==2);
    *(int16_t *)(player+0x14)=150; attributes[0x1C]=21;
    state.count=0;
    CHECK(fm08_newgen_factory_observe(&state,player,frame,0,0)==1);
    CHECK(state.events[0].flags==FM08_NEWGEN_TYPED);
    printf("PASS %u owned observer checks; no installer/trampoline/live FM access; frame ABI remains unproved\n",checks);
    return 0;
}
