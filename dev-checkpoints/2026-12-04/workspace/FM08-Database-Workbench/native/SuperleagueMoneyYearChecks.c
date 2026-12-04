/* Reuse the native ABI fixture AND its regressions,without linking any FM process. */
#define main sg_prior_checks_main
#include "SuperleagueMoneyChecks.c"
#undef main
#include "SuperleagueMoneyYear.h"
static sg_money_year year,restored,guard_year;
static unsigned char snapshot[sizeof(sg_money_year)];
static unsigned char world_key[32]={1},policy_hash[32]={2},schedule_hash[32]={3},facts_hash[32]={4};
static int group,save_attempts;
static void __fastcall year_credit(void *c,void *unused,void *t,int amount,int income,void *s)
{
    int index=*(int *)((byte *)t+0x14)-1;(void)unused;
    NEED(c==comp&&s==stage&&income==8&&amount>0&&index>=0&&index<20);
    NEED(!year.rows[group][index].paid);
    NEED(!sg_year_export(&year,snapshot,sizeof snapshot));++save_attempts;
    integer(finances[index],4,*(int *)(finances[index]+4)+amount);++credits;
    if(partial&&credits==2)teams[2][0x40]=1;
}
static void write_new(const char *path,const void *data,size_t n)
{
    FILE *f=fopen(path,"rb");if(f){fclose(f);NEED(0);}
    f=fopen(path,"wb");NEED(f!=0);NEED(fwrite(data,1,n,f)==n);NEED(!fclose(f));
}
static void read_exact(const char *path,void *data,size_t n)
{
    FILE *f=fopen(path,"rb");NEED(f!=0);NEED(fread(data,1,n,f)==n);NEED(fgetc(f)==EOF);NEED(!fclose(f));
}
static void prepare_rows(const sg_money_api *api,int g,sg_money_row rows[20])
{
    sg_money_batch quoted;
    int i;for(i=0;i<20;++i){rows[i].team_uid=i+1;rows[i].gbp=g==12?(20-i)*3760000:(g<4?8867084:8867083);
        rows[i].native_base=0;rows[i].paid=0;}
    NEED(sg_money_quote(api,epoch,world,2007,1900000001,rows,&quoted));
    memcpy(rows,quoted.rows,sizeof quoted.rows);
}
int main(int argc,char **argv)
{
    sg_money_api api;sg_money_row rows[20];int ids[20],g,i,n,old_fx;unsigned int due;
    NEED(argc==5||argc==6);
    if(argc==6){
        /* Fresh process: restore matching synthetic native banks AND pointer-free paid archive. */
        setup(&api,rows);api.credit=year_credit;active=0;stage[0x20]=1;
        read_exact(argv[1],snapshot,sizeof snapshot);
        read_exact(argv[2],finances,sizeof finances);
        NEED(sg_year_import(&year,snapshot,sizeof snapshot,world_key,policy_hash,schedule_hash));
        NEED(year.returned_credits==2);group=0;old_fx=fx;
        NEED(sg_year_apply(&year,group,20070701,&api,epoch,world,&n)&&n==18&&credits==18&&fx==old_fx);
        NEED(sg_year_apply(&year,group,20070701,&api,epoch,world,&n)&&!n&&credits==18);
        NEED(sg_year_export(&year,snapshot,sizeof snapshot));write_new(argv[3],snapshot,sizeof snapshot);
        write_new(argv[4],finances,sizeof finances);
        printf("{\"status\":\"PASS_FRESH_PROCESS_PARTIAL_RESTORE_MOCK_NOT_FM\",\"checks\":%d,\"returned_before\":2,\"new_mock_credits\":18,\"fx\":%d,\"native_game_credits\":0}\n",checks,fx);return 0;
    }
    NEED(sg_prior_checks_main()==0);
    setup(&api,rows);api.credit=year_credit;active=0;save_attempts=0;
    for(i=0;i<20;++i)ids[i]=i+1;
    NEED(sg_year_init(&year,2007,1900000001,ids,world_key,policy_hash,schedule_hash));
    NEED(sg_year_valid(&year)&&year.returned_credits==0);
    prepare_rows(&api,0,rows);NEED(sg_year_freeze(&year,0,20070701,facts_hash,rows));guard_year=year;
    rows[19].gbp++;NEED(!sg_year_freeze(&year,0,20070701,facts_hash,rows)&&!memcmp(&year,&guard_year,sizeof year));rows[19].gbp--;
    NEED(!sg_year_apply(&year,0,20070630,&api,epoch,world,&n)&&!n&&!credits);
    partial=1;group=0;NEED(!sg_year_apply(&year,0,20070701,&api,epoch,world,&n)&&n==2&&credits==2);
    NEED(sg_year_valid(&year)&&year.returned_credits==2&&save_attempts==2);
    NEED(sg_year_export(&year,snapshot,sizeof snapshot));write_new(argv[1],snapshot,sizeof snapshot);
    write_new(argv[2],finances,sizeof finances);
    memset(&restored,0x55,sizeof restored);guard_year=restored;
    world_key[0]=8;NEED(!sg_year_import(&restored,snapshot,sizeof snapshot,world_key,policy_hash,schedule_hash)&&!memcmp(&restored,&guard_year,sizeof restored));world_key[0]=1;
    snapshot[8]=0;NEED(!sg_year_import(&restored,snapshot,sizeof snapshot,world_key,policy_hash,schedule_hash));
    NEED(sg_year_export(&year,snapshot,sizeof snapshot));
    NEED(sg_year_import(&restored,snapshot,sizeof snapshot,world_key,policy_hash,schedule_hash));
    NEED(!memcmp(&year,&restored,sizeof year));year=restored;
    teams[2][0x40]=0;partial=0;old_fx=fx;
    NEED(sg_year_apply(&year,0,20070701,&api,epoch,world,&n)&&n==18&&year.returned_credits==20&&credits==20&&fx==old_fx);
    NEED(sg_year_freeze(&year,0,20070701,facts_hash,rows)&&year.returned_credits==20);
    NEED(sg_year_apply(&year,0,20070701,&api,epoch,world,&n)&&!n&&credits==20);
    /* Final merit refuses an unfinished native stage,even with a frozen quote. */
    prepare_rows(&api,12,rows);NEED(sg_year_freeze(&year,12,20080531,facts_hash,rows));group=12;
    NEED(!sg_year_apply(&year,12,20080531,&api,epoch,world,&n)&&!n&&credits==20);
    stage[0x20]=1;NEED(sg_year_apply(&year,12,20080531,&api,epoch,world,&n)&&n==20);
    for(g=1;g<12;++g){
        prepare_rows(&api,g,rows);due=(unsigned int)((2007+(g>=6))*10000+((6+g)%12+1)*100+1);group=g;
        NEED(sg_year_freeze(&year,g,due,facts_hash,rows));
        NEED(sg_year_apply(&year,g,due,&api,epoch,world,&n)&&n==20);
    }
    NEED(year.returned_credits==260&&credits==260&&save_attempts==260&&fx==260&&sg_year_valid(&year));
    for(i=0;i<20;++i)NEED(*(int *)(finances[i]+4)==1000+106405000+(20-i)*3760000);
    NEED(sg_year_export(&year,snapshot,sizeof snapshot));write_new(argv[3],snapshot,sizeof snapshot);write_new(argv[4],finances,sizeof finances);
    printf("{\"status\":\"PASS_X86_POINTER_FREE_YEAR_AND_NATIVE_MOCK_NO_FM_SAVE_OWNER\",\"checks\":%d,\"year_bytes\":%u,\"mock_credits\":%d,\"snapshot_attempts_refused_during_credit\":%d,\"initial_conversions\":%d,\"native_game_credits\":0}\n",checks,(unsigned int)sizeof year,credits,save_attempts,fx);
    return 0;
}
