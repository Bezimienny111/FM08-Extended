// Isolated owned-x86 replay. Does not open, call or modify an FM process.
#include "RetainedOwnerFixtures.c"
typedef int (__cdecl *equal_fn)(const fm08_uefa_runtime_full_snapshot *,const fm08_uefa_runtime_full_snapshot *);
static fm08_uefa_runtime_status observed;
static int export_change;
static int __cdecl loaded_export(void *ctx,fm08_uefa_runtime_full_snapshot *out,unsigned int n)
{
    if(!owner_export(ctx,out,n))return 0;
    out->phase.status=observed;out->phase.status.world_epoch=owner_source->phase.status.world_epoch;
    if(export_change==1)out->annual.revision++;
    if(export_change==2)out->phase.status.completed_stages[0]^=1;
    if(export_change==3)out->phase.status.world_epoch++;
    if(export_change==4)out->event_sequence++;
    return 1;
}
static int __cdecl loaded_attest(void *ctx,const fm08_uefa_coefficient_load_api *a)
{return ctx==&db&&a->source==owner_source&&a->epoch==owner_source->phase.status.world_epoch;}
static int diagnostic_byte(size_t i)
{
    static const unsigned int fields[]={1,3,4,5,6,7,8,9,10,15,16};unsigned int j;
    const size_t at=offsetof(fm08_uefa_runtime_full_snapshot,phase)+offsetof(fm08_uefa_runtime_snapshot,status);
    for(j=0;j<sizeof fields/sizeof fields[0];++j)if(i>=at+fields[j]*4&&i<at+(fields[j]+1)*4)return 1;
    return 0;
}
int main(int argc,char **argv)
{
    HMODULE module;equal_fn equal;FILE *f;size_t i;int r,full_bytes=sizeof(fm08_uefa_runtime_full_snapshot),status_bytes=sizeof observed;unsigned char *p;
    fm08_uefa_runtime_full_snapshot *frame,*current,*before;fm08_uefa_coefficient_load_api a;
    if(argc!=5||(module=LoadLibraryA(argv[1]))==NULL)return 2;
    equal=(equal_fn)GetProcAddress(module,"fm08_uefa_runtime_loaded_state_equal");CHECK(equal!=NULL,"actual DLL equality export");
    frame=malloc(sizeof *frame);current=malloc(sizeof *current);before=malloc(sizeof *before);
    CHECK(frame&&current&&before,"detached owned frames");
    f=fopen(argv[2],"rb");CHECK(f!=NULL,"captured Full input");CHECK(fread(frame,1,sizeof *frame,f)==sizeof *frame,"exact Full bytes");fclose(f);
    f=fopen(argv[3],"rb");CHECK(f!=NULL,"captured runtime status");CHECK(fread(&observed,1,sizeof observed,f)==sizeof observed,"exact runtime status");fclose(f);
    memcpy(before,frame,sizeof *frame);memcpy(current,frame,sizeof *frame);current->phase.status=observed;
    CHECK(full_bytes==64372&&status_bytes==76,"unchanged wire layouts");
    CHECK(memcmp(frame,current,sizeof *frame)!=0,"actual diagnostic reset differs from saved frame");
    CHECK(equal(frame,current)&&equal(current,frame),"actual observed status accepted symmetrically");
    CHECK(!equal(NULL,frame)&&!equal(frame,NULL),"null rejected");
    memcpy(current,frame,sizeof *frame);p=(unsigned char *)current;
    for(i=0;i<sizeof *current;++i){p[i]^=1;r=equal(frame,current);p[i]^=1;
        CHECK((r!=0)==diagnostic_byte(i),"only explicit diagnostic bytes exempt; all other bytes exact");}
    CHECK(!memcmp(frame,before,sizeof *frame),"saved frame remains byte-identical");
    CHECK(owner_setup(argv[2],2),"existing owned native geometry with captured Full");
    memset(&a,0,sizeof a);a.abi=1;a.load_generation=3;a.epoch=9;a.owner_token=71;a.date=131530945;a.next_rollover_year=2008;
    a.source=owner_source;a.context=&db;a.projection=api;a.canonical_seed=owner_canonical;a.export_full=loaded_export;
    a.attest=loaded_attest;a.log=owner_log;a.hold=owner_hold;
    fm08_uefa_coefficient_owner_control.abi=2;fm08_uefa_coefficient_owner_control.enabled=1;
    export_change=atoi(argv[4]);
    r=fm08_uefa_coefficient_owner_begin_matched_load(&a);
    if(export_change)CHECK(r<0&&owner_holds==1&&!write_calls,"changed sporting state or epoch refused before writes");
    else{CHECK(r==1&&!owner_holds&&!write_calls,"actual owner begin accepts reset diagnostics without native writes");
        CHECK(fm08_uefa_coefficient_owner_begin_matched_load(&a)==2&&!write_calls,"matched repeat remains idempotent");}
    printf("PASS %d loaded equality and owner case%d OWNED_X86_NOT_FM\n",checks,export_change);return 0;
}
