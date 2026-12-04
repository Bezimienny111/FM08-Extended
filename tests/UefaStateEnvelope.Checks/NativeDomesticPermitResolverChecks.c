#include "../../native/EnglandDomesticPermit/DomesticPermitResolver.h"
#include <stdio.h>
#include <string.h>

typedef unsigned char byte;
static byte person_storage[0x400],*person=person_storage+0x80;
static byte frame[0xB0],pending[0x40],proposed[0x80],main_contract[0x80],loan[0x80];
static byte owner_club[0x120],buyer_club[0x120],owner_team[0x90],buyer_team[0x90];
static byte nation[0x200],wrapper[0x60],state[0x80],rules[0x60],event[0x20];
static byte transfer_manager[0x20],transfer[0x40];
static byte *contracts[2],*owner_teams[1],*buyer_teams[1],*transfers[26];
static uint32_t club_vtable[32],array_vtable[16],transfer_array_vtable[16],vbtable[2];
static const byte byte_getter[]={0x8A,0x44,0x24,0x04,0x84,0xC0,0x7C,0x11,0x3A,0x41,0x08,0x7D,0x0C,0x8B,0x49,0x04,0x0F,0xBE,0xC0,0x8B,0x04,0x81,0xC2,0x04,0x00};
static const byte int_getter[]={0x8B,0x44,0x24,0x04,0x85,0xC0,0x7C,0x0E,0x3B,0x41,0x08,0x7D,0x09,0x8B,0x49,0x04,0x8B,0x04,0x81,0xC2,0x04,0x00};
static const byte nation_getter[]={0x8B,0x81,0xDC,0,0,0,0xC3};
static uint32_t today=(2008u<<16)|300u,generation=1;static byte ready=1;
static unsigned checks;static int break_club_lookup;
#define U(p,o) (*(uint32_t *)((byte *)(p)+(o)))
#define P(p,o) (*(const void **)((byte *)(p)+(o)))
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL%d: %s\n",__LINE__,#x);return 1;}}while(0)
static const void *__fastcall person_lookup(void *db,void *unused,int index)
{(void)db;(void)unused;return index==23?person:NULL;}
static const void *__fastcall team_lookup(void *db,void *unused,int uid)
{(void)db;(void)unused;return uid==200?owner_team:uid==300?buyer_team:NULL;}
static const void *__fastcall club_lookup(void *db,void *unused,int uid)
{(void)db;(void)unused;if(break_club_lookup)return NULL;return uid==600?owner_club:uid==700?buyer_club:NULL;}
static const void *__fastcall nation_lookup(void *db,void *unused,int uid)
{(void)db;(void)unused;return uid==765?nation:NULL;}
static fm08_domestic_permit_binding binding;
static void set_date(byte *p,unsigned year,unsigned day)
{U(p,0)=0x154E4C0;*(short *)(p+4)=(short)day;*(unsigned short *)(p+6)=(unsigned short)year;}
static void setup(void)
{
    memset(person_storage,0,sizeof(person_storage));memset(frame,0,sizeof(frame));
    memset(main_contract,0,sizeof(main_contract));memset(proposed,0,sizeof(proposed));
    memset(pending,0,sizeof(pending));memset(owner_club,0,sizeof(owner_club));
    memset(buyer_club,0,sizeof(buyer_club));memset(owner_team,0,sizeof(owner_team));
    memset(buyer_team,0,sizeof(buyer_team));memset(nation,0,sizeof(nation));
    memset(transfer,0,sizeof(transfer));break_club_lookup=0;ready=1;today=(2008u<<16)|300u;
    U(person,0)=0x15AB12C;U(person,0x14)=100;U(person,0x18)=23;
    vbtable[1]=(uint32_t)-0x28;P(person,0x28)=vbtable;
    U(person,0x9C)=0x159CC44;P(person,0xA0)=contracts;person[0xA4]=2;
    contracts[0]=main_contract;contracts[1]=loan;U(loan,0)=0x154CF9C;P(loan,8)=buyer_club;
    U(main_contract,0)=0x12A7F74;P(main_contract,4)=person;P(main_contract,8)=owner_club;
    set_date(main_contract+0x14,2007,0);set_date(main_contract+0x1C,2010,180);
    U(proposed,0)=0x12A7F74;P(proposed,4)=person;P(proposed,8)=buyer_club;U(proposed,0x10)=0xFFFFFFFF;
    P(pending,4)=proposed;U(pending,0xC)=25;
    P(event,8)=person;P(event,0xC)=buyer_club;
    U(frame,0)=0x902345;P(frame,4)=person;P(frame,8)=buyer_team;
    U(frame,0xC)=1;U(frame,0x10)=0xFFFFFFFF;P(frame,0x24)=transfer;P(frame,0x9C)=event;
    U(rules,0)=0x165CEF4;
    club_vtable[0x6C/4]=(uint32_t)nation_getter;array_vtable[0x2C/4]=(uint32_t)byte_getter;
    P(owner_club,0)=club_vtable;U(owner_club,0x14)=600;P(owner_club,0x64)=array_vtable;
    owner_teams[0]=owner_team;P(owner_club,0x68)=owner_teams;owner_club[0x6C]=1;P(owner_club,0xDC)=nation;
    P(buyer_club,0)=club_vtable;U(buyer_club,0x14)=700;P(buyer_club,0x64)=array_vtable;
    buyer_teams[0]=buyer_team;P(buyer_club,0x68)=buyer_teams;buyer_club[0x6C]=1;P(buyer_club,0xDC)=nation;
    U(owner_team,0)=0x15A9E0C;U(owner_team,0x14)=200;P(owner_team,0x38)=owner_club;
    U(buyer_team,0)=0x15A9E0C;U(buyer_team,0x14)=300;P(buyer_team,0x38)=buyer_club;
    U(nation,0)=0x15AA73C;U(nation,0x14)=765;P(nation,0x1CC)=wrapper;
    P(wrapper,0x28)=state;P(state,0x5C)=rules;
    transfer_array_vtable[0x2C/4]=(uint32_t)int_getter;P(transfer_manager,8)=transfer_array_vtable;
    P(transfer_manager,0xC)=transfers;U(transfer_manager,0x10)=26;transfers[25]=transfer;
    memset(&binding,0,sizeof(binding));binding.database=&binding;
    binding.person_by_index=person_lookup;binding.team_by_uid=team_lookup;
    binding.club_by_uid=club_lookup;binding.nation_by_uid=nation_lookup;
    binding.packed_date=&today;binding.generation=&generation;binding.world_ready=&ready;
    binding.transfer_manager=transfer_manager;
}
static int resolve(fm08_domestic_permit_view *v)
{return fm08_domestic_permit_resolve(&binding,pending,frame,rules,v);}
int main(void)
{
    fm08_domestic_permit_view v;byte person_before[sizeof(person_storage)],main_before[sizeof(main_contract)];
    setup();memcpy(person_before,person_storage,sizeof(person_storage));memcpy(main_before,main_contract,sizeof(main_contract));
    CHECK(resolve(&v)==1);CHECK(v.person_uid==100 && v.contract_owner_uid==200 && v.buyer_uid==300);
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_APPROVE_DECISION);
    CHECK(!memcmp(person_before,person_storage,sizeof(person_storage)) && !memcmp(main_before,main_contract,sizeof(main_contract)));
    setup();set_date(main_contract+0x14,2009,0);CHECK(resolve(&v)==0);
    setup();set_date(main_contract+0x1C,2008,299);CHECK(resolve(&v)==0);
    setup();set_date(main_contract+0x1C,2008,300);CHECK(resolve(&v)==0);
    setup();break_club_lookup=1;CHECK(resolve(&v)==0);
    setup();U(proposed,0)=0x154CF9C;CHECK(resolve(&v)==0);
    setup();P(main_contract,8)=buyer_club;CHECK(resolve(&v)==0);
    setup();transfer[0x24]=0x14;CHECK(resolve(&v)==0);
    setup();transfers[25]=main_contract;CHECK(resolve(&v)==0);
    setup();P(nation,0x1CC)=NULL;CHECK(resolve(&v)==0);
    setup();U(frame,0)=0x902346;CHECK(resolve(&v)==0);
    setup();P(event,8)=NULL;CHECK(resolve(&v)==0);
    setup();binding.person_by_index=NULL;CHECK(resolve(&v)==0);
    setup();ready=0;CHECK(resolve(&v)==0);
    setup();P(pending,4)=(void *)1;CHECK(resolve(&v)==0);
    CHECK(v.abi==0 && v.bytes==0);
    setup();U(rules,0)=0x12345678;CHECK(resolve(&v)==1);
    CHECK(fm08_domestic_permit_policy(1,&v)==FM08_PERMIT_DEFER_NATIVE);
    printf("PASS %u owned typed resolver checks; no live callsite or native permit grant\n",checks);
    return 0;
}
