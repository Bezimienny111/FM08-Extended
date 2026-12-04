#include "DomesticPermitResolver.h"
#include <limits.h>
#include <string.h>

typedef unsigned char byte;
static const byte byte_getter[]={0x8A,0x44,0x24,0x04,0x84,0xC0,0x7C,0x11,0x3A,0x41,0x08,0x7D,0x0C,0x8B,0x49,0x04,0x0F,0xBE,0xC0,0x8B,0x04,0x81,0xC2,0x04,0x00};
static const byte int_getter[]={0x8B,0x44,0x24,0x04,0x85,0xC0,0x7C,0x0E,0x3B,0x41,0x08,0x7D,0x09,0x8B,0x49,0x04,0x8B,0x04,0x81,0xC2,0x04,0x00};
static const byte nation_getter[]={0x8B,0x81,0xDC,0,0,0,0xC3};

static int valid_date(uint32_t packed)
{
    unsigned year=packed>>16,day=packed&65535u;
    return year>=1901 && year<=2199 && day<365u+(year%4==0 && (year%100!=0 || year%400==0));
}
static int embedded_date(const byte *p,uint32_t *packed)
{
    unsigned short year;short day;
    if(*(const uint32_t *)p!=0x0154E4C0u)return 0;
    day=*(const short *)(p+4);year=*(const unsigned short *)(p+6);
    if(day<0)return 0;
    *packed=((uint32_t)year<<16)|(unsigned short)day;
    return valid_date(*packed);
}
static int canonical(const fm08_domestic_permit_binding *b,
    const byte *p,fm08_permit_lookup lookup,int *uid)
{
    int n;if(!p)return 0;n=*(const int *)(p+0x14);
    if(n<=0 || lookup(b->database,NULL,n)!=p)return 0;
    *uid=n;return 1;
}
static int club_rules(const fm08_domestic_permit_binding *b,const byte *club,
    const byte **team_out,const byte **rules_out,int *team_uid)
{
    const byte *vt,*getter,*nation,*wrapper,*state,*rules,*team,*country;
    const byte *const *data;signed char count;int ignored;
    if(!canonical(b,club,b->club_by_uid,&ignored))return 0;
    vt=*(const byte *const *)club;if(!vt)return 0;
    getter=*(const byte *const *)(vt+0x6C);
    if(!getter || memcmp(getter,nation_getter,sizeof(nation_getter)))return 0;
    vt=*(const byte *const *)(club+0x64);if(!vt)return 0;
    getter=*(const byte *const *)(vt+0x2C);
    if(!getter || memcmp(getter,byte_getter,sizeof(byte_getter)))return 0;
    count=*(const signed char *)(club+0x6C);data=*(const byte *const *const *)(club+0x68);
    if(count<1 || !data)return 0;team=data[0];
    if(!team || *(const uint32_t *)team!=0x015A9E0Cu ||
       !canonical(b,team,b->team_by_uid,team_uid) ||
       *(const byte *const *)(team+0x38)!=club || team[0x40]!=0 ||
       *(const uint32_t *)(team+0x3C)!=0)return 0;
    nation=*(const byte *const *)(club+0xDC);
    if(!nation || *(const uint32_t *)nation!=0x015AA73Cu ||
       !canonical(b,nation,b->nation_by_uid,&ignored))return 0;
    /* CA5890 existing branches, then8DA440. Never allocate generic fallback. */
    wrapper=*(const byte *const *)(nation+0x1CC);
    if(!wrapper){country=*(const byte *const *)(nation+0xC8);
        if(!country)return 0;wrapper=*(const byte *const *)(country+0x7C);}
    if(!wrapper)return 0;state=*(const byte *const *)(wrapper+0x28);
    if(!state)return 0;rules=*(const byte *const *)(state+0x5C);
    if(!rules)return 0;
    if(*(const byte *const *)(team+0x38)!=club || data!=*(const byte *const *const *)(club+0x68)
       || count!=*(const signed char *)(club+0x6C) || data[0]!=team
       || nation!=*(const byte *const *)(club+0xDC) || rules!=*(const byte *const *)(state+0x5C))return 0;
    *team_out=team;*rules_out=rules;return 1;
}
int fm08_domestic_permit_resolve(const fm08_domestic_permit_binding *b,
    const void *pending_esi,const void *entry_stack,const void *rules_ecx,
    fm08_domestic_permit_view *out)
{
    fm08_domestic_permit_view v;
    const byte *stack=(const byte *)entry_stack,*pending=(const byte *)pending_esi;
    const byte *person,*event,*proposed,*buyer,*aggregate,*adjusted,*vb,*contract,*owner=NULL;
    const byte *owner_team,*buyer_team,*owner_rules,*buyer_rules,*transfer,*vt,*getter;
    const byte *const *items,*const *transfers;
    byte frame_before[20],pending_before[0x2C],proposed_before[0x14],main_before[0x24];
    const byte *main_contract=NULL;uint32_t date,generation,start,end,index,uid;
    signed char count;int i,j,active=0,transfer_count;uint32_t array_vt;
    if(!out)return 0;memset(out,0,sizeof(*out));memset(&v,0,sizeof(v));
    if(!b || !b->database || !b->person_by_index || !b->team_by_uid ||
       !b->club_by_uid || !b->nation_by_uid || !b->packed_date || !b->generation ||
       !b->world_ready || !b->transfer_manager || !pending || !stack || !rules_ecx)return 0;
    __try{
        generation=*b->generation;date=*b->packed_date;
        if(!generation || !*b->world_ready || !valid_date(date) || *(const uint32_t *)stack!=0x00902345u)return 0;
        memcpy(frame_before,stack,sizeof(frame_before));memcpy(pending_before,pending,sizeof(pending_before));
        person=*(const byte *const *)(stack+4);event=*(const byte *const *)(stack+0x9C);
        proposed=*(const byte *const *)(pending+4);
        if(!person || !event || !proposed || *(const uint32_t *)person!=0x015AB12Cu ||
           *(const byte *const *)(event+8)!=person || *(const uint32_t *)proposed!=0x012A7F74u ||
           *(const byte *const *)(proposed+4)!=person || proposed[0x0C]!=0)return 0;
        uid=*(const uint32_t *)(person+0x18);
        if(uid>INT_MAX || b->person_by_index(b->database,NULL,(int)uid)!=person)return 0;
        v.person_uid=*(const int *)(person+0x14);if(v.person_uid<=0)return 0;
        buyer=*(const byte *const *)(event+0x0C);
        if(!buyer || *(const byte *const *)(proposed+8)!=buyer ||
           *(const uint32_t *)(proposed+0x10)!=*(const uint32_t *)(stack+0x10))return 0;
        memcpy(proposed_before,proposed,sizeof(proposed_before));
        adjusted=person-*(const int *)(person-4);aggregate=adjusted+0x24;
        vb=*(const byte *const *)(aggregate+4);
        if(!vb || aggregate+*(const int *)(vb+4)+4!=person)return 0;
        array_vt=*(const uint32_t *)(aggregate+0x78);
        if(array_vt!=0x0159CA74u && array_vt!=0x0159CB1Cu && array_vt!=0x0159CC44u)return 0;
        count=*(const signed char *)(aggregate+0x80);items=*(const byte *const *const *)(aggregate+0x7C);
        if(count<1 || !items)return 0;
        for(i=0;i<count;++i){
            contract=items[i];if(!contract)return 0;
            for(j=0;j<i;++j)if(items[j]==contract)return 0;
            array_vt=*(const uint32_t *)contract;
            if(array_vt==0x0154CF9Cu || array_vt==0x0157908Cu || array_vt==0x015794BCu || array_vt==0x0159A8E4u)continue;
            if(array_vt!=0x012A7F74u || *(const byte *const *)(contract+4)!=person || contract[0x0C]!=0)return 0;
            if(!embedded_date(contract+0x14,&start) || !embedded_date(contract+0x1C,&end) || start>=end)return 0;
            /* Boundary-day semantics remain unresolved: preserve native behavior. */
            if(date==start || date==end)return 0;
            if(start<date && date<end){++active;owner=*(const byte *const *)(contract+8);
                main_contract=contract;memcpy(main_before,contract,sizeof(main_before));}
        }
        if(active!=1 || !owner || owner==buyer)return 0;
        if(!club_rules(b,owner,&owner_team,&owner_rules,&v.contract_owner_uid) ||
           !club_rules(b,buyer,&buyer_team,&buyer_rules,&v.buyer_uid) ||
           buyer_team!=*(const byte *const *)(stack+8) || buyer_rules!=rules_ecx)return 0;
        transfer=*(const byte *const *)(stack+0x24);index=*(const uint32_t *)(pending+0x0C);
        vt=*(const byte *const *)((const byte *)b->transfer_manager+8);if(!vt)return 0;
        getter=*(const byte *const *)(vt+0x2C);
        if(!getter || memcmp(getter,int_getter,sizeof(int_getter)))return 0;
        transfers=*(const byte *const *const *)((const byte *)b->transfer_manager+0x0C);
        transfer_count=*(const int *)((const byte *)b->transfer_manager+0x10);
        if(!transfer || !transfers || transfer_count<1 || transfer_count>1000000 || index>=(uint32_t)transfer_count || transfers[index]!=transfer)return 0;
        switch(transfer[0x24]){case 2:case 3:case 0x14:case 0x0F:case 0x19:case 0x10:case 4:return 0;default:break;}
        v.abi=FM08_DOMESTIC_PERMIT_ABI;v.bytes=sizeof(v);
        v.owner_rules_vtable=*(const uint32_t *)owner_rules;v.buyer_rules_vtable=*(const uint32_t *)buyer_rules;
        v.transaction_kind=FM08_PERMIT_PERMANENT_PURCHASE;
        v.canonical_person=v.canonical_owner=v.canonical_buyer=1;
        v.unique_active_main_contract=v.buyer_matches_request=1;v.cancelled_or_failed=0;
        if(*b->generation!=generation || *b->packed_date!=date || !*b->world_ready ||
           memcmp(frame_before,stack,sizeof(frame_before)) || memcmp(pending_before,pending,sizeof(pending_before)) ||
           memcmp(proposed_before,proposed,sizeof(proposed_before)) || memcmp(main_before,main_contract,sizeof(main_before)) ||
           items!=*(const byte *const *const *)(aggregate+0x7C) || count!=*(const signed char *)(aggregate+0x80) ||
           transfers[index]!=transfer)return 0;
        *out=v;return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
