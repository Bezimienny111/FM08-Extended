#include "Fm08UefaFinance.h"
#include <stdio.h>
#include <string.h>

static int checks, calls, fail_at, credited[108], classes[108];
#define CHECK(x,m) do { ++checks; if (!(x)) { printf("FAIL %s\n",m); return 1; } } while(0)
static int __cdecl credit(void *context, int uid, int amount, int income)
{
    (void)context; ++calls;
    if (calls == fail_at) return 0;
    if (uid < 1001 || uid > 1108 || amount <= 0) return 0;
    credited[uid-1001]++; classes[uid-1001] = income; return 1;
}

// Owned x86 native-shaped objects and actual fastcall/cdecl call boundaries.
// None of these pointers refer to a running FM process or a real balance.
static unsigned char nt[108][0x140], nc[108][0x124], nf[108][0x280], nn[108][0x100];
static unsigned char nr[108][16], no[108][8], ncomp[2][0x250], ns[2][0x60], nfinal[2][0x60], nstats[2][0x40];
static int cvt, lvt, kvt, svt, fvt, database_marker;
static int npaid, nerrors, nclub_calls, nfail_club, nconversion_calls, nbad_conversion;
static int nexpected_class, nexpected_kind, norigin_present, nrow_present;
static void *nexpected_stage;
static fm08_uefa_finance_book *nbook;
static fm08_uefa_finance_api *napi;
static int *nuids, nreenter, nreentrant_refused;
#define STORE_PTR(b,o,v) (*(void **)((b)+(o))=(void *)(v))
#define STORE_INT(b,o,v) (*(int *)((b)+(o))=(v))
static int index_of(void *team) { return (*(int *)((unsigned char *)team+0x14))-1001; }
static void * __fastcall nteam(void *database, void *unused, int uid)
{
    (void)unused;
    if(database!=&database_marker||uid<1001||uid>1108)return NULL;
    return nt[uid-1001];
}
static void * __fastcall nclub(void *team, void *unused)
{
    int index=index_of(team); (void)unused; ++nclub_calls;
    if(nclub_calls==nfail_club||index<0||index>=108)return NULL;
    return nc[index];
}
static void * __fastcall nnation(void *team, void *unused)
{ (void)unused; return nn[index_of(team)]; }
static void * __fastcall norigin(void *comp, void *unused, void *team)
{ (void)comp;(void)unused;return norigin_present?no[index_of(team)]:NULL; }
static void * __fastcall nstats_row(void *stats, void *unused, void *team)
{ (void)stats;(void)unused;return nrow_present?nr[index_of(team)]:NULL; }
static signed char __fastcall nparameter(void *row, void *unused, int parameter)
{ (void)unused;if(parameter!=3)++nerrors;return (signed char)((unsigned char *)row)[3]; }
static __int64 __cdecl nconvert(int cash,int high,int source,int target)
{
    ++nconversion_calls;
    if(high||target||cash<=0||(source!=7&&source!=22))++nerrors;
    if(nbad_conversion)return ((__int64)1)<<33;
    return source==7?((__int64)cash*2)/3:cash/2;
}
static void __fastcall npay(void *comp,void *unused,void *team,int amount,int income,void *stage)
{
    int i=index_of(team);(void)unused;
    if(stage!=nexpected_stage||comp!=(i<36?(void *)ncomp[0]:(void *)ncomp[1])
        ||income!=nexpected_class||amount<=0||i<0||i>=108
        ||(nbook->teams[i].paid&(unsigned int)nexpected_kind))++nerrors;
    if(nreenter){
        int count=77;
        nreenter=0;
        if(!fm08_uefa_finance_settle_native(nbook,napi,comp,stage,NULL,2008,nuids,108,
            0,UEFA_FINANCE_ENTRY,NULL,&count)&&count==0)++nreentrant_refused;
        else ++nerrors;
    }
    STORE_INT(nf[i],4,(*(int *)(nf[i]+4))+amount);
    STORE_INT(nf[i],income==8?0x98:0x88,(*(int *)(nf[i]+(income==8?0x98:0x88)))+amount);
    ++npaid;
}
static void native_fixture(fm08_uefa_finance_api *api,int *uids)
{
    int i;
    memset(nt,0,sizeof nt);memset(nc,0,sizeof nc);memset(nf,0,sizeof nf);
    memset(nn,0,sizeof nn);memset(ncomp,0,sizeof ncomp);memset(ns,0,sizeof ns);
    memset(nfinal,0,sizeof nfinal);memset(nstats,0,sizeof nstats);
    memset(nr,0,sizeof nr);memset(no,0,sizeof no);
    for(i=0;i<108;++i){
        uids[i]=1001+i;STORE_INT(nt[i],0x14,uids[i]);
        STORE_PTR(nc[i],0x11C,nf[i]);STORE_PTR(nf[i],0,&fvt);
        nn[i][0xF7]=18;nn[i][0xF4]=1;no[i][4]=5;nr[i][3]=4;
    }
    for(i=0;i<2;++i){
        STORE_PTR(ncomp[i],0,&cvt);STORE_INT(ncomp[i],0x14,i?1301396:1301394);
        *(unsigned short *)(ncomp[i]+0xD8)=2008;
        STORE_PTR(ncomp[i],0xE0,nstats[i]);STORE_PTR(nstats[i],0,&svt);STORE_PTR(nstats[i],8,ncomp[i]);
        STORE_PTR(ns[i],0,&lvt);STORE_PTR(ns[i],0x30,ncomp[i]);ns[i][0x38]=36;
        STORE_PTR(nfinal[i],0,&kvt);STORE_PTR(nfinal[i],0x30,ncomp[i]);nfinal[i][0x18]=5;nfinal[i][0x20]=1;
    }
    memset(api,0,sizeof *api);api->abi=1;api->database=&database_marker;
    api->team=nteam;api->club=nclub;api->nation=nnation;api->qualification=norigin;
    api->stats_row=nstats_row;api->parameter=nparameter;api->convert=nconvert;api->pay=npay;
    api->comp_vtable=&cvt;api->league_vtable=&lvt;api->cup_vtable=&kvt;api->stats_vtable=&svt;api->finance_vtable=&fvt;
    npaid=nerrors=nclub_calls=nfail_club=nconversion_calls=nbad_conversion=0;
    norigin_present=nrow_present=1;
}
static int native_checks(void)
{
    int uids[108],i,n,before,old_paid,base;
    fm08_uefa_finance_api api;
    fm08_uefa_finance_api bound;
    fm08_uefa_finance_cl_inputs facts,bad_facts;
    fm08_uefa_finance_book book,saved;
    fm08_uefa_finance_quote quote[36],untouched[36];
    fm08_uefa_finance_el_field el,wrong;
    native_fixture(&api,uids);nbook=&book;napi=&api;nuids=uids;
    // Captured small-database participants mix CLUB_FINANCE_BASE and full
    // CLUB_FINANCE. These are owned callback objects, not actual FM balances.
    api.finance_vtable=(const void *)0x015994B4;
    for(i=0;i<108;++i)STORE_PTR(nf[i],0,i%3?(void *)0x0159865C:(void *)0x015994B4);
    CHECK(fm08_uefa_finance_init(&book,uids,108),"mixed native finance classes initialize book");
    CHECK(fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],NULL,2008,uids,108,0,UEFA_FINANCE_ENTRY,NULL,quote,36,&n)&&n==36,
        "pinned full binding admits mixed base/full finance entry quotes");
    nexpected_class=3;nexpected_kind=UEFA_FINANCE_ENTRY;nexpected_stage=ns[0];
    CHECK(fm08_uefa_finance_settle_native(&book,&api,ncomp[0],ns[0],NULL,2008,uids,108,0,UEFA_FINANCE_ENTRY,NULL,&n)
        &&n==36&&npaid==36&&!nerrors,"mixed base/full native-shaped entry settles once");
    before=npaid;
    CHECK(fm08_uefa_finance_settle_native(&book,&api,ncomp[0],ns[0],NULL,2008,uids,108,0,UEFA_FINANCE_ENTRY,NULL,&n)
        &&n==0&&npaid==before,"mixed base/full receipts prevent repeat credit");
    STORE_PTR(nf[10],0,(void *)0x01598660);before=nconversion_calls;
    CHECK(!fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],NULL,2008,uids,108,0,UEFA_FINANCE_ENTRY,NULL,quote,36,&n)
        &&n==0&&nconversion_calls==before,"unknown finance class rejected before currency conversion");
    STORE_PTR(nf[10],0,(void *)0x0159865C);api.finance_vtable=&fvt;before=nconversion_calls;
    CHECK(!fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],NULL,2008,uids,108,0,UEFA_FINANCE_ENTRY,NULL,quote,36,&n)
        &&n==0&&nconversion_calls==before,"nonpinned API does not inherit base-class exception");
    native_fixture(&api,uids);nbook=&book;napi=&api;nuids=uids;
    n=(int)sizeof book;
    CHECK(n==1732,"original ABI1 finance book size remains1732");
    CHECK(fm08_uefa_finance_init(&book,uids,108),"owned native book starts with canonical108");
    for(i=0;i<8;++i)el.quarter[i]=uids[36+i];
    for(i=0;i<4;++i)el.semi[i]=uids[36+i];
    for(i=0;i<2;++i)el.final[i]=uids[36+i];
    CHECK(fm08_uefa_finance_el_tv_euro(0)==250000&&fm08_uefa_finance_el_tv_euro(5)==250000
        &&fm08_uefa_finance_el_tv_euro(6)==500000&&fm08_uefa_finance_el_tv_euro(10)==500000
        &&fm08_uefa_finance_el_tv_euro(11)==1000000&&fm08_uefa_finance_el_tv_euro(14)==1000000
        &&fm08_uefa_finance_el_tv_euro(15)==2000000&&fm08_uefa_finance_el_tv_euro(17)==2000000
        &&fm08_uefa_finance_el_tv_euro(18)==3500000&&fm08_uefa_finance_el_tv_euro(20)==3500000,
        "all EL nation-F7 tier boundaries retain E1F640 amounts");
    CHECK(fm08_uefa_finance_el_tv_euro(-1)==-1&&fm08_uefa_finance_el_tv_euro(21)==-1,"EL unknown tier refuses");
    CHECK(fm08_uefa_finance_el_tv_base(100,20,30,0,0)==100
        &&fm08_uefa_finance_el_tv_base(100,20,30,1,0)==120
        &&fm08_uefa_finance_el_tv_base(100,20,30,1,1)==130,"final bonus replaces semi bonus");
    CHECK(fm08_uefa_finance_el_tv_base(100,20,30,0,1)==-1
        &&fm08_uefa_finance_el_tv_base(1000000000,20,30,1,1)==-1,"EL hierarchy and sum overflow refuse");
    memset(quote,0x55,sizeof quote);memcpy(untouched,quote,sizeof quote);saved=book;
    STORE_PTR(nc[35],0x11C,NULL);
    CHECK(!fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],NULL,2008,uids,108,0,
        UEFA_FINANCE_ENTRY,NULL,quote,36,&n)&&!n&&!npaid&&!nconversion_calls
        &&!memcmp(quote,untouched,sizeof quote)&&!memcmp(&book,&saved,sizeof book),
        "bad last finance object refuses before conversion, quote publication or credit");
    STORE_PTR(nc[35],0x11C,nf[35]);
    CHECK(fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],NULL,2008,uids,108,0,
        UEFA_FINANCE_ENTRY,NULL,quote,36,&n)&&n==36&&!npaid,"native CL entry preflight is read-only");
    for(i=0;i<36;++i)CHECK(quote[i].amount_base==2933333&&quote[i].team_uid==uids[i],"CL entry4400000EUR converted once to native base");
    CHECK(!fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],NULL,2007,uids,108,0,
        UEFA_FINANCE_ENTRY,NULL,quote,36,&n),"wrong competition season rejected");
    CHECK(!fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],NULL,2008,uids,108,2,
        UEFA_FINANCE_ENTRY,NULL,quote,36,&n),"unapproved Conference money cannot enter native path");
    nbad_conversion=1;
    CHECK(!fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],NULL,2008,uids,108,0,
        UEFA_FINANCE_ENTRY,NULL,quote,36,&n)&&!npaid,"64-bit conversion overflow refuses");nbad_conversion=0;
    nclub_calls=0;nfail_club=49;nexpected_stage=ns[0];nexpected_class=3;nexpected_kind=UEFA_FINANCE_ENTRY;nreenter=1;
    __asm mov before,esp
    CHECK(!fm08_uefa_finance_settle_native(&book,&api,ncomp[0],ns[0],NULL,2008,uids,108,0,
        UEFA_FINANCE_ENTRY,NULL,&n)&&n==12&&npaid==12,"native credit interruption commits only twelve returned credits");
    __asm {
        mov eax,esp
        cmp eax,before
        je stack_ok
        inc nerrors
    stack_ok:
    }
    saved=book;book=saved;nfail_club=0;
    CHECK(fm08_uefa_finance_settle_native(&book,&api,ncomp[0],ns[0],NULL,2008,uids,108,0,
        UEFA_FINANCE_ENTRY,NULL,&n)&&n==24&&npaid==36,"restored partial native entry resumes remaining24");
    CHECK(nreentrant_refused==1,"native news/payment reentry refuses before recursive callback or double credit");
    for(i=0;i<36;++i)CHECK(*(int *)(nf[i]+4)==2933333&&*(int *)(nf[i]+0x88)==2933333,
        "native ABI callback sees right COMP/STAGE and prize ledger, exactly once");
    old_paid=npaid;
    CHECK(fm08_uefa_finance_settle_native(&book,&api,ncomp[0],ns[0],NULL,2008,uids,108,0,
        UEFA_FINANCE_ENTRY,NULL,&n)&&n==0&&npaid==old_paid,"repeated native settlement pays nobody twice");
    ns[0][0x20]=1;nfinal[0][0x20]=0;
    CHECK(!fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],nfinal[0],2008,uids,108,0,
        UEFA_FINANCE_TV,NULL,quote,36,&n),"completed phase alone cannot pay TV before final");
    nfinal[0][0x20]=1;
    CHECK(fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],nfinal[0],2008,uids,108,0,
        UEFA_FINANCE_TV,NULL,quote,36,&n)&&n==36&&!nerrors,"CL TV uses modern phase0 payment context and completed final5");
    base=fm08_uefa_finance_tv_base((25000000*2)/3,5,4,1);
    CHECK(quote[0].amount_base==base,"CL native quotation preserves tier-convert-origin-adjust order");
    nr[0][3]=6;nn[0][0xF4]=0;
    CHECK(fm08_uefa_finance_quote_native(&api,ncomp[0],ns[0],nfinal[0],2008,uids,108,0,
        UEFA_FINANCE_TV,NULL,quote,36,&n)&&quote[0].amount_base==base/2/2,"CL both half reductions are ordered integer operations");
    nr[0][3]=4;nn[0][0xF4]=1;nexpected_kind=UEFA_FINANCE_TV;nexpected_class=8;
    memset(&facts,0,sizeof facts);facts.abi=1;facts.season=2008;
    for(i=0;i<36;++i){facts.teams[i].team_uid=uids[i];facts.teams[i].known=7;
        facts.teams[i].origin_type=5;facts.teams[i].parameter3=4;}
    bound=api;bound.qualification=NULL;bound.stats_row=NULL;bound.parameter=NULL;bound.stats_vtable=NULL;
    STORE_PTR(ncomp[0],0xE0,NULL);
    CHECK(fm08_uefa_finance_quote_frozen(&bound,ncomp[0],ns[0],nfinal[0],2008,uids,108,0,
        UEFA_FINANCE_TV,NULL,&facts,quote,36,&n)&&n==36&&quote[0].amount_base==base,
        "frozen exact CL facts replace all legacy native qualification/history lists");
    bad_facts=facts;bad_facts.teams[35].known=1;
    CHECK(!fm08_uefa_finance_quote_frozen(&bound,ncomp[0],ns[0],nfinal[0],2008,uids,108,0,
        UEFA_FINANCE_TV,NULL,&bad_facts,quote,36,&n),"last unknown history never becomes implicit absence");
    bad_facts=facts;bad_facts.season=2007;
    CHECK(!fm08_uefa_finance_quote_frozen(&bound,ncomp[0],ns[0],nfinal[0],2008,uids,108,0,
        UEFA_FINANCE_TV,NULL,&bad_facts,quote,36,&n),"frozen TV facts bind exact season");
    bad_facts=facts;bad_facts.teams[35].team_uid=uids[34];
    CHECK(!fm08_uefa_finance_quote_frozen(&bound,ncomp[0],ns[0],nfinal[0],2008,uids,108,0,
        UEFA_FINANCE_TV,NULL,&bad_facts,quote,36,&n),"frozen last UID collision/order mismatch refuses");
    bad_facts=facts;bad_facts.teams[0].known=3;bad_facts.teams[0].parameter3=-1;bad_facts.teams[0].origin_type=-1;
    CHECK(fm08_uefa_finance_quote_frozen(&bound,ncomp[0],ns[0],nfinal[0],2008,uids,108,0,
        UEFA_FINANCE_TV,NULL,&bad_facts,quote,36,&n)&&quote[0].amount_base==(25000000*2)/3,
        "explicit proven absence is distinct from unknown metadata");
    bad_facts.teams[0].parameter3=4;
    CHECK(!fm08_uefa_finance_quote_frozen(&bound,ncomp[0],ns[0],nfinal[0],2008,uids,108,0,
        UEFA_FINANCE_TV,NULL,&bad_facts,quote,36,&n),"absent history cannot carry invented parameter3");
    CHECK(fm08_uefa_finance_settle_frozen(&book,&bound,ncomp[0],ns[0],nfinal[0],2008,uids,108,0,
        UEFA_FINANCE_TV,NULL,&facts,&n)&&n==36,"complete frozen-input CL TV reaches native broadcast ledger");
    STORE_PTR(ncomp[0],0xE0,nstats[0]);
    for(i=0;i<36;++i)CHECK(*(int *)(nf[i]+0x98)==base,"CL each television quote credited once");
    nexpected_kind=UEFA_FINANCE_ENTRY;nexpected_class=3;nexpected_stage=ns[1];
    CHECK(fm08_uefa_finance_settle_native(&book,&api,ncomp[1],ns[1],NULL,2008,uids,108,1,
        UEFA_FINANCE_ENTRY,NULL,&n)&&n==36,"EL entry preserves native CHF currency22");
    for(i=36;i<72;++i)CHECK(*(int *)(nf[i]+0x88)==500000,"EL entry1mCHF, not1mEUR");
    CHECK(fm08_uefa_finance_quote_native(&api,ncomp[1],nfinal[1],nfinal[1],2008,uids,108,1,
        UEFA_FINANCE_TV,&el,quote,36,&n)&&n==8,"EL TV includes exactly all eight quarterfinalists");
    CHECK(quote[0].amount_base==(3500000*2)/3+(1112500*2)/3
        &&quote[2].amount_base==(3500000*2)/3+(797000*2)/3
        &&quote[4].amount_base==(3500000*2)/3,"EL final and semi supplements converted separately without double bonus");
    wrong=el;wrong.final[1]=uids[71];
    CHECK(!fm08_uefa_finance_quote_native(&api,ncomp[1],nfinal[1],nfinal[1],2008,uids,108,1,
        UEFA_FINANCE_TV,&wrong,quote,36,&n),"EL final outside semifinal field refuses before payment");
    nexpected_kind=UEFA_FINANCE_TV;nexpected_class=8;nexpected_stage=nfinal[1];
    CHECK(fm08_uefa_finance_settle_native(&book,&api,ncomp[1],nfinal[1],nfinal[1],2008,uids,108,1,
        UEFA_FINANCE_TV,&el,&n)&&n==8,"EL eligible subset actually credited");
    old_paid=npaid;saved=book;
    CHECK(fm08_uefa_finance_settle_native(&book,&api,ncomp[1],nfinal[1],nfinal[1],2008,uids,108,1,
        UEFA_FINANCE_TV,&el,&n)&&!n&&npaid==old_paid,"EL same eight receipts remain idempotent after restore");
    for(i=44;i<72;++i)CHECK(!(*(int *)(nf[i]+0x98))&&!(book.teams[i].paid&UEFA_FINANCE_TV),
        "EL non-quarterfinalists receive no invented TV tier");
    wrong=el;wrong.quarter[7]=uids[71];
    CHECK(!fm08_uefa_finance_settle_native(&book,&api,ncomp[1],nfinal[1],nfinal[1],2008,uids,108,1,
        UEFA_FINANCE_TV,&wrong,&n)&&!n&&npaid==old_paid&&!memcmp(&book,&saved,sizeof book),
        "altered EL eligible field cannot keep ninth already paid receipt");
    CHECK(fm08_uefa_finance_native_book_valid(&book,uids,108)
        &&fm08_uefa_finance_events(&book,uids,108)==116&&npaid==116,
        "active journal scope counts exactly116 returned native credits for whole-world watermark");
    saved=book;book.teams[72].paid=UEFA_FINANCE_ENTRY;book.teams[72].entry_base=1;
    CHECK(fm08_uefa_finance_valid(&book,uids,108)&&!fm08_uefa_finance_native_book_valid(&book,uids,108),
        "same ABI1 shape cannot restore unapproved Conference credit into active native policy");
    book=saved;book.teams[71].paid|=UEFA_FINANCE_TV;book.teams[71].tv_base=1;
    CHECK(!fm08_uefa_finance_native_book_valid(&book,uids,108)&&fm08_uefa_finance_events(&book,uids,108)==-1,
        "ninth EL TV receipt refuses on journal restore");
    book=saved;
    CHECK(!nerrors,"native x86 register/stack, payment-context and commit-after-return checks");
    return 0;
}
static int modern_checks(void)
{
    int uids[108], i, round, n, before, old_paid, old_calls, expected;
    fm08_uefa_finance_api api, bound;
    fm08_uefa_finance_modern_cl_inputs facts, bad, retained;
    fm08_uefa_finance_book book, saved;
    fm08_uefa_finance_quote quote[36], untouched[36];
    native_fixture(&api,uids);nbook=&book;napi=&api;nuids=uids;
    n=(int)sizeof facts;before=(int)sizeof book;old_paid=(int)sizeof(fm08_uefa_finance_cl_inputs);
    CHECK(n==600&&before==1732&&old_paid==584,
        "modern packet600, legacy facts584, original book1732 remain distinct");
    memset(&facts,0,sizeof facts);facts.magic=UEFA_FINANCE_MODERN_MAGIC;
    facts.abi=UEFA_FINANCE_MODERN_ABI;facts.byte_size=sizeof facts;
    facts.policy=UEFA_FINANCE_MODERN_POLICY;facts.season=2008;facts.team_count=36;
    for(i=0;i<36;++i){facts.teams[i].team_uid=uids[i];facts.teams[i].known=3;
        facts.teams[i].entry_round=i%5;facts.teams[i].final_league_position=i+1;}
    CHECK(fm08_uefa_finance_init(&book,uids,108)
        &&fm08_uefa_finance_modern_cl_valid(&facts,uids,108,2008),"modern full canonical36 known facts validate");
    for(round=0;round<=4;++round){
        expected=round?(int)(((__int64)1000000000*5)/(10-round)):1000000000;
        CHECK(fm08_uefa_finance_modern_tv_base(1000000000,round,24,1)==expected,
            "all five approved entry cases preserve exact rational floor without32-bit overflow");
        CHECK(fm08_uefa_finance_modern_tv_base(1000000000,round,25,1)==expected/2
            &&fm08_uefa_finance_modern_tv_base(1000000000,round,25,0)==expected/2/2,
            "position24vs25 boundary precedes separate native nation half");
    }
    CHECK(fm08_uefa_finance_modern_tv_base(1000001,1,24,1)==555556
        &&fm08_uefa_finance_modern_tv_base(1000001,1,25,0)==138889,
        "Q1 uses approved5/9, never clamped5/8 or invented native type7");
    CHECK(fm08_uefa_finance_modern_tv_base(0,0,1,1)==-1
        &&fm08_uefa_finance_modern_tv_base(100,5,1,1)==-1
        &&fm08_uefa_finance_modern_tv_base(100,-1,1,1)==-1
        &&fm08_uefa_finance_modern_tv_base(100,0,0,1)==-1
        &&fm08_uefa_finance_modern_tv_base(100,0,37,1)==-1,
        "modern scalar rejects unknown rounds and out-of-range positions");
    ns[0][0x20]=1;bound=api;bound.qualification=NULL;bound.stats_row=NULL;
    bound.parameter=NULL;bound.stats_vtable=NULL;STORE_PTR(ncomp[0],0xE0,NULL);
    for(i=0;i<36;++i)nn[i][0xF4]=(unsigned char)(i%2);
    CHECK(fm08_uefa_finance_quote_modern_cl_tv(&bound,ncomp[0],ns[0],nfinal[0],2008,
        uids,108,&facts,quote,36,&n)&&n==36&&!npaid,"modern route needs no legacy origin or parameter3 object");
    for(i=0;i<36;++i){
        expected=(25000000*2)/3;
        if(i%5)expected=(int)(((__int64)expected*5)/(10-i%5));
        if(i>=24)expected/=2;if(i%2!=1)expected/=2;
        CHECK(quote[i].team_uid==uids[i]&&quote[i].amount_base==expected,
            "all36 native quotations apply converted base, approved round, actual LPposition and nation halves");
    }
    memset(quote,0x55,sizeof quote);memcpy(untouched,quote,sizeof quote);saved=book;
#define BAD_MODERN(label) CHECK(!fm08_uefa_finance_quote_modern_cl_tv(&bound,ncomp[0],ns[0],nfinal[0],2008,\
        uids,108,&bad,quote,36,&n)&&!n&&!npaid&&!memcmp(quote,untouched,sizeof quote),label)
    bad=facts;bad.magic=0;BAD_MODERN("modern packet magic refuses before publication");
    bad=facts;bad.abi++;BAD_MODERN("future modern packet version refuses");
    bad=facts;bad.byte_size--;BAD_MODERN("modern packet byte-size mismatch refuses");
    bad=facts;bad.policy++;BAD_MODERN("unknown modern TV policy refuses");
    bad=facts;bad.season--;BAD_MODERN("stale modern fact season refuses");
    bad=facts;bad.team_count=35;BAD_MODERN("partial modern field refuses");
    bad=facts;bad.teams[35].known=1;BAD_MODERN("unknown last position is not invented");
    bad=facts;bad.teams[35].known=2;BAD_MODERN("unknown last initial entry is not direct by default");
    bad=facts;bad.teams[35].known=7;BAD_MODERN("unknown presence flag refuses");
    bad=facts;bad.teams[35].entry_round=-1;BAD_MODERN("missing modern round refuses");
    bad=facts;bad.teams[35].entry_round=5;BAD_MODERN("unsupported fifth qualifier refuses");
    bad=facts;bad.teams[35].final_league_position=0;BAD_MODERN("missing final LPposition refuses");
    bad=facts;bad.teams[35].final_league_position=37;BAD_MODERN("out-of-range final LPposition refuses");
    bad=facts;bad.teams[35].final_league_position=35;BAD_MODERN("duplicate final position refuses");
    bad=facts;bad.teams[35].team_uid=uids[34];BAD_MODERN("last canonical modern UID mismatch refuses");
#undef BAD_MODERN
    nfinal[0][0x20]=0;
    CHECK(!fm08_uefa_finance_quote_modern_cl_tv(&bound,ncomp[0],ns[0],nfinal[0],2008,
        uids,108,&facts,quote,36,&n)&&!n,"modern facts do not bypass completed-final guard");nfinal[0][0x20]=1;
    CHECK(!fm08_uefa_finance_quote_modern_cl_tv(&bound,ncomp[0],ns[0],nfinal[0],2008,
        uids,108,NULL,quote,36,&n)&&!n,"missing modern packet cannot fall back to legacy origin");
    CHECK(!fm08_uefa_finance_quote_modern_cl_tv(&bound,ncomp[1],ns[1],nfinal[1],2008,
        uids,108,&facts,quote,36,&n)&&!n,"modern CLpolicy cannot pay EL");
    nclub_calls=0;nfail_club=49;nexpected_kind=UEFA_FINANCE_TV;
    nexpected_class=8;nexpected_stage=ns[0];nreenter=1;nreentrant_refused=0;
    __asm mov before,esp
    CHECK(!fm08_uefa_finance_settle_modern_cl_tv(&book,&bound,ncomp[0],ns[0],nfinal[0],2008,
        uids,108,&facts,&n)&&n==12&&npaid==12,"modern native payment interruption retains only12 returned receipts");
    __asm {
        mov eax,esp
        cmp eax,before
        je modern_stack_ok
        inc nerrors
    modern_stack_ok:
    }
    CHECK(nreentrant_refused==1&&!nerrors,"modern settlement blocks cross-route legacy reentry with correct x86 stack");
    retained=facts;saved=book;book=saved;facts=retained;nfail_club=0;
    bad=facts;bad.teams[0].entry_round=1;old_paid=npaid;old_calls=nclub_calls;
    CHECK(!fm08_uefa_finance_settle_modern_cl_tv(&book,&bound,ncomp[0],ns[0],nfinal[0],2008,
        uids,108,&bad,&n)&&!n&&npaid==old_paid&&!memcmp(&book,&saved,sizeof book)
        &&nclub_calls==old_calls+36,"changed paid modern fact amount refuses whole field before further credit");
    CHECK(fm08_uefa_finance_settle_modern_cl_tv(&book,&bound,ncomp[0],ns[0],nfinal[0],2008,
        uids,108,&facts,&n)&&n==24&&npaid==36,"retained modern facts and ABI1 receipts resume24 exactly once");
    for(i=0;i<36;++i)CHECK(book.teams[i].tv_base==*(int *)(nf[i]+0x98)
        &&book.teams[i].tv_base==*(int *)(nf[i]+4)&&book.teams[i].paid==UEFA_FINANCE_TV,
        "modern credit receipt is committed after callback and matches native TV ledger");
    old_paid=npaid;saved=book;
    CHECK(fm08_uefa_finance_settle_modern_cl_tv(&book,&bound,ncomp[0],ns[0],nfinal[0],2008,
        uids,108,&facts,&n)&&!n&&npaid==old_paid&&!memcmp(&book,&saved,sizeof book),
        "completed modern TV repeat after retained restore makes no duplicate credit");
    CHECK(!fm08_uefa_finance_settle_modern_cl_tv(&book,&bound,ncomp[0],ns[0],nfinal[0],2008,
        uids,108,NULL,&n)&&!n&&npaid==old_paid,"missing modern settlement packet refuses without mutation");
    CHECK(fm08_uefa_finance_events(&book,uids,108)==36&&!nerrors,"modern returned credits use original ABI1 event count");
    return 0;
}
int main(void)
{
    int uids[108], i, n;
    fm08_uefa_finance_book book, saved, invalid;
    fm08_uefa_finance_quote q[36];
    for(i=0;i<108;++i)uids[i]=1001+i;
    CHECK(fm08_uefa_finance_init(&book,uids,108),"valid108-team pointer-free book");
    saved=book;uids[107]=uids[0];
    CHECK(!fm08_uefa_finance_init(&book,uids,108)&&!memcmp(&book,&saved,sizeof book),"colliding last UID preserves existing book");
    uids[107]=1108;
    for(i=0;i<36;++i){q[i].team_uid=uids[i];q[i].amount_base=4400000;}
    q[35].team_uid=1108;
    CHECK(!fm08_uefa_finance_apply(&book,uids,108,0,UEFA_FINANCE_ENTRY,q,credit,NULL,&n)&&!calls&&!n,
        "last wrong quote refuses before any credit");
    q[35].team_uid=uids[35];fail_at=13;
    CHECK(!fm08_uefa_finance_apply(&book,uids,108,0,UEFA_FINANCE_ENTRY,q,credit,NULL,&n)&&n==12,
        "interrupted credit series retains only actual returned receipts");
    saved=book;book=saved;fail_at=0;
    CHECK(fm08_uefa_finance_apply(&book,uids,108,0,UEFA_FINANCE_ENTRY,q,credit,NULL,&n)&&n==24,
        "restored partial receipts resume remaining24 without repaying12");
    for(i=0;i<36;++i)CHECK(credited[i]==1&&classes[i]==3,"one entry award per club, native income class3");
    i=calls;
    CHECK(fm08_uefa_finance_apply(&book,uids,108,0,UEFA_FINANCE_ENTRY,q,credit,NULL,&n)&&n==0&&calls==i,
        "repeat of completed field performs zero credits");
    q[35].amount_base++;
    CHECK(!fm08_uefa_finance_apply(&book,uids,108,0,UEFA_FINANCE_ENTRY,q,credit,NULL,&n)&&calls==i,
        "changed old receipt amount refuses full batch");
    q[35].amount_base--;for(i=0;i<36;++i)q[i].amount_base=1000000+i;
    CHECK(fm08_uefa_finance_apply(&book,uids,108,0,UEFA_FINANCE_TV,q,credit,NULL,&n)&&n==36,
        "TV awards are separate from entry receipts");
    for(i=0;i<36;++i)CHECK(credited[i]==2&&classes[i]==8,"one separate TV credit per club, native income class8");
    CHECK(!fm08_uefa_finance_apply(&book,uids,108,1,UEFA_FINANCE_TV,q,credit,NULL,&n),"CL quotes cannot pay EL clubs");
    invalid=book;invalid.teams[107].paid=8;
    CHECK(!fm08_uefa_finance_valid(&invalid,uids,108),"unknown saved receipt flag refused");
    invalid=book;invalid.teams[107].entry_base=1;
    CHECK(!fm08_uefa_finance_valid(&invalid,uids,108),"unacknowledged saved amount refused");
    CHECK(fm08_uefa_finance_tv_euro(5)==1000000&&fm08_uefa_finance_tv_euro(6)==3000000
        &&fm08_uefa_finance_tv_euro(10)==3000000&&fm08_uefa_finance_tv_euro(11)==8000000
        &&fm08_uefa_finance_tv_euro(14)==8000000&&fm08_uefa_finance_tv_euro(15)==16000000
        &&fm08_uefa_finance_tv_euro(17)==16000000&&fm08_uefa_finance_tv_euro(18)==25000000,
        "all original signed-F7 tier boundaries");
    CHECK(fm08_uefa_finance_tv_euro(-1)==-1&&fm08_uefa_finance_tv_euro(21)==-1,"unexpected nation field refuses quote");
    CHECK(fm08_uefa_finance_tv_base(1000001,3,6,0)==156250,"native conversion then factor then two integer halves");
    CHECK(fm08_uefa_finance_tv_base(6000000,5,-1,1)==5000000
        &&fm08_uefa_finance_tv_base(7000000,6,5,1)==5000000,"original5/6 and5/7 origin factors");
    CHECK(fm08_uefa_finance_tv_base(1000001,-1,-1,1)==1000001
        &&fm08_uefa_finance_tv_base(-1,3,0,1)==-1,"missing origin leaves base; bad currency amount refuses");
    if(native_checks())return 1;
    if(modern_checks())return 1;
    puts("Owned native-shaped objects only; no game process or real balances. Runtime persistence integration pending.");
    printf("PASS %d native finance checks\n",checks);return 0;
}
