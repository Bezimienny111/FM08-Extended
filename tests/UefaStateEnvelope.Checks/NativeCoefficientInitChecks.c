#include "Fm08UefaCoefficientInit.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>

static int checks,calls,fail_at,partial_at,bad_return,binding_ok,reenter,reentered,argument_errors,db;
static unsigned char teams[4][0x74],clubs[4][0x1B8],nations[3][0x1D0],blocks[4][0x1C];
static float histories[3][6];static int values[4][5];static int *entries[4][5];
static void *club_vt[28],*list_vt[12],*members[4][1];
static fm08_uefa_coefficient_request requests[4];
static fm08_uefa_coefficient_api api;
static fm08_uefa_coefficient_receipt receipt,saved,nested;
static const unsigned char zero_row[48]={0};
static const unsigned char raw_nation_getter[]={0x8b,0x81,0xdc,0,0,0,0xc3};
static const unsigned char raw_byte_getter[]={0x8a,0x44,0x24,4,0x84,0xc0,0x7c,0x11,0x3a,0x41,8,0x7d,0x0c,0x8b,0x49,4,0x0f,0xbe,0xc0,0x8b,4,0x81,0xc2,4,0};
#define P(b,o,x) (*(void **)((b)+(o))=(void *)(x))
#define I(b,o,x) (*(int *)((b)+(o))=(x))
#define CHECK(x,m) do{++checks;if(!(x)){printf("FAIL %s line%d\n",m,__LINE__);return 1;}}while(0)
static void block(int index,int count)
{
    int n;float points=49.5005f;
    memset(blocks[index],0,sizeof blocks[index]);memcpy(blocks[index],&points,4);
    I(blocks[index],4,0x01599454);P(blocks[index],8,entries[index]);blocks[index][12]=(unsigned char)count;blocks[index][16]=1;I(blocks[index],20,49500);
    for(n=0;n<5;++n){values[index][n]=(n+1)*3300;entries[index][(1+n)%5]=&values[index][n];}
    P(clubs[index],0x1B4,blocks[index]);
}
static void *__fastcall team_lookup(void *database,void *unused,int uid)
{(void)unused;if(database!=&db||uid<1001||uid>1004)return NULL;return teams[uid-1001];}
static void *__fastcall nation_lookup(void *database,void *unused,int uid)
{int n;(void)unused;if(database!=&db)return NULL;for(n=0;n<3;++n)if(*(int *)(nations[n]+0x14)==uid)return nations[n];return NULL;}
static int __cdecl binding(void){return binding_ok;}
static void *__fastcall create(void *club,void *unused,int enabled,int forward)
{
    int n;fm08_uefa_coefficient_progress progress;
    ++calls;if(unused||enabled!=1||forward!=0)++argument_errors;
    if(reenter){reenter=0;reentered=fm08_uefa_coefficient_init_selected(&api,2007,requests,4,&nested,sizeof nested,&progress)==0;}
    if(calls==fail_at)return NULL;
    for(n=0;n<4;++n)if(club==clubs[n]){block(n,calls==partial_at?3:5);return bad_return?blocks[(n+1)%4]:blocks[n];}
    ++argument_errors;return NULL;
}
static void setup(int existing)
{
    int n,k;memset(teams,0,sizeof teams);memset(clubs,0,sizeof clubs);memset(nations,0,sizeof nations);
    memset(blocks,0,sizeof blocks);memset(&api,0,sizeof api);memset(&receipt,0xA5,sizeof receipt);saved=receipt;
    memset(&nested,0x5A,sizeof nested);calls=fail_at=partial_at=bad_return=reenter=reentered=argument_errors=0;binding_ok=1;
    club_vt[27]=(void *)raw_nation_getter;list_vt[11]=(void *)raw_byte_getter;
    for(n=0;n<3;++n){I(nations[n],0,0x015AA73C);I(nations[n],0x14,n==0?765:n==1?770:778);I(nations[n],0x1BC,0x015A9FB4);P(nations[n],0x1C0,histories[n]);nations[n][0x1C4]=6;for(k=0;k<6;++k)histories[n][k]=(float)((k+1)*10);}
    for(n=0;n<4;++n){I(teams[n],0x14,1001+n);P(teams[n],0x38,clubs[n]);P(clubs[n],0,club_vt);I(clubs[n],0x14,2001+n);
        P(clubs[n],0x64,list_vt);members[n][0]=teams[n];P(clubs[n],0x68,members[n]);clubs[n][0x6C]=1;P(clubs[n],0xDC,nations[0]);
        requests[n].uid=1001+n;requests[n].nation=765;requests[n].missing_at_allocation=!(existing&(1<<n));if(existing&(1<<n))block(n,5);}
    api.abi=1;api.database=&db;api.team_lookup=team_lookup;api.nation_lookup=nation_lookup;api.coefficient_getter=create;api.binding_valid=binding;
}
static int run(fm08_uefa_coefficient_progress *p){return fm08_uefa_coefficient_init_selected(&api,2007,requests,4,&receipt,sizeof receipt,p);}
int main(int argc,char **argv)
{
    int result,receipt_bytes=sizeof(fm08_uefa_coefficient_receipt),row_bytes=sizeof(fm08_uefa_coefficient_receipt_row);unsigned int bits;float points=49.5005f;fm08_uefa_coefficient_progress progress;
    CHECK(receipt_bytes==49168&&row_bytes==48,"exact wire bytes");
    setup(1);result=run(&progress);CHECK(result==1&&calls==3&&argument_errors==0,"actual fastcall boundary create1 forward0 for missing only");
    CHECK(progress.stage==UEFA_COEF_DONE&&progress.created_count==3&&!progress.failed_uid,"complete progress receipt");
    CHECK(receipt.abi==1&&receipt.bytes==49168&&receipt.season==2007&&receipt.count==4,"fixed complete header");
    memcpy(&bits,&points,4);CHECK(receipt.rows[1].native_float_bits==bits&&receipt.rows[1].coefficient_milli==49500,"exact independent FLOATbits and stored milli no recomputation");
    CHECK(receipt.rows[1].history_count==5&&receipt.rows[1].recent_milli[0]==16500&&receipt.rows[1].recent_milli[4]==3300,"five ring entries latest-first respecting head1");
    CHECK(receipt.rows[0].flags==0&&receipt.rows[1].flags==7,"original existing versus initial missing before attempt and native create");
    CHECK(receipt.rows[1].constructor_nation==765&&receipt.rows[1].nation==765,"constructor country separately captured");
    CHECK(!memcmp(&receipt.rows[4],zero_row,48)&&receipt.rows[1023].flags==0,"unused receipt tail zero");
    if(argc>1){FILE *f=NULL;CHECK(fopen_s(&f,argv[1],"wb")==0&&f,"receipt output open owned file");CHECK(fwrite(&receipt,1,sizeof receipt,f)==sizeof receipt,"receipt write exact bytes");fclose(f);}
    calls=0;result=run(&progress);CHECK(result==1&&calls==0&&progress.created_count==0,"idempotent retry skips all existing native blocks");
    CHECK(receipt.rows[1].flags==1&&requests[1].missing_at_allocation==1,"retry preserves authenticated initialmissing provenance");
    setup(0);I(teams[3],0x3C,4);CHECK(run(&progress)==0&&calls==0&&!memcmp(&receipt,&saved,sizeof receipt),"ALL-cohort senior preflight before first mutation");
    setup(0);members[3][0]=teams[2];CHECK(run(&progress)==0&&calls==0,"firstTEAM owner mismatch last cohort refuses before create");
    setup(0);requests[3].uid=1001;CHECK(run(&progress)==0&&calls==0,"duplicate selected UID refuses before create");
    setup(0);I(teams[3],0x14,999);CHECK(run(&progress)==0&&calls==0,"canonical lookup UID mismatch before create");
    setup(0);requests[3].nation=770;CHECK(run(&progress)==0&&calls==0,"wrong selected association refuses all before create");
    setup(0);nations[0][0x1C4]=4;CHECK(run(&progress)==0&&calls==0,"missing constructor history refuses before create");
    setup(0);I((unsigned char *)histories[0],0,0x7FC00000);CHECK(run(&progress)==0&&calls==0,"nonfinite constructor history refuses before create");
    setup(0);histories[0][4]=1.0e30f;CHECK(run(&progress)==0&&calls==0,"unrepresentable constructor conversion refuses before create");
    setup(0);requests[0].missing_at_allocation=2;CHECK(run(&progress)==0&&calls==0,"initial missing flag requires canonical0or1");
    setup(0);requests[0].missing_at_allocation=0;CHECK(run(&progress)==0&&calls==0,"block disappearing since original known snapshot refuses");
    setup(1);requests[0].missing_at_allocation=-1;CHECK(run(&progress)==0&&calls==0,"negative initial source flag refuses before create");
    setup(1);I(blocks[0],20,-1);CHECK(run(&progress)==0&&calls==0,"bad existing coefficient preflight blocks other mutations");
    {float independent=38.55799865722656f;setup(1);memcpy(blocks[0],&independent,4);I(blocks[0],20,14473);memcpy(&bits,&independent,4);
        CHECK(run(&progress)==1&&receipt.rows[0].native_float_bits==bits&&receipt.rows[0].coefficient_milli==14473,"native FLOAT38.557998657 and storedINT14473 are independent valid cached facts");}
    setup(0);binding_ok=0;CHECK(run(&progress)==0&&calls==0,"invalid native code binding refuses before create");
    setup(0);P(clubs[3],0x64,(void *)1);CHECK(run(&progress)==0&&calls==0,"invalid list pointer SEH contained before create");
    setup(0);fail_at=2;CHECK(run(&progress)==-1&&calls==2&&progress.created_count==1,"main native allocation failure exposes partial progress");
    CHECK(!memcmp(&receipt,&saved,sizeof receipt)&&*(void **)(clubs[0]+0x1B4)&&!*(void **)(clubs[1]+0x1B4),"failed cohort has no published partial metadata and retains native success");
    fail_at=0;calls=0;CHECK(run(&progress)==1&&calls==3,"retry only remaining three missing native blocks");
    CHECK(receipt.rows[0].flags==1&&receipt.rows[1].flags==7,"retry distinguishes created earlier from created now without losing origin");
    setup(0);partial_at=1;CHECK(run(&progress)==-1&&calls==1&&progress.created_count==1&&!memcmp(&receipt,&saved,sizeof receipt),"native partial inner allocation is not accepted as a complete five-history block");
    calls=0;partial_at=0;CHECK(run(&progress)==0&&calls==0,"existing partial constructor cannot be silently recreated or zero-filled on retry");
    setup(0);bad_return=1;CHECK(run(&progress)==-1&&calls==1&&progress.created_count==1&&!memcmp(&receipt,&saved,sizeof receipt),"returned native block must equal actual CLUB pointer while observed mutation remains reported");
    setup(0);I(clubs[0],0x14,0x5747C2);P(clubs[0],0xDC,nations[1]);requests[0].nation=778;CHECK(run(&progress)==1,"Vaduz special competition association remains eligible");
    CHECK(receipt.rows[0].nation==778&&receipt.rows[0].constructor_nation==770,"Vaduz constructor uses raw country independently of eligible association");
    setup(0);reenter=1;CHECK(run(&progress)==1&&reentered&&calls==4,"nested selected init refuses without duplicate creation");
    setup(0);CHECK(fm08_uefa_coefficient_init_selected(&api,2007,requests,4,&receipt,sizeof receipt-1,&progress)==0&&calls==0,"short output capacity refuses without mutation");
    CHECK(fm08_uefa_coefficient_init_selected(&api,2007,requests,0,&receipt,sizeof receipt,&progress)==0,"empty cohort refuses");
    CHECK(!fm08_uefa_coefficient_binding_valid(),"pinned native binding not present in owned test image");
    printf("PASS %d owned coefficient-init checks; no FM process or native FM call\n",checks);return 0;
}
