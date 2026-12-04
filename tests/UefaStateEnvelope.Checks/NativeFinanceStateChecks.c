#define main finance_component_main
#include "NativeFinanceChecks.c"
#undef main
#include "Fm08UefaFinanceState.h"
#include <stddef.h>
#include <stdlib.h>

static fm08_uefa_finance_state *callback_state;
static int callback_calls,callback_fail,reentry_refused;
static int __cdecl state_credit(void *ctx,int uid,int amount,int income)
{
    int e=77;(void)ctx;
    ++callback_calls;
    if(callback_calls==1){
        if(!fm08_uefa_finance_state_begin_year(callback_state,nuids,108,2008,0,&e)&&e==0)reentry_refused++;
    }
    if(callback_calls==callback_fail)return 0;
    return uid>=1001&&uid<=1108&&amount>0&&(income==3||income==8);
}
static int emit_state(const char *folder,const char *name,const fm08_uefa_finance_state *s)
{
    char path[2048];FILE *file;
    if(!folder)return 1;
    if(sprintf_s(path,sizeof path,"%s/%s",folder,name)<0)return 0;
    file=fopen(path,"wbx");if(!file)return 0;
    if(fwrite(s,1,sizeof *s,file)!=sizeof *s){fclose(file);return 0;}
    return fclose(file)==0;
}
int main(int argc,char **argv)
{
    fm08_uefa_finance_state *s,*saved,*other;
    fm08_uefa_finance_api api,bound;
    fm08_uefa_finance_modern_cl_inputs facts,bad_facts;
    fm08_uefa_finance_quote cle[36],ele[36],clt[36],elt[8],wrong[36];
    fm08_uefa_finance_el_field field,bad_field;
    int ids[108],bad_ids[108],i,n,e,before,old_paid,sz,off;
    const char *folder=argc==2?argv[1]:NULL;
    if(finance_component_main())return 1;
    s=(fm08_uefa_finance_state *)calloc(1,sizeof *s);saved=(fm08_uefa_finance_state *)calloc(1,sizeof *saved);
    other=(fm08_uefa_finance_state *)calloc(1,sizeof *other);
    CHECK(s&&saved&&other,"one-megabyte native financial archives allocate on heap");
    sz=(int)sizeof *s;off=(int)sizeof s->years[0];
    CHECK(sz==1000540&&off==3324,"exact pointer-free header16 plus301year3324 byte contract");
    off=(int)offsetof(fm08_uefa_finance_year,modern_cl);CHECK(off==1740,"modern600 exact year offset1740");
    off=(int)offsetof(fm08_uefa_finance_year,cl_entry);CHECK(off==2340,"CLentry prices exact year offset2340");
    off=(int)offsetof(fm08_uefa_finance_year,el_field);CHECK(off==3268,"ELfield56 exact year offset3268");
    CHECK(!fm08_uefa_finance_state_valid(s)&&fm08_uefa_finance_state_init(s)
        &&fm08_uefa_finance_state_valid(s)&&!s->event_count&&!s->year_count,"fresh zero archive initialises no fictitious financial event");
    CHECK(fm08_uefa_finance_state_init(s),"empty archive init is idempotent");
    CHECK(emit_state(folder,"finance-state-empty.bin",s),"retain actual empty native state output");
    native_fixture(&api,ids);nuids=ids;napi=&api;
    memcpy(bad_ids,ids,sizeof ids);bad_ids[107]=ids[0];memcpy(saved,s,sizeof *s);
    CHECK(!fm08_uefa_finance_state_begin_year(s,bad_ids,108,2008,0,&e)&&!e&&!memcmp(s,saved,sizeof *s),"bad canonical UID begin rejects before archive mutation");
    CHECK(!fm08_uefa_finance_state_begin_year(s,ids,108,2008,UEFA_FINANCE_INITIAL_LEAGUE_ONLY,&e)&&!e,
        "user-refused initial direct league exception16 remains disabled");
    CHECK(!fm08_uefa_finance_state_begin_year(s,ids,108,1899,0,&e)
        &&!fm08_uefa_finance_state_begin_year(s,ids,108,2201,0,&e),"begin year bounded to existing1900..2200 contract");
    CHECK(fm08_uefa_finance_state_begin_year(s,ids,108,2008,0,&e)&&e==1&&s->event_count==1,"begin records one retained season event");
    CHECK(fm08_uefa_finance_state_begin_year(s,ids,108,2008,0,&e)&&!e&&s->year_count==1,"same canonical begin is idempotent without reset");
    CHECK(!fm08_uefa_finance_state_init(s),"init cannot discard an existing season archive");
    CHECK(!fm08_uefa_finance_state_apply(s,ids,108,2008,0,UEFA_FINANCE_ENTRY,state_credit,NULL,&e)&&!e,
        "payment cannot occur before a complete immutable price plan exists");
    nbook=&s->years[0].book;
    CHECK(fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],NULL,2008,ids,108,0,UEFA_FINANCE_ENTRY,NULL,cle,36,&n)&&n==36,
        "actual component produces CLentry plan");
    CHECK(fm08_uefa_finance_quote_native(&api,ncomp[1],ns[1],NULL,2008,ids,108,1,UEFA_FINANCE_ENTRY,NULL,ele,36,&n)&&n==36,
        "actual component produces ELentry plan");
    memset(&facts,0,sizeof facts);facts.magic=UEFA_FINANCE_MODERN_MAGIC;facts.abi=1;facts.byte_size=sizeof facts;facts.policy=1;facts.season=2008;facts.team_count=36;
    for(i=0;i<36;i++){facts.teams[i].team_uid=ids[i];facts.teams[i].known=3;facts.teams[i].entry_round=i%5;facts.teams[i].final_league_position=i+1;}
    ns[0][0x20]=1;
    CHECK(fm08_uefa_finance_quote_modern_cl_tv(&api,ncomp[0],ns[0],nfinal[0],2008,ids,108,&facts,clt,36,&n)&&n==36,"actual modern component produces CLTV288 prices");
    for(i=0;i<8;i++)field.quarter[i]=ids[36+i];for(i=0;i<4;i++)field.semi[i]=ids[36+i];for(i=0;i<2;i++)field.final[i]=ids[36+i];
    CHECK(fm08_uefa_finance_quote_native(&api,ncomp[1],nfinal[1],nfinal[1],2008,ids,108,1,UEFA_FINANCE_TV,&field,wrong,36,&n)&&n==8,"actual component produces ELTV eight-club subset");
    memcpy(elt,wrong,sizeof elt);
    CHECK(fm08_uefa_finance_state_freeze_entry(s,ids,108,2008,0,cle,36,&e)&&e==1,"CLentry freeze event");
    CHECK(fm08_uefa_finance_state_freeze_entry(s,ids,108,2008,1,ele,36,&e)&&e==1,"ELentry freeze event");
    CHECK(fm08_uefa_finance_state_freeze_modern_cl_tv(s,ids,108,2008,&facts,clt,36,&e)&&e==1,"CLTV freezes exact modern facts and all36 prices together");
    CHECK(fm08_uefa_finance_state_freeze_el_tv(s,ids,108,2008,&field,elt,8,&e)&&e==1
        &&s->event_count==5&&fm08_uefa_finance_state_valid(s),"ELTV freezes bracket and exact8prices; onebegin plusfourfreezes");
    CHECK(emit_state(folder,"finance-state-frozen.bin",s),"retain actual four-batch native price/fact freeze output");
    memcpy(saved,s,sizeof *s);memcpy(wrong,cle,sizeof cle);wrong[0].amount_base++;
    CHECK(!fm08_uefa_finance_state_freeze_entry(s,ids,108,2008,0,wrong,36,&e)&&!e&&!memcmp(s,saved,sizeof *s),"changed unpaid entry price cannot reprice a frozen batch");
    bad_facts=facts;bad_facts.teams[0].final_league_position=2;bad_facts.teams[1].final_league_position=1;
    CHECK(!fm08_uefa_finance_state_freeze_modern_cl_tv(s,ids,108,2008,&bad_facts,clt,36,&e)&&!e&&!memcmp(s,saved,sizeof *s),"fact rewrite refuses even when prices and money are identical");
    bad_field=field;bad_field.final[0]=field.final[1];bad_field.final[1]=field.final[0];
    CHECK(!fm08_uefa_finance_state_freeze_el_tv(s,ids,108,2008,&bad_field,elt,8,&e)&&!e&&!memcmp(s,saved,sizeof *s),"same-money EL final-order rewrite refuses exact immutable bracket");
    CHECK(fm08_uefa_finance_state_freeze_entry(s,ids,108,2008,0,cle,36,&e)&&!e
        &&fm08_uefa_finance_state_freeze_modern_cl_tv(s,ids,108,2008,&facts,clt,36,&e)&&!e
        &&fm08_uefa_finance_state_freeze_el_tv(s,ids,108,2008,&field,elt,8,&e)&&!e&&!memcmp(s,saved,sizeof *s),"exact freezes repeat with zero events and zero byte changes");
    memcpy(other,s,sizeof *s);callback_state=other;callback_calls=0;callback_fail=13;reentry_refused=0;
    CHECK(!fm08_uefa_finance_state_apply(other,ids,108,2008,0,UEFA_FINANCE_ENTRY,state_credit,NULL,&e)&&e==12
        &&other->event_count==17&&reentry_refused==1&&fm08_uefa_finance_state_valid(other),"pure callback partial12 increments archive even on failure and blocks archive reentry");
    callback_fail=0;
    CHECK(fm08_uefa_finance_state_apply(other,ids,108,2008,0,UEFA_FINANCE_ENTRY,state_credit,NULL,&e)&&e==24
        &&other->event_count==41,"pure callback resumes exactly24 confirmed receipts");
    bound=api;bound.convert=NULL;bound.nation=NULL;bound.qualification=NULL;bound.stats_row=NULL;bound.parameter=NULL;bound.stats_vtable=NULL;
    nconversion_calls=0;nbad_conversion=1;STORE_PTR(ncomp[0],0xE0,NULL);STORE_PTR(nc[35],0x11C,NULL);
    CHECK(!fm08_uefa_finance_state_apply_native(s,ids,108,2008,0,UEFA_FINANCE_ENTRY,&bound,ncomp[0],ns[0],NULL,&e)
        &&!e&&!npaid&&!nconversion_calls&&!memcmp(s,saved,sizeof *s),"frozen native preflight rejects bad last finance object before any credit without reprice");
    STORE_PTR(nc[35],0x11C,nf[35]);*(unsigned short *)(ncomp[0]+0xD8)=2007;
    CHECK(!fm08_uefa_finance_state_apply_native(s,ids,108,2008,0,UEFA_FINANCE_ENTRY,&bound,ncomp[0],ns[0],NULL,&e)&&!e&&!memcmp(s,saved,sizeof *s),"frozen native preflight binds COMP season before first credit");
    *(unsigned short *)(ncomp[0]+0xD8)=2008;nclub_calls=0;nfail_club=49;nexpected_kind=UEFA_FINANCE_ENTRY;nexpected_class=3;nexpected_stage=ns[0];
    __asm mov before,esp
    CHECK(!fm08_uefa_finance_state_apply_native(s,ids,108,2008,0,UEFA_FINANCE_ENTRY,&bound,ncomp[0],ns[0],NULL,&e)
        &&e==12&&s->event_count==17&&npaid==12&&fm08_uefa_finance_state_valid(s),"native returned12 receipts survive partialfailure with eventcount17");
    __asm {
        mov eax,esp
        cmp eax,before
        je state_stack_ok
        inc nerrors
    state_stack_ok:
    }
    CHECK(!nerrors&&!nconversion_calls,"frozen native actual fastcall stack and zeroFX conversions");
    CHECK(emit_state(folder,"finance-state-partial.bin",s),"retain actual interrupted native state bytes");
    memcpy(other,s,sizeof *s);memset(s,0,sizeof *s);memcpy(s,other,sizeof *s);nfail_club=0;
    CHECK(fm08_uefa_finance_state_apply_native(s,ids,108,2008,0,UEFA_FINANCE_ENTRY,&bound,ncomp[0],ns[0],NULL,&e)
        &&e==24&&s->event_count==41&&npaid==36,"raw full archive save/copy restore resumes24 without requoting");
    old_paid=npaid;memcpy(saved,s,sizeof *s);
    CHECK(fm08_uefa_finance_state_apply_native(s,ids,108,2008,0,UEFA_FINANCE_ENTRY,&bound,ncomp[0],ns[0],NULL,&e)
        &&!e&&npaid==old_paid&&!memcmp(s,saved,sizeof *s),"native exact repeat after restore has no duplicate or archive event");
    nexpected_stage=ns[1];
    CHECK(fm08_uefa_finance_state_apply_native(s,ids,108,2008,1,UEFA_FINANCE_ENTRY,&bound,ncomp[1],ns[1],NULL,&e)&&e==36,"frozen ELentry applies without currency converter");
    nexpected_kind=UEFA_FINANCE_TV;nexpected_class=8;nexpected_stage=ns[0];
    CHECK(fm08_uefa_finance_state_apply_native(s,ids,108,2008,0,UEFA_FINANCE_TV,&bound,ncomp[0],ns[0],nfinal[0],&e)&&e==36,"frozen CLTV applies all36 after final without nation or origin getters");
    nexpected_stage=nfinal[1];
    CHECK(fm08_uefa_finance_state_apply_native(s,ids,108,2008,1,UEFA_FINANCE_TV,&bound,ncomp[1],nfinal[1],nfinal[1],&e)&&e==8,
        "frozen ELTV applies exact eight-field prices without supplements recalculated");
    CHECK(s->event_count==121&&npaid==116&&!nerrors&&!nconversion_calls&&fm08_uefa_finance_state_valid(s),"full year is1begin+4freeze+116actualcredits=121, no reprice");
    CHECK(emit_state(folder,"finance-state-complete.bin",s),"retain actual complete native financial season output");
    memcpy(saved,s,sizeof *s);
    s->years[0].flags|=UEFA_FINANCE_INITIAL_LEAGUE_ONLY;CHECK(!fm08_uefa_finance_state_valid(s),"reserved initial flag cannot restore unapproved exception");memcpy(s,saved,sizeof *s);
    s->years[0].cl_entry[0].amount_base++;CHECK(!fm08_uefa_finance_state_valid(s),"paid receipt must equal frozen entry price on restore");memcpy(s,saved,sizeof *s);
    s->years[0].book.teams[72].paid=1;s->years[0].book.teams[72].entry_base=1;CHECK(!fm08_uefa_finance_state_valid(s),"restored Conference payment refuses");memcpy(s,saved,sizeof *s);
    s->years[300].season=2200;CHECK(!fm08_uefa_finance_state_valid(s),"every unused archived year byte remains zero");memcpy(s,saved,sizeof *s);
    s->event_count--;CHECK(!fm08_uefa_finance_state_valid(s),"restored event count is exact sum of begun/frozen/returned events");memcpy(s,saved,sizeof *s);
    s->year_count=302;CHECK(!fm08_uefa_finance_state_valid(s),"out-of-bounds archive count refuses before slot access");memcpy(s,saved,sizeof *s);
    CHECK(!fm08_uefa_finance_state_begin_year(s,ids,108,2010,0,&e)&&!e&&!memcmp(s,saved,sizeof *s),"annual financial history cannot skip a year");
    CHECK(fm08_uefa_finance_state_begin_year(s,ids,108,2009,0,&e)&&e==1&&s->year_count==2&&s->event_count==122
        &&!memcmp(&s->years[0],&saved->years[0],sizeof s->years[0])&&fm08_uefa_finance_state_valid(s),"next consecutive year retains whole complete previous year unchanged");
    CHECK(emit_state(folder,"finance-state-next-year.bin",s),"retain actual two-season native financial archive");
    memcpy(saved,s,sizeof *s);
    CHECK(!fm08_uefa_finance_state_begin_year(s,ids,108,2010,0,&e)&&!e&&!memcmp(s,saved,sizeof *s),"incomplete current year cannot be discarded for another year");
    CHECK(!fm08_uefa_finance_state_freeze_entry(s,ids,108,2008,0,cle,36,&e)&&!e&&!memcmp(s,saved,sizeof *s),"retired financial year is immutable through public mutators");
    memset(other,0,sizeof *other);CHECK(fm08_uefa_finance_state_init(other)
        &&fm08_uefa_finance_state_begin_year(other,ids,108,2200,0,&e)&&e==1,"upper supported year2200 can begin without an artificial lower history requirement");
    CHECK(!fm08_uefa_finance_state_begin_year(other,ids,108,2201,0,&e)&&!e,"outside supported year2201 refuses");
    printf("PASS %d native finance state and existing finance checks; OWNED ONLY, no FM\n",checks);
    return 0;
}
