#include "RetainedOwnerFixtures.c"
static byte ln[50][0x1D0],lr[50][0x2C];static unsigned int lh[50][6];
static void *lorder[53];static fm08_uefa_projection_nation lrows[53];
static int lsorts,lattest=1,lnext=2009;static unsigned int lepoch=10,ldate=0x07D800B4;
static fm08_uefa_coefficient_load_api lapi;
static byte *row_at(int i){return i<3?m.rows[i]:lr[i-3];}
static void *__fastcall lifecycle_nation(void *database,void *unused,int uid)
{if(uid>=10000&&uid<10050)return database==&db?ln[uid-10000]:NULL;return nation_lookup(database,unused,uid);}
static int __cdecl lifecycle_sort(void *ctx,void **rows,int n)
{
    int i,j;float a,b;void *p;if(ctx!=&db)return 0;++lsorts;
    for(i=1;i<n;++i){p=rows[i];memcpy(&a,(byte *)p+0x10,4);j=i;
        while(j){memcpy(&b,(byte *)rows[j-1]+0x10,4);if(b>=a)break;rows[j]=rows[j-1];--j;}rows[j]=p;}return 1;
}
static void expand53(void)
{
    int i,j;memcpy(lrows,nations,sizeof nations);
    for(i=0;i<53;++i){lorder[i]=row_at(i);if(i<3)continue;
        lrows[i]=nations[0];lrows[i].uid=10000+i-3;
        for(j=0;j<6;++j)lrows[i].before.history_float_bits[j]=bits((float)(j+i)+0.125f);
        lrows[i].after=lrows[i].before;lrows[i].after.eur_current_float_bits=bits(20.0f+(float)(i%5));
        lrows[i].after.eur_previous_float_bits=lrows[i].after.eur_current_float_bits;
        if(plan.mode==2){for(j=0;j<5;++j)lrows[i].after.history_float_bits[j]=lrows[i].before.history_float_bits[j+1];lrows[i].after.history_float_bits[5]=bits(0);}
        I(ln[i-3],0,0x015AA73C);I(ln[i-3],0x14,lrows[i].uid);I(ln[i-3],0x1BC,0x015A9FB4);
        P(ln[i-3],0x1C0,lh[i-3]);ln[i-3][0x1C4]=6;P(lr[i-3],0,ln[i-3]);
        memcpy(lh[i-3],lrows[i].before.history_float_bits,24);
        I(lr[i-3],0x10,(int)lrows[i].before.eur_current_float_bits);I(lr[i-3],0x1C,(int)lrows[i].before.eur_previous_float_bits);
    }
    P(m.seed,0x58,lorder);I(m.seed,0x5C,53);I(m.seed,0x60,53);api.nation_lookup=lifecycle_nation;api.sort_shadow=lifecycle_sort;
    plan.nations=lrows;plan.nation_count=53;owner_api.projection=api;
}
static void known_lifecycle(void)
{
    int i;void *p;for(i=0;i<53;++i)I(row_at(i),0x1C,(int)lrows[i].after.eur_current_float_bits);
    for(i=1;i<53;++i)if(*(unsigned int *)((byte *)lorder[i-1]+0x10)==*(unsigned int *)((byte *)lorder[i]+0x10)){
        p=lorder[i];lorder[i]=lorder[i-1];lorder[i-1]=p;break;}
}
static void request_from_plan(fm08_uefa_coefficient_owner_request *q)
{
    memset(q,0,sizeof *q);q->abi=1;q->bytes=sizeof *q;q->mode=plan.mode;q->season=plan.season;q->epoch=plan.epoch;
    q->owner_token=plan.owner_token;q->operation_id_low=plan.operation_id_low;q->operation_id_high=plan.operation_id_high;
    q->generation=13;q->command_serial=17;q->club_count=3;q->nation_count=53;
    memcpy(q->clubs,clubs,sizeof clubs);memcpy(q->nations,lrows,sizeof lrows);
}
static int __cdecl lifecycle_attest(void *ctx,const fm08_uefa_coefficient_load_api *a)
{return ctx==&db&&lattest&&a->load_generation==3&&a->epoch==lepoch&&a->owner_token==71&&a->date==ldate&&a->next_rollover_year==lnext
    &&a->source==owner_source&&owner_source->phase.status.world_epoch==lepoch;}
static int __cdecl lifecycle_held(void *ctx,unsigned int epoch,unsigned int token,int season)
{return ctx==&db&&epoch==lepoch&&token==71&&season==2008;}
static int __cdecl lifecycle_next(void *ctx){return ctx==&db?lnext:0;}
static int __cdecl lifecycle_bad_held(void *ctx,unsigned int epoch,unsigned int token,int season)
{(void)ctx;(void)epoch;(void)token;(void)season;if(++held_calls==3)m.blocks[0][0]^=1;return 1;}
static void load_api(void)
{
    memset(&lapi,0,sizeof lapi);lapi.abi=1;lapi.load_generation=3;lapi.epoch=lepoch;lapi.owner_token=71;lapi.date=ldate;
    lapi.next_rollover_year=lnext;lapi.source=owner_source;lapi.context=&db;lapi.projection=api;
    lapi.canonical_seed=owner_canonical;lapi.export_full=owner_export;lapi.attest=lifecycle_attest;lapi.log=owner_log;lapi.hold=owner_hold;
}
int main(int argc,char **argv)
{
    const char *scenario;fm08_uefa_coefficient_owner_state *s=&fm08_uefa_coefficient_owner_control;
    fm08_uefa_coefficient_owner_request *saved_q,*saved_copy;fm08_uefa_projection_receipt saved_r,echo,before_echo;
    int result,w,i,partial;void *p;
    if(argc!=3)return 2;scenario=argv[2];partial=!strcmp(scenario,"partial");
    memset(&saved_r,0,sizeof saved_r);
    CHECK(owner_setup(argv[1],2),"retained actual Full source and owned coefficient geometry");if(partial)setup(1,2);expand53();
    saved_q=malloc(sizeof *saved_q);saved_copy=malloc(sizeof *saved_copy);CHECK(saved_q&&saved_copy,"heap detached saved request copies");
    if(!partial){
        if(!strcmp(scenario,"life-zero-head")){for(i=0;i<5;++i)clubs[0].before.recent_milli[i]=clubs[0].after.recent_milli[i]=m.values[0][i]=0;}
        CHECK(run()==1,"actual strict53 scalar+pointer projection");request_from_plan(saved_q);memcpy(saved_copy,saved_q,sizeof *saved_q);saved_r=receipt;
        CHECK(fm08_uefa_coefficient_projection_after(&api,&plan,&receipt,&progress)==1,"strict baseline exact after");
        known_lifecycle();w=write_calls;lsorts=0;
        if(!strncmp(scenario,"life-",5)){
            if(!strcmp(scenario,"life-history"))lh[0][0]^=1;
            if(!strcmp(scenario,"life-club-history"))m.values[0][0]++;
            if(!strcmp(scenario,"life-current"))m.blocks[0][24]++;
            if(!strcmp(scenario,"life-int"))(*(int *)(m.blocks[0]+20))++;
            if(!strcmp(scenario,"life-head")||!strcmp(scenario,"life-zero-head"))m.blocks[0][16]=3;
            if(!strcmp(scenario,"life-previous"))I(row_at(3),0x1C,(int)bits(900.0f));
            if(!strcmp(scenario,"life-cache"))I(row_at(3),0x10,(int)bits(900.0f));
            if(!strcmp(scenario,"life-order")){p=lorder[0];lorder[0]=lorder[52];lorder[52]=p;}
            if(!strcmp(scenario,"life-duplicate"))lorder[0]=lorder[1];
            if(!strcmp(scenario,"life-foreign"))lorder[0]=m.seed;
            if(!strcmp(scenario,"life-callback")){held_calls=0;api.held=lifecycle_bad_held;}
            result=fm08_uefa_coefficient_projection_after_lifecycle(&api,&plan,&receipt,&progress);
            CHECK(result==(!strcmp(scenario,"life-legal")?1:0),"lifecycle accepts only exact scalars/history/head + legal previous/equalFloat order");
            CHECK(write_calls==w&&!lsorts,"readonly lifecycle never writes/sorts/rolls history");
            CHECK(fm08_uefa_coefficient_projection_after(&api,&plan,&receipt,&progress)==0,"strict verifier remains strict after native lifecycle mutation");
            printf("PASS %d coefficient lifecycle %s SOURCE_OWNED_NOT_FM\n",checks,scenario);return 0;
        }
    }
    owner_source->phase.status.world_epoch=lepoch;if(!strcmp(scenario,"older-closure"))lnext=2010;load_api();s->abi=2;s->enabled=1;
    if(!strcmp(scenario,"terminal")){
        setup(2,2);fail_at=8;rollback_fail=1;CHECK(run()==-2,"create genuine terminal rollback failure");
        CHECK(fm08_uefa_coefficient_projection_terminal()==1,"terminal status latched");w=write_calls;
        CHECK(fm08_uefa_coefficient_owner_begin_matched_load(&lapi)<0&&write_calls==w&&fm08_uefa_coefficient_projection_terminal(),"matched load cannot erase terminal state");
        printf("PASS %d coefficient lifecycle terminal SOURCE_OWNED_NOT_FM\n",checks);return 0;
    }
    if(!strcmp(scenario,"unattested"))lattest=0;
    result=fm08_uefa_coefficient_owner_begin_matched_load(&lapi);
    if(!strcmp(scenario,"unattested")){CHECK(result<0&&owner_holds==1,"no base boolean substitutes matched phase7 attestation");
        printf("PASS %d coefficient lifecycle unattested SOURCE_OWNED_NOT_FM\n",checks);return 0;}
    CHECK(result==1&&s->abi==2&&!s->active&&!s->phase,"explicit matched load starts ABI2 same-size lifecycle");
    CHECK(fm08_uefa_coefficient_owner_begin_matched_load(&lapi)==2,"exact matched-load retry no reset");
    // Mode1 fresh loaded snapshot: unchanged histories/current bytes; recalculate
    // only cache targets and native previous=current, never append history.
    for(i=0;i<3;++i){clubs[i].before=partial?clubs[i].before:clubs[i].after;clubs[i].after.current_bytes[0]=clubs[i].before.current_bytes[0];
        clubs[i].after.current_bytes[1]=clubs[i].before.current_bytes[1];memcpy(clubs[i].after.recent_milli,clubs[i].before.recent_milli,20);}
    for(i=0;i<53;++i){if(!partial)lrows[i].before=lrows[i].after;
        lrows[i].before.eur_previous_float_bits=*(unsigned int *)(row_at(i)+0x1C);
        memcpy(lrows[i].after.history_float_bits,lrows[i].before.history_float_bits,24);lrows[i].after.eur_previous_float_bits=lrows[i].after.eur_current_float_bits;}
    plan.mode=1;plan.epoch=lepoch;plan.season=owner_source->phase_season;plan.operation_id_low=999;
    request_from_plan(&s->request);s->request.generation=3;s->request.command_serial=1;
    {int j;for(i=0;i<53;++i){int uid=*(int *)(*(byte **)lorder[i]+0x14);
        for(j=0;j<53&&lrows[j].uid!=uid;++j){}CHECK(j<53,"fresh snapshot preserves actual native BEFORE row order");s->request.nations[i]=lrows[j];}}
    s->phase=1;
    CHECK(fm08_uefa_coefficient_owner_process_matched_load(&lapi)==1,"cache20 projection accepts actual partial loaded source without fake finals");
    w=write_calls;s->phase=1;CHECK(fm08_uefa_coefficient_owner_process_matched_load(&lapi)==2&&write_calls==w,"cache20 exact load retry no native replay");
    if(partial){printf("PASS %d coefficient lifecycle partial flags%u SOURCE_OWNED_NOT_FM\n",checks,owner_source->annual_flags);return 0;}
    memcpy(&s->request,saved_q,sizeof *saved_q);s->receipt=saved_r;
    s->phase=1;
    if(!strcmp(scenario,"stale-season")){lnext=2010;lapi.next_rollover_year=lnext;}
    if(!strcmp(scenario,"changed-source"))owner_source->event_sequence++;
    result=fm08_uefa_coefficient_owner_process_matched_load(&lapi);
    if(!strcmp(scenario,"stale-season")||!strcmp(scenario,"changed-source")||!strcmp(scenario,"older-closure")){
        CHECK(result<0&&write_calls==w,"changed loaded season/source refuses before readonly adoption");
        printf("PASS %d coefficient lifecycle %s SOURCE_OWNED_NOT_FM\n",checks,scenario);return 0;}
    CHECK(result==1&&s->receipt.epoch==lepoch&&s->receipt.mode==2&&write_calls==w,"readonly lifecycle closure adoption rebinds epoch only");
    CHECK(!memcmp(saved_q,saved_copy,sizeof *saved_q)&&saved_r.epoch==9&&!memcmp(&s->request,saved_q,sizeof *saved_q),"saved request/receipt immutable, native clone only epoch rebound");
    s->phase=1;CHECK(fm08_uefa_coefficient_owner_process_matched_load(&lapi)==2&&write_calls==w,"readonly adoption exact repeat accepts published operational receipt echo");
    owner_api.projection=api;owner_api.projection.held=lifecycle_held;owner_api.next_rollover_year=lifecycle_next;
    CHECK(fm08_uefa_coefficient_owner_get_retained_lifecycle(2,&owner_api,&echo,sizeof echo)==1&&echo.epoch==lepoch,"explicit lifecycle retained readiness current nextRolloverYear minus one");
    before_echo=echo;lnext++;
    CHECK(fm08_uefa_coefficient_owner_get_retained_lifecycle(2,&owner_api,&echo,sizeof echo)==0&&!memcmp(&echo,&before_echo,sizeof echo),"old closure inactive after next rollover year advances, no phaseyear shortcut");
    CHECK(write_calls==w,"all adoption/readiness paths are native readonly");
    printf("PASS %d coefficient lifecycle load SOURCE_OWNED_NOT_FM\n",checks);return 0;
}
