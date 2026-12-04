#include "RetainedOwnerFixtures.c"
#include "Fm08UefaPrivateInstall.h"
#include "Fm08UefaAnnualBoundary.h"
static int private_case,private_nested,private_reenter;static fm08_uefa_private_projection_api private_api;
static unsigned int private_date=0x07D800B4;
typedef int (__cdecl *owned_compare)(const void *,const void *);
typedef void (__cdecl *owned_qsort)(void *,size_t,size_t,owned_compare);
static owned_qsort original_sort;static owned_compare original_compare;
static int __cdecl original_shadow_sort(void *ctx,void **rows,int count)
{if(ctx!=&db||!rows||count<1||count>64)return 0;original_sort(rows,(size_t)count,4,original_compare);return 1;}
static int original_sort_checks(const char *path)
{
    byte raw[1077],*code;FILE *f=fopen(path,"rb");byte rows[53][0x2C]={{0}},before_rows[53][0x2C];void *order[53];int i,j;float previous=1000,current;
    CHECK(f!=NULL&&fread(raw,1,sizeof raw,f)==sizeof raw,"read original bounded qsort/helper/comparator");fclose(f);
    code=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);CHECK(code!=NULL,"owned copied original code allocation");
    memcpy(code,raw,sizeof raw);FlushInstructionCache(GetCurrentProcess(),code,sizeof raw);
    original_sort=(owned_qsort)(code+0x70);original_compare=(owned_compare)(code+0x400);
    for(i=0;i<53;++i){unsigned int value=bits((float)(i%9)+0.125f);memcpy(rows[i]+0x10,&value,4);order[i]=rows[i];}
    memcpy(before_rows,rows,sizeof rows);original_sort(order,53,4,original_compare);
    CHECK(!memcmp(before_rows,rows,sizeof rows),"original native sort never mutates shadow rows");
    for(i=0;i<53;++i){memcpy(&current,(byte *)order[i]+0x10,4);CHECK(current<=previous,"original qsort native comparator descending including ties");previous=current;
        for(j=0;j<i;++j)CHECK(order[j]!=order[i],"original qsort exact pointer permutation");}
    CHECK(original_compare(&order[0],&order[1])==0,"native equal coefficient has no invented UID tie key");return 0;
}
static int __cdecl private_binding(void *c){return c==&db&&private_case!=1;}
static int __cdecl private_thread(void *c){return c==&db&&private_case!=2;}
static int __cdecl private_ready(void *c){return c==&db&&private_case!=3;}
static int __cdecl private_loading(void *c){return c!=&db||private_case==4;}
static unsigned int __cdecl private_get_date(void *c){return c==&db?private_date:0;}
static int __cdecl private_write(void *ctx,void *dst,const void *src,unsigned int bytes,int rb)
{
    int r=write_hook(ctx,dst,src,bytes,rb);
    if(!rb&&private_case==9)++private_date;
    if(!rb&&private_reenter){private_reenter=0;private_nested=fm08_uefa_private_projection_with_api(owner_source,1,&private_api);}
    return r;
}
static int seed_checks(void)
{
    byte list[12]={0},wrappers[2][0x30]={{0}},states[2][0x64]={{0}},seeds[2][0x64]={{0}};
    const void *items[2]={wrappers[0],wrappers[1]};void *vt[12]={0};
    vt[11]=(void *)raw_byte_getter;P(list,0,vt);P(list,4,items);list[8]=1;
    I(seeds[0],0,0x0160E5E4);I(seeds[0],0x54,0x0160E568);*(short *)(seeds[0]+0x5C)=53;
    wrappers[0][0x2D]=5;P(wrappers[0],0x28,states[0]);P(states[0],0x60,seeds[0]);
    CHECK(fm08_uefa_private_existing_eur_seed(list)==seeds[0],"unique existing seed from inline byte list");
    list[8]=2;memcpy(wrappers[1],wrappers[0],sizeof wrappers[0]);
    CHECK(!fm08_uefa_private_existing_eur_seed(list),"duplicate/ambiguous seed refused");list[8]=1;
    wrappers[0][0x2D]=4;CHECK(!fm08_uefa_private_existing_eur_seed(list),"foreign wrapper kind ignored no lazy creation");wrappers[0][0x2D]=5;
    *(short *)(seeds[0]+0x5C)=52;CHECK(!fm08_uefa_private_existing_eur_seed(list),"canonical53 association rows required");*(short *)(seeds[0]+0x5C)=53;
    list[8]=0xFF;CHECK(!fm08_uefa_private_existing_eur_seed(list),"signed negative byte count refused no invented capacity");list[8]=1;
    vt[11]=list;CHECK(!fm08_uefa_private_existing_eur_seed(list),"wrong byte getter refused");
    return 0;
}
int main(int argc,char **argv)
{
    fm08_uefa_annual_boundary_state *s=&fm08_uefa_annual_boundary_control;int result,w;
    if(argc<3)return 2;private_case=atoi(argv[2]);CHECK(!seed_checks(),"bounded existing seed reader guards");
    if(private_case==12){CHECK(argc==4,"original sort proof path");CHECK(!original_sort_checks(argv[3]),"actual copied original qsort proof");}
    CHECK(owner_setup(argv[1],2),"actual C32 source and owned native coefficient model");
    fm08_uefa_coefficient_owner_control.enabled=1;memset(s,0,sizeof *s);s->abi=2;s->bytes=sizeof *s;
    s->enabled=s->active=s->phase=1;s->generation=1;s->decision=6;s->epoch=9;s->events=owner_source->event_sequence;
    s->source_year=2008;s->target_year=2009;s->world_token=71;s->date=private_date;s->receiver_uid=1301394;
    memcpy(&s->captured,owner_source,sizeof *owner_source);
    memset(&private_api,0,sizeof private_api);private_api.abi=1;private_api.context=&db;
    private_api.binding_valid=private_binding;private_api.on_game_thread=private_thread;private_api.selected_ready=private_ready;
    private_api.loading=private_loading;private_api.token=owner_current_token;private_api.date=private_get_date;
    private_api.export_full=owner_export;private_api.canonical_seed=owner_canonical;private_api.native=api;private_api.native.write=private_write;
    private_api.log=owner_log;private_api.hold=owner_hold;
    if(private_case==12){int j;private_api.native.sort_shadow=original_shadow_sort;for(j=0;j<3;++j)expected.seed_rows[j]=m.rows[2-j];}
    if(private_case==5)s->decision=5;if(private_case==6)++s->generation;
    if(private_case==7)++s->captured.event_sequence;if(private_case==8)++owner_token;
    if(private_case==10)private_reenter=1;
    result=fm08_uefa_private_projection_with_api(owner_source,1,&private_api);
    if(!private_case||private_case==10||private_case==12){
        CHECK(result==1&&!memcmp(&m,&expected,sizeof m),"actual Owner/Projection through production wrapper gate");
        CHECK(s->decision==6&&s->active==1&&s->phase==1&&!s->result&&s->events==owner_source->event_sequence,"wrapper leaves annual command and Full watermark untouched");
        w=write_calls;CHECK(fm08_uefa_private_projection_with_api(owner_source,1,&private_api)==2&&write_calls==w,"production wrapper exact cached retry no writes");
        if(private_case==10)CHECK(private_nested==-1,"recursive projection wrapper excluded");
    }else{
        CHECK(result<0,"invalid production context refuses");
        if(private_case!=9)CHECK(!write_calls,"binding thread mode load source and command preflight before writes");
        else CHECK(owner_holds==1&&!memcmp(&m,&saved,sizeof m),"date changes during projection rollback native and hold");
    }
    printf("PASS %d private projection case%d SOURCE_OWNED_NOT_FM\n",checks,private_case);return 0;
}
