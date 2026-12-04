#include "Fm08UefaCoefficientProjection.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef unsigned char byte;
typedef struct {
    byte teams[3][0x74],clubs[3][0x1B8],nations[3][0x1D0],blocks[3][0x1C],seed[0x64],rows[3][0x2C];
    unsigned int history[3][6];int values[3][5],*entries[3][5];
    void *club_vt[28],*list_vt[12],*members[3][1],*seed_rows[3];
} model;
static model m,saved,expected;
typedef struct {byte team[0x74],club[0x1B8],block[0x1C];int values[5],*entries[5];void *member[1];} large_club;
static large_club *large_native;
static fm08_uefa_projection_club *large_rows;
static int large_count;
typedef struct {byte nation[0x1D0],row[0x2C];unsigned int history[6];} extra_nation;
static extra_nation extra[50],extra_before[50];
static fm08_uefa_projection_nation nations53[53];
static void *rank53[53],*rank53_before[53];
static int many_nations,sort_calls,sort_bad,sort_errors,reverse_equal;
static fm08_uefa_projection_api api;
static fm08_uefa_projection_plan plan;
static fm08_uefa_projection_club clubs[3];static fm08_uefa_projection_nation nations[3];
static fm08_uefa_projection_receipt receipt,receipt_before,nested;
static fm08_uefa_projection_progress progress;
static int checks,db,write_calls,rollback_calls,fail_at,corrupt_at,throw_at,rollback_fail,held_calls,held_fail,mutate_at,reenter,nested_result;
static const byte raw_nation_getter[]={0x8b,0x81,0xdc,0,0,0,0xc3};
static const byte raw_byte_getter[]={0x8a,0x44,0x24,4,0x84,0xc0,0x7c,0x11,0x3a,0x41,8,0x7d,0x0c,0x8b,0x49,4,0x0f,0xbe,0xc0,0x8b,4,0x81,0xc2,4,0};
#define P(b,o,x) (*(void **)((b)+(o))=(void *)(x))
#define I(b,o,x) (*(int *)((b)+(o))=(x))
#define CHECK(x,label) do{++checks;if(!(x)){printf("FAIL %s line%d resultprogress %d/%d/%d\n",label,__LINE__,progress.stage,progress.writes,progress.rollbacks);return 1;}}while(0)
static unsigned int bits(float x){unsigned int b;memcpy(&b,&x,4);return b;}
static void *__fastcall team_lookup(void *database,void *unused,int uid)
{(void)unused;if(database!=&db)return NULL;
 if(large_native)return uid>=100000&&uid<100000+large_count?large_native[uid-100000].team:NULL;
 return uid>=1001&&uid<=1003?m.teams[uid-1001]:NULL;}
static void *__fastcall club_lookup(void *database,void *unused,int uid)
{int i;(void)unused;if(database!=&db)return NULL;if(large_native)return uid>=200000&&uid<200000+large_count?large_native[uid-200000].club:NULL;for(i=0;i<3;++i)if(*(int *)(m.clubs[i]+0x14)==uid)return m.clubs[i];return NULL;}
static void *__fastcall nation_lookup(void *database,void *unused,int uid)
{int i;(void)unused;if(database!=&db)return NULL;for(i=0;i<3;++i)if(*(int *)(m.nations[i]+0x14)==uid)return m.nations[i];if(many_nations)for(i=0;i<50;++i)if(*(int *)(extra[i].nation+0x14)==uid)return extra[i].nation;return NULL;}
static int __cdecl held(void *ctx,unsigned int epoch,unsigned int token,int season)
{
    ++held_calls;if(ctx!=&db||epoch!=9||token!=71||season!=2008)return 0;
    if(held_calls==mutate_at)m.clubs[2][0x28]^=1;
    return held_calls==held_fail?0:1;
}
static int __cdecl write_hook(void *ctx,void *dst,const void *src,unsigned int bytes,int rollback)
{
    if(ctx!=&db)return 0;
    if(rollback){++rollback_calls;if(rollback_fail)return 0;memcpy(dst,src,bytes);return 1;}
    ++write_calls;
    if(reenter){fm08_uefa_projection_progress p;reenter=0;nested_result=fm08_uefa_coefficient_project(&api,&plan,&nested,sizeof nested,&p);}
    if(write_calls==throw_at){memcpy(dst,src,1);RaiseException(0xE0001234,0,0,NULL);}
    if(write_calls==fail_at){memcpy(dst,src,bytes>1?bytes/2:1);return 0;}
    memcpy(dst,src,bytes);if(write_calls==corrupt_at)((byte *)dst)[bytes-1]^=1;return 1;
}
static int __cdecl sort_shadow(void *ctx,void **rows,int count)
{
    int i,j;void *current;float value,previous;
    ++sort_calls;if(ctx!=&db||count!=plan.nation_count||rows==(void **)m.seed_rows||rows==rank53){++sort_errors;return 0;}
    for(i=0;i<count;++i){byte check[0x2C];memset(check,0,sizeof check);memcpy(check+0x10,(byte *)rows[i]+0x10,4);
        if((byte *)rows[i]!=(byte *)rows[0]+i*0x2C||memcmp(check,rows[i],sizeof check))++sort_errors;}
    if(sort_bad==1)return 0;if(sort_bad==2){rows[1]=rows[0];return 1;}
    if(sort_bad==3){rows[1]=m.rows[0];return 1;}if(sort_bad==4){rows[1]=(byte *)rows[0]+1;return 1;}
    if(sort_bad==5)return 1;if(sort_bad==6){((byte *)rows[0])[0]=1;return 1;}if(sort_bad==7)return 2;
    for(i=1;i<count;++i){current=rows[i];memcpy(&value,(byte *)current+0x10,4);j=i;
        while(j){memcpy(&previous,(byte *)rows[j-1]+0x10,4);if(value<previous||(!reverse_equal&&value==previous))break;rows[j]=rows[j-1];--j;}rows[j]=current;}
    if(sort_bad==8)m.clubs[2][0x28]^=1;return 1;
}
static void set_native(model *dst,int c,int after)
{
    int j,head;const fm08_uefa_projection_club_value *v=after?&clubs[c].after:&clubs[c].before;
    I(dst->blocks[c],0,(int)v->cache_float_bits);I(dst->blocks[c],20,v->cache_native_int);memcpy(dst->blocks[c]+24,v->current_bytes,2);
    head=dst->blocks[c][16];for(j=0;j<5;++j)dst->values[c][(head+4-j)%5]=v->recent_milli[j];
}
static void set_nation(model *dst,int n,int after)
{
    const fm08_uefa_projection_nation_value *v=after?&nations[n].after:&nations[n].before;
    memcpy(dst->history[n],v->history_float_bits,24);I(dst->rows[n],0x10,(int)v->eur_current_float_bits);I(dst->rows[n],0x1C,(int)v->eur_previous_float_bits);
}
static void setup(int mode,int head)
{
    int i,j;memset(&m,0,sizeof m);memset(clubs,0,sizeof clubs);memset(nations,0,sizeof nations);
    memset(&receipt,0xA5,sizeof receipt);receipt_before=receipt;memset(&progress,0xCC,sizeof progress);memset(&api,0,sizeof api);memset(&plan,0,sizeof plan);
    write_calls=rollback_calls=fail_at=corrupt_at=throw_at=rollback_fail=held_calls=held_fail=mutate_at=reenter=nested_result=0;
    many_nations=sort_calls=sort_bad=sort_errors=reverse_equal=0;
    m.club_vt[27]=(void *)raw_nation_getter;m.list_vt[11]=(void *)raw_byte_getter;
    I(m.seed,0,0x0160E5E4);I(m.seed,0x54,0x0160E568);P(m.seed,0x58,m.seed_rows);I(m.seed,0x5C,3);I(m.seed,0x60,3);
    for(i=0;i<3;++i){
        nations[i].uid=i==0?765:i==1?770:778;
        I(m.nations[i],0,0x015AA73C);I(m.nations[i],0x14,nations[i].uid);I(m.nations[i],0x1BC,0x015A9FB4);P(m.nations[i],0x1C0,m.history[i]);m.nations[i][0x1C4]=6;
        P(m.rows[i],0,m.nations[i]);I(m.rows[i],0x14,0xC00900A2);m.seed_rows[i]=m.rows[i];
        for(j=0;j<6;++j)nations[i].before.history_float_bits[j]=bits((float)(j+i)+0.125f);
        nations[i].before.eur_current_float_bits=bits(79.3115f+(float)i);nations[i].before.eur_previous_float_bits=bits(73.25f+(float)i);
        nations[i].after=nations[i].before;nations[i].after.eur_current_float_bits=bits(45.75f+(float)i);nations[i].after.eur_previous_float_bits=nations[i].after.eur_current_float_bits;
        if(mode==2){for(j=0;j<5;++j)nations[i].after.history_float_bits[j]=nations[i].before.history_float_bits[j+1];nations[i].after.history_float_bits[5]=bits(0);}
        set_nation(&m,i,0);
        clubs[i].team_uid=1001+i;clubs[i].club_uid=i==2?0x5747C2:2001+i;clubs[i].association_uid=i==2?778:nations[i].uid;
        clubs[i].raw_nation_uid=i==2?770:nations[i].uid;clubs[i].expected_head=head;
        I(m.teams[i],0x14,clubs[i].team_uid);P(m.teams[i],0x38,m.clubs[i]);
        P(m.clubs[i],0,m.club_vt);I(m.clubs[i],0x14,clubs[i].club_uid);P(m.clubs[i],0x64,m.list_vt);m.members[i][0]=m.teams[i];P(m.clubs[i],0x68,m.members[i]);m.clubs[i][0x6C]=1;
        P(m.clubs[i],0xDC,m.nations[i==2?1:i]);P(m.clubs[i],0x1B4,m.blocks[i]);I(m.blocks[i],4,0x01599454);P(m.blocks[i],8,m.entries[i]);m.blocks[i][12]=5;m.blocks[i][16]=(byte)head;
        m.blocks[i][26]=0xA1;m.blocks[i][27]=0xB2;for(j=0;j<5;++j)m.entries[i][j]=&m.values[i][j];
        clubs[i].before.cache_float_bits=bits(38.55799865722656f+(float)i);clubs[i].before.cache_native_int=14473+i;
        clubs[i].before.current_bytes[0]=23;clubs[i].before.current_bytes[1]=17;
        for(j=0;j<5;++j)clubs[i].before.recent_milli[j]=10000+i*100+j*11;
        clubs[i].after=clubs[i].before;clubs[i].after.cache_float_bits=bits(27.125f+(float)i);clubs[i].after.cache_native_int=19001+i;
        if(mode==2){clubs[i].after.current_bytes[0]=clubs[i].after.current_bytes[1]=0;
            for(j=1;j<5;++j)clubs[i].after.recent_milli[j]=clubs[i].before.recent_milli[j-1];clubs[i].after.recent_milli[0]=1875+i;}
        set_native(&m,i,0);
    }
    api.abi=1;api.database=&db;api.euro_seed=m.seed;api.context=&db;api.team_lookup=team_lookup;api.club_lookup=club_lookup;api.nation_lookup=nation_lookup;api.held=held;api.write=write_hook;
    plan.abi=1;plan.mode=(unsigned int)mode;plan.epoch=9;plan.owner_token=71;plan.operation_id_low=1759;plan.season=2008;plan.club_count=3;plan.nation_count=3;plan.clubs=clubs;plan.nations=nations;
    saved=m;expected=m;for(i=0;i<3;++i){set_native(&expected,i,1);set_nation(&expected,i,1);}
}
static void setup53(void)
{
    int i;setup(2,4);memset(extra,0,sizeof extra);memcpy(nations53,nations,sizeof nations);
    for(i=0;i<3;++i)rank53[i]=m.rows[i];
    for(i=0;i<50;++i){extra_nation *e=&extra[i];fm08_uefa_projection_nation *r=&nations53[i+3];
        *r=nations[0];r->uid=2000+i;r->after.eur_current_float_bits=bits((float)(i+100));
        I(e->nation,0,0x015AA73C);I(e->nation,0x14,r->uid);I(e->nation,0x1BC,0x015A9FB4);P(e->nation,0x1C0,e->history);e->nation[0x1C4]=6;
        P(e->row,0,e->nation);memcpy(e->history,r->before.history_float_bits,24);I(e->row,0x10,(int)r->before.eur_current_float_bits);I(e->row,0x1C,(int)r->before.eur_previous_float_bits);
        rank53[i+3]=e->row;
    }
    P(m.seed,0x58,rank53);I(m.seed,0x5C,53);I(m.seed,0x60,53);many_nations=1;
    plan.nations=nations53;plan.nation_count=53;api.sort_shadow=sort_shadow;saved=m;memcpy(extra_before,extra,sizeof extra);memcpy(rank53_before,rank53,sizeof rank53);
}
static int setup_large(void)
{
    int i,j;large_count=8192;
    large_native=(large_club *)calloc((size_t)large_count,sizeof *large_native);
    large_rows=(fm08_uefa_projection_club *)calloc((size_t)large_count,sizeof *large_rows);
    if(!large_native||!large_rows)return 0;
    for(i=0;i<large_count;++i){large_club *l=&large_native[i];fm08_uefa_projection_club *r=&large_rows[i];
        *r=clubs[0];r->team_uid=100000+i;r->club_uid=200000+i;r->expected_head=i%5;
        memcpy(l->team,m.teams[0],sizeof l->team);memcpy(l->club,m.clubs[0],sizeof l->club);memcpy(l->block,m.blocks[0],sizeof l->block);
        I(l->team,0x14,r->team_uid);P(l->team,0x38,l->club);I(l->club,0x14,r->club_uid);l->member[0]=l->team;
        P(l->club,0x68,l->member);P(l->club,0x1B4,l->block);P(l->block,8,l->entries);l->block[16]=(byte)r->expected_head;
        for(j=0;j<5;++j){l->entries[j]=&l->values[j];l->values[(r->expected_head+4-j)%5]=r->before.recent_milli[j];}
    }
    plan.clubs=large_rows;plan.club_count=large_count;api.write=NULL;return 1;
}
static int run(void){return fm08_uefa_coefficient_project(&api,&plan,&receipt,sizeof receipt,&progress);}
int main(int argc,char **argv)
{
    int h,i,result,receipt_bytes=sizeof receipt;FILE *f=NULL;int *readonly_item;DWORD old_protect;
    CHECK(receipt_bytes==40,"pointer-free receipt40");
    for(h=0;h<5;++h){setup(2,h);CHECK(run()==1,"closure every existing ringhead applies");CHECK(!memcmp(&m,&expected,sizeof m),"exact target bytes only all pointers padding counters preserved");
        CHECK(receipt.mode==2&&receipt.epoch==9&&receipt.owner_token==71&&receipt.operation_id_low==1759&&receipt.season==2008&&receipt.club_count==3&&receipt.nation_count==3,"receipt identity exact no inferred date");
        CHECK(progress.writes==33&&progress.rollbacks==0,"whole closure exact changed spans");
        CHECK(run()==2&&progress.writes==0&&!memcmp(&m,&expected,sizeof m),"whole-after repeat idempotent no second shift");}
    setup(1,3);CHECK(run()==1&&!memcmp(&m,&expected,sizeof m),"initial cache only preserves all native histories and current counters");
    CHECK(progress.writes==12,"initial FLOAT INT independent and both EUR caches");
    CHECK(*(int *)(m.blocks[0]+20)==19001&&*(unsigned int *)m.blocks[0]==bits(27.125f),"native cache INT not derived from FLOAT");
    if(argc>1){CHECK(fopen_s(&f,argv[1],"wb")==0&&f,"owned receipt file open");CHECK(fwrite(&receipt,1,sizeof receipt,f)==sizeof receipt,"actual owned receipt40 write");fclose(f);}
    setup(2,1);CHECK(fm08_uefa_coefficient_projection_after(&api,&plan,&receipt,&progress)==0&&!write_calls&&!memcmp(&m,&saved,sizeof m),"readonly verifier refuses before and never projects");
    CHECK(run()==1,"create actual closure receipt for readonly proof");
    write_calls=0;CHECK(fm08_uefa_coefficient_projection_after(&api,&plan,&receipt,&progress)==1&&!write_calls&&!memcmp(&m,&expected,sizeof m),"readonly exact whole-after plus receipt identity");
    receipt.owner_token++;CHECK(fm08_uefa_coefficient_projection_after(&api,&plan,&receipt,&progress)==0&&!write_calls,"readonly refuses changed receipt identity");receipt.owner_token--;
    I(m.blocks[2],20,clubs[2].before.cache_native_int);saved=m;CHECK(fm08_uefa_coefficient_projection_after(&api,&plan,&receipt,&progress)==0&&!write_calls&&!memcmp(&m,&saved,sizeof m),"readonly refuses mixed without repairing any byte");
    setup(2,1);api.write=NULL;CHECK(run()==1&&!memcmp(&m,&expected,sizeof m),"production direct memcpy path no storage callback");
    for(i=1;i<=33;++i){setup(2,2);fail_at=i;CHECK(run()==-1,"each partial write fault rolls back");CHECK(!memcmp(&m,&saved,sizeof m)&&!memcmp(&receipt,&receipt_before,sizeof receipt),"all native before bytes and unpublished receipt exactly restored");CHECK(progress.writes==i&&progress.rollbacks==i,"including failing partial span journaled");}
    setup(2,4);corrupt_at=17;CHECK(run()==-1&&!memcmp(&m,&saved,sizeof m),"success callback with wrong readback rolls back all");
    setup(2,0);throw_at=23;CHECK(run()==-1&&!memcmp(&m,&saved,sizeof m),"SEH after partial native write rolls back exact");
    setup(2,0);held_fail=3;CHECK(run()==-1&&!memcmp(&m,&saved,sizeof m),"owner lost after writes exact rollback");
    setup(2,0);held_fail=2;CHECK(run()==0&&!write_calls&&!memcmp(&m,&saved,sizeof m),"owner lost immediately before writes refuses all");
    setup(2,0);mutate_at=2;CHECK(run()==0&&!write_calls,"callback metadata mutation detected before own write");
    setup(2,0);reenter=1;CHECK(run()==1&&nested_result==0&&write_calls==33,"bounded concurrent/reentrant projector refuses no duplicate writes");
    setup(2,0);set_native(&m,0,1);saved=m;CHECK(run()==0&&!write_calls&&!memcmp(&m,&saved,sizeof m),"mixed complete club before/after refuses");
    setup(2,0);I(m.blocks[0],0,(int)clubs[0].after.cache_float_bits);saved=m;CHECK(run()==0&&!write_calls&&!memcmp(&m,&saved,sizeof m),"mixed individual field before/after refuses");
    setup(2,0);I(m.blocks[2],20,99);CHECK(run()==0&&!write_calls,"last club unexpected before preflight before any writes");
    setup(2,0);m.nations[2][0x1C4]=5;CHECK(run()==0&&!write_calls,"NATION exact6 refuses5");
    setup(2,0);m.blocks[2][12]=4;CHECK(run()==0&&!write_calls,"existing club exact5 refuses partial block");
    setup(2,0);m.blocks[2][16]=1;CHECK(run()==0&&!write_calls,"ring head binding must match explicit before");
    setup(2,0);P(m.clubs[2],0x1B4,NULL);CHECK(run()==0&&!write_calls,"missing block no native allocate");
    setup(2,0);m.teams[2][0x40]=1;CHECK(run()==0&&!write_calls,"senior type bound all cohort");
    setup(2,0);I(m.teams[2],0x3C,1);CHECK(run()==0&&!write_calls,"reserves flag refuses");
    setup(2,0);m.members[2][0]=m.teams[1];CHECK(run()==0&&!write_calls,"first senior TEAM ownership exact");
    setup(2,0);clubs[2].association_uid=770;CHECK(run()==0&&!write_calls,"Vaduz competition association special778 not raw770");
    setup(2,0);clubs[2].raw_nation_uid=778;CHECK(run()==0&&!write_calls,"raw constructor nation distinct exact770");
    setup(2,0);clubs[2].team_uid=clubs[0].team_uid;CHECK(run()==0&&!write_calls,"duplicate canonical TEAM refuses");
    setup(2,0);clubs[2].club_uid=clubs[0].club_uid;CHECK(run()==0&&!write_calls,"duplicate canonical CLUB refuses");
    setup(2,0);nations[2].uid=nations[0].uid;CHECK(run()==0&&!write_calls,"duplicate nation refuses");
    setup(2,0);m.seed_rows[2]=m.seed_rows[0];CHECK(run()==0&&!write_calls,"seed row duplicate prevents exact nation coverage");
    setup(2,0);plan.nation_count=2;CHECK(run()==0&&!write_calls,"missing seed row refuses complete cohort");
    setup(2,0);I(m.seed,0x60,2);CHECK(run()==0&&!write_calls,"seed count capacity bound");
    setup(2,0);I(m.seed,0,0);CHECK(run()==0&&!write_calls,"seed VT exact");
    setup(2,0);I(m.nations[2],0,0);CHECK(run()==0&&!write_calls,"canonical nation VT exact");
    setup(2,0);P(m.clubs[2],0x64,(void *)1);CHECK(run()==0&&!write_calls,"invalid native header SEH contained before writes");
    setup(2,0);m.entries[2][0]=m.entries[0][0];CHECK(run()==0&&!write_calls,"cross club writable payload alias refuses");
    setup(2,0);m.entries[2][0]=m.entries[2][1];CHECK(run()==0&&!write_calls,"within ring payload alias refuses");
    setup(2,0);P(m.nations[2],0x1C0,m.history[0]);CHECK(run()==0&&!write_calls,"cross nation FLOAT target alias refuses");
    setup(2,0);m.entries[2][0]=(int *)(m.rows[1]+0x10);CHECK(run()==0&&!write_calls,"cross domain writable alias refuses");
    setup(2,0);m.entries[2][0]=(int *)(m.blocks[2]+8);CHECK(run()==0&&!write_calls,"writable payload alias into protected ring pointer metadata refuses");
    setup(2,0);m.entries[2][0]=(int *)&clubs[1].after.cache_float_bits;CHECK(run()==0&&!write_calls,"native target alias input before/after packet refuses");
    setup(2,0);m.entries[2][0]=(int *)&receipt;CHECK(run()==0&&!write_calls,"native target alias receipt output refuses");
    setup(2,0);m.entries[2][0]=(int *)&progress;CHECK(run()==0&&!write_calls,"native target alias progress output refuses before progress write");
    setup(2,0);readonly_item=(int *)VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);CHECK(readonly_item!=NULL,"owned readonly fault fixture memory");
    *readonly_item=clubs[2].before.recent_milli[4];m.entries[2][0]=readonly_item;
    CHECK(VirtualProtect(readonly_item,4096,PAGE_READONLY,&old_protect),"owned payload readonly page");
    CHECK(run()==0&&!write_calls,"all destination writable preflight catches final readonly payload before first write");
    CHECK(VirtualFree(readonly_item,0,MEM_RELEASE),"release owned memory only no file deletion");
    setup(2,0);clubs[2].after.cache_float_bits=0x7FC00000;CHECK(run()==0&&!write_calls,"nonfinite cache target refuses");
    setup(2,0);clubs[2].before.cache_float_bits=0xBF800000;CHECK(run()==0&&!write_calls,"negative FLOAT before refuses");
    setup(2,0);clubs[2].after.cache_native_int=-1;CHECK(run()==0&&!write_calls,"negative independent cached INT refuses");
    setup(2,0);clubs[2].after.recent_milli[4]=-1;CHECK(run()==0&&!write_calls,"negative native club history refuses");
    setup(2,0);nations[2].after.history_float_bits[5]=0x7F800000;CHECK(run()==0&&!write_calls,"nonfinite native federation target refuses");
    setup(2,0);clubs[2].after.reserved[1]=1;CHECK(run()==0&&!write_calls,"typed reserved bits strict");
    setup(1,0);clubs[2].after.current_bytes[0]=0;CHECK(run()==0&&!write_calls,"initial cannot clear native current bytes");
    setup(1,0);clubs[2].after.recent_milli[0]=0;CHECK(run()==0&&!write_calls,"initial cannot invent rotated history");
    setup(1,0);nations[2].after.history_float_bits[0]=0;CHECK(run()==0&&!write_calls,"initial cannot rewrite federation history");
    setup(1,0);nations[2].after.eur_previous_float_bits=bits(99);CHECK(run()==0&&!write_calls,"initial both EUR caches same explicit SUM");
    setup(2,0);plan.season=1899;CHECK(run()==0&&!write_calls,"invalid year refuses");
    setup(2,0);plan.season=2201;CHECK(run()==0&&!write_calls,"future year bound refuses");
    setup(2,0);plan.epoch=0;CHECK(run()==0&&!write_calls,"zero epoch refuses");
    setup(2,0);plan.operation_id_low=0;CHECK(run()==0&&!write_calls,"operation identity mandatory");
    setup(2,0);plan.mode=3;CHECK(run()==0&&!write_calls,"unknown projection mode refuses");
    setup(2,0);plan.club_count=8193;CHECK(run()==0&&!write_calls,"bounded8192 cohort no overflow");
    setup(2,0);plan.club_count=0;CHECK(run()==0&&!write_calls,"no empty club cohort proof");
    setup(2,0);CHECK(fm08_uefa_coefficient_project(&api,&plan,&receipt,sizeof receipt-1,&progress)==0&&!write_calls,"short receipt capacity refuses");
    setup(2,2);api.sort_shadow=sort_shadow;expected.seed_rows[0]=m.rows[2];expected.seed_rows[1]=m.rows[1];expected.seed_rows[2]=m.rows[0];
    CHECK(run()==1&&sort_calls==1&&!sort_errors&&!memcmp(&m,&expected,sizeof m),"owned shadow sort joins exact scalar and pointer-order transaction");
    CHECK(progress.writes==34,"same three pointers are one extra journal span");
    CHECK(run()==2&&progress.writes==0&&sort_calls==2&&!sort_errors&&!memcmp(&m,&expected,sizeof m),"retry sorts from original request order and recognizes exact whole after");
    CHECK(fm08_uefa_coefficient_projection_after(&api,&plan,&receipt,&progress)==1&&!sort_errors,"readonly verifies expected after pointer order too");
    m.seed_rows[0]=m.rows[0];m.seed_rows[2]=m.rows[2];saved=m;
    CHECK(fm08_uefa_coefficient_projection_after(&api,&plan,&receipt,&progress)==0&&!memcmp(&m,&saved,sizeof m),"readonly mixed stale row order refuses without repair");
    write_calls=0;CHECK(run()==0&&!write_calls,"scalar-after/order-before refuses direct apply too");
    setup(2,1);api.sort_shadow=sort_shadow;m.seed_rows[0]=m.rows[2];m.seed_rows[2]=m.rows[0];saved=m;
    CHECK(run()==0&&!write_calls&&!memcmp(&m,&saved,sizeof m),"scalar-before/order-after mixed transaction refuses");
    setup(2,1);api.sort_shadow=sort_shadow;P(m.nations[0],0x1C0,m.seed_rows);
    CHECK(run()==0&&!write_calls,"pointer-order journal cannot alias scalar history target");
    setup(2,1);api.sort_shadow=sort_shadow;for(i=0;i<3;++i){clubs[i].after=clubs[i].before;nations[i].after=nations[i].before;}
    CHECK(run()==1&&progress.writes==1&&m.seed_rows[0]==m.rows[2]&&m.seed_rows[2]==m.rows[0],"order-only change is exact journaled native transaction");
    CHECK(run()==2&&progress.writes==0,"order-only whole-after repeat has no writes");
    for(i=1;i<=8;++i){setup(2,1);api.sort_shadow=sort_shadow;sort_bad=i;CHECK(run()==0&&!write_calls,"invalid shadow result/rows/order/native mutation refuses before writing");}
    setup(2,1);api.sort_shadow=sort_shadow;{fm08_uefa_projection_nation swap=nations[0];nations[0]=nations[2];nations[2]=swap;}
    CHECK(run()==0&&!write_calls&&!memcmp(&m,&saved,sizeof m),"authenticated request nations must be original native before pointer order");
    setup(2,1);api.sort_shadow=sort_shadow;reverse_equal=1;
    for(i=0;i<3;++i)nations[i].after.eur_current_float_bits=bits(55);
    CHECK(run()==1&&m.seed_rows[0]==m.rows[2]&&m.seed_rows[2]==m.rows[0],"injected equal-key algorithm maps exact same native pointers no invented UID tie");
    CHECK(run()==2&&!sort_errors&&progress.writes==0,"equal-key retry reproducible from original before order");
    setup53();CHECK(run()==1&&progress.writes==184&&!sort_errors,"full53 native row permutation joins scalar closure");
    CHECK(rank53[0]==extra[49].row&&rank53[50]==m.rows[2]&&rank53[52]==m.rows[0],"all53 exact existing pointers ranked descending");
    CHECK(run()==2&&progress.writes==0&&!sort_errors,"full53 after order idempotent");
    setup53();fail_at=184;CHECK(run()==-1&&progress.rollbacks==184,"partial212byte pointer-array write rolls back whole184span transaction");
    CHECK(!memcmp(&m,&saved,sizeof m)&&!memcmp(extra,extra_before,sizeof extra)&&!memcmp(rank53,rank53_before,sizeof rank53),"scalar histories/cache and original53pointer order exactly restored");
    setup53();corrupt_at=184;CHECK(run()==-1&&!memcmp(rank53,rank53_before,sizeof rank53)&&!memcmp(extra,extra_before,sizeof extra),"pointer-order wrong readback restores same pointers plus every scalar");
    setup(1,0);CHECK(setup_large(),"allocate owned8192 cohort and journal on heap");
    CHECK(run()==1&&progress.writes==8192*2+6,"full8192 existing club cohort applies no selected1024 limit");
    CHECK(*(int *)(large_native[8191].block+20)==19001&&large_native[8191].block[16]==8191%5,"last club exact cache and ring metadata preserved");
    CHECK(run()==2&&progress.writes==0,"full8192 afterimage idempotent");
    free(large_rows);free(large_native);large_rows=NULL;large_native=NULL;large_count=0;
    setup(2,0);fail_at=8;rollback_fail=1;result=run();CHECK(result==-2&&progress.terminal_hold&&progress.rollbacks==8,"failed exact rollback explicit terminal hold");
    fail_at=rollback_fail=0;write_calls=0;CHECK(run()==-2&&!write_calls,"terminal process hold cannot be reset by retry");
    printf("PASS %d owned coefficient-projection checks; exact journal only, no FM process/native calls\n",checks);return 0;
}
