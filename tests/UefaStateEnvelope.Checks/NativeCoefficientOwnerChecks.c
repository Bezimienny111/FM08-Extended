// Reuse the independently tested OWNED native geometry and pure lookup/write
// fixtures. The renamed projector suite is not run by this executable.
#define main projection_original_checks_main
#include "NativeCoefficientProjectionChecks.c"
#undef main
#include "Fm08UefaCoefficientOwner.h"
static fm08_uefa_runtime_full_snapshot *owner_source;
static fm08_uefa_coefficient_owner_api owner_api;
static unsigned int owner_token=71;static int owner_held=1,owner_logs,owner_holds,owner_changed,owner_mutate,owner_reenter;
static const void *owner_seed;
static int __cdecl owner_export(void *ctx,fm08_uefa_runtime_full_snapshot *out,unsigned int n)
{if(ctx!=&db||n!=sizeof *out)return 0;memcpy(out,owner_source,n);return 1;}
static const void *__cdecl owner_canonical(void *ctx){return ctx==&db?owner_seed:NULL;}
static unsigned int __cdecl owner_current_token(void *ctx){return ctx==&db?owner_token:0;}
static int __cdecl owner_is_held(void *ctx,const fm08_uefa_runtime_full_snapshot *s,unsigned int gen,unsigned int serial)
{return ctx==&db&&owner_held&&gen&&serial&&!memcmp(s,owner_source,sizeof *s);}
static void __cdecl owner_log(void *ctx,int r,int d){(void)ctx;(void)r;(void)d;++owner_logs;}
static void __cdecl owner_hold(void *ctx,int r,int d){(void)ctx;(void)r;(void)d;++owner_holds;}
static int __cdecl owner_write(void *ctx,void *dst,const void *src,unsigned int n,int rb)
{
    int r=write_hook(ctx,dst,src,n,rb);
    if(!rb&&owner_changed)fm08_uefa_coefficient_owner_control.request.clubs[0].after.cache_native_int++;
    if(!rb&&owner_mutate)owner_source->event_sequence++;
    if(!rb&&owner_reenter){owner_reenter=0;nested_result=fm08_uefa_coefficient_owner_process(owner_source,1,&owner_api);}
    return r;
}
static void prepare_owner(int mode,unsigned int gen,unsigned int serial,unsigned int operation)
{
    fm08_uefa_coefficient_owner_request *q=&fm08_uefa_coefficient_owner_control.request;
    memset(q,0,sizeof *q);q->abi=1;q->bytes=sizeof *q;q->mode=(unsigned int)mode;q->season=2008;q->epoch=9;q->owner_token=71;
    q->operation_id_low=operation;q->generation=gen;q->command_serial=serial;q->club_count=3;q->nation_count=3;
    memcpy(q->clubs,clubs,sizeof clubs);memcpy(q->nations,nations,sizeof nations);
}
static int owner_setup(const char *full,int mode)
{
    FILE *f=fopen(full,"rb");if(!f)return 0;owner_source=malloc(sizeof *owner_source);if(!owner_source){fclose(f);return 0;}
    if(fread(owner_source,1,sizeof *owner_source,f)!=sizeof *owner_source){fclose(f);return 0;}fclose(f);
    // Retained actual C32 sporting fixture is explicitly OWNED-rebased epoch9
    // to the native coefficient model's trusted held identity. No FM data read.
    owner_source->phase.status.world_epoch=9;
    if(mode==1){memset(&owner_source->annual,0,sizeof owner_source->annual);memset(&owner_source->proposal,0,sizeof owner_source->proposal);
        memset(owner_source->plans,0,sizeof owner_source->plans);memset(owner_source->phase.cards,0,sizeof owner_source->phase.cards);
        memset(owner_source->phase.knockout,0,sizeof owner_source->phase.knockout);owner_source->annual_flags=4;
        owner_source->event_sequence=owner_source->retired_events=owner_source->phase.status.event_sequence=0;
        memset(owner_source->phase.status.completed_stages,0,sizeof owner_source->phase.status.completed_stages);}
    setup(mode,2);owner_seed=m.seed;memset(&owner_api,0,sizeof owner_api);owner_api.abi=1;owner_api.context=&db;owner_api.projection=api;
    owner_api.projection.write=owner_write;owner_api.canonical_seed=owner_canonical;owner_api.token=owner_current_token;
    owner_api.export_full=owner_export;owner_api.held=owner_is_held;owner_api.log=owner_log;owner_api.hold=owner_hold;
    prepare_owner(mode,1,1,1759);return 1;
}
int main(int argc,char **argv)
{
    fm08_uefa_coefficient_owner_state *s=&fm08_uefa_coefficient_owner_control;
    fm08_uefa_projection_receipt out,before;int r,w,mode=2,request_bytes=sizeof s->request,control_bytes=sizeof *s;const char *scenario;
    if(argc!=3)return 2;scenario=argv[2];if(!strcmp(scenario,"initial")||!strcmp(scenario,"both-modes"))mode=1;
    CHECK(request_bytes==692528&&control_bytes==692632,"fixed pointer-free request/control sizes");
    CHECK(s->enabled==0&&!s->active&&!s->phase,"default disabled DATA");
    CHECK(owner_setup(argv[1],mode),"actual C32 source fixture and owned native model");
    CHECK(fm08_uefa_coefficient_owner_process(owner_source,1,&owner_api)==0&&!write_calls,"disabled no mutation");s->enabled=1;
    if(!strcmp(scenario,"bad-tail"))s->request.clubs[3].team_uid=7;
    if(!strcmp(scenario,"bad-count"))s->request.club_count=8193;
    if(!strcmp(scenario,"bad-epoch"))s->request.epoch=10;
    if(!strcmp(scenario,"bad-token"))owner_token=72;
    if(!strcmp(scenario,"bad-seed"))owner_seed=m.clubs;
    if(!strcmp(scenario,"not-held"))owner_held=0;
    if(!strcmp(scenario,"bad-target"))s->request.clubs[2].after.cache_float_bits=0x7FC00000;
    if(!strcmp(scenario,"rollback"))fail_at=8;
    if(!strcmp(scenario,"source-change"))owner_mutate=1;
    if(!strcmp(scenario,"request-change"))owner_changed=1;
    if(!strcmp(scenario,"reenter"))owner_reenter=1;
    r=fm08_uefa_coefficient_owner_process(owner_source,1,&owner_api);
    if(!strncmp(scenario,"bad-",4)||!strcmp(scenario,"not-held")||!strcmp(scenario,"rollback")
        ||!strcmp(scenario,"source-change")||!strcmp(scenario,"request-change")){
        CHECK(r<0&&s->active==1&&s->phase==-1&&s->result==r&&owner_logs==1&&owner_holds==1,"fault sticky refusal and explicit hold");
        w=write_calls;CHECK(fm08_uefa_coefficient_owner_process(owner_source,1,&owner_api)==r&&write_calls==w,"sticky no reset/retry mutation");
        memset(&out,0xA5,sizeof out);before=out;
        CHECK(fm08_uefa_coefficient_owner_get_retained(2,&owner_api,&out,sizeof out)==-1&&!memcmp(&out,&before,sizeof out),"no failed receipt exposure");
        if(!strcmp(scenario,"rollback"))CHECK(!memcmp(&m,&saved,sizeof m),"exact native rollback before terminal owner hold");
        if(!strcmp(scenario,"bad-tail")||!strcmp(scenario,"bad-count")||!strcmp(scenario,"bad-epoch")
            ||!strcmp(scenario,"bad-token")||!strcmp(scenario,"bad-seed")||!strcmp(scenario,"not-held")||!strcmp(scenario,"bad-target"))
            CHECK(!write_calls,"preflight faults before native writes");
    }else{
        CHECK(r==1&&!s->active&&s->phase==2&&s->result==1&&!owner_holds,"native projection committed only full afterreadback");
        CHECK(!memcmp(&m,&expected,sizeof m),"actual projector exact whole native AFTER");
        if(!strcmp(scenario,"reenter"))CHECK(nested_result==-8,"recursive owner refused without partial second command");
        w=write_calls;CHECK(fm08_uefa_coefficient_owner_process(owner_source,1,&owner_api)==2&&write_calls==w,"exact request cached no native write/reapply");
        CHECK(fm08_uefa_coefficient_owner_get_retained((unsigned int)mode,&owner_api,&out,sizeof out)==1&&out.operation_id_low==1759,"readonly retained actual receipt");
        owner_source->event_sequence+=9;owner_source->phase.status.event_sequence+=9;
        CHECK(fm08_uefa_coefficient_owner_get_retained((unsigned int)mode,&owner_api,&out,sizeof out)==1&&write_calls==w,"receipt permits sporting whole progress without reapply");
        if(!strcmp(scenario,"changed-retry")){
            owner_source->event_sequence-=9;owner_source->phase.status.event_sequence-=9;s->request.clubs[0].after.cache_native_int++;
            CHECK(fm08_uefa_coefficient_owner_process(owner_source,1,&owner_api)==-5&&write_calls==w&&owner_holds==1,"same serial changed bytes sticky refuses");
        }else if(!strcmp(scenario,"world-change")){
            owner_token=72;s->request.owner_token=72;s->request.command_serial=2;s->request.operation_id_low=1760;
            CHECK(fm08_uefa_coefficient_owner_process(owner_source,1,&owner_api)==-4&&write_calls==w,"no implicit new world adoption");
        }else if(!strcmp(scenario,"after-change")){
            m.blocks[0][0]^=1;memset(&out,0xA5,sizeof out);before=out;
            CHECK(fm08_uefa_coefficient_owner_get_retained((unsigned int)mode,&owner_api,&out,sizeof out)==0&&!memcmp(&out,&before,sizeof out)&&write_calls==w,"readonly wrong AFTER never repairs or emits receipt");
        }else if(!strcmp(scenario,"closed-refresh")){
            // Explicit initial/cache projection at a held closed annual point.
            // Same targets prove both caches survive; no source/event invention.
            int j;owner_source->event_sequence-=9;owner_source->phase.status.event_sequence-=9;
            for(j=0;j<3;++j){clubs[j].before=clubs[j].after;nations[j].before=nations[j].after;}
            prepare_owner(1,1,2,1760);
            CHECK(fm08_uefa_coefficient_owner_process(owner_source,1,&owner_api)==1&&write_calls==w,"explicit newer same-year cache refresh leaves closed targets exact");
            CHECK(fm08_uefa_coefficient_owner_get_retained(1,&owner_api,&out,sizeof out)==1&&out.operation_id_low==1760,"separate mode1 refreshed receipt retained");
            CHECK(fm08_uefa_coefficient_owner_get_retained(2,&owner_api,&out,sizeof out)==1&&out.operation_id_low==1759,"new mode1 does not evict last closed receipt");
        }else if(!strcmp(scenario,"backward-serial")){
            s->request.command_serial=1;s->request.operation_id_low=1760;
            CHECK(fm08_uefa_coefficient_owner_process(owner_source,1,&owner_api)<0&&write_calls==w&&owner_holds==1,"nonincreasing serial refused before project");
        }else if(!strcmp(scenario,"same-operation")){
            s->request.command_serial=2;
            CHECK(fm08_uefa_coefficient_owner_process(owner_source,1,&owner_api)==-5&&write_calls==w,"changed command cannot reuse retained operation identity");
        }else if(!strcmp(scenario,"phase-year-change")){
            owner_source->phase_season++;
            CHECK(fm08_uefa_coefficient_owner_get_retained((unsigned int)mode,&owner_api,&out,sizeof out)==0&&write_calls==w,"readonly receipt phase season cannot drift");
        }else if(!strcmp(scenario,"canonical-change")){
            owner_seed=m.clubs;
            CHECK(fm08_uefa_coefficient_owner_get_retained((unsigned int)mode,&owner_api,&out,sizeof out)==0&&write_calls==w,"readonly receipt canonical seed cannot drift");
        }else if(!strcmp(scenario,"both-modes")){
            // Same annual generation, explicit serial2: new closure operation.
            // setup changes only the OWNED model and existing source fixture.
            setup(2,2);owner_api.projection=api;owner_api.projection.write=owner_write;
            {FILE *f=fopen(argv[1],"rb");CHECK(f!=NULL,"reload owned fixture");CHECK(fread(owner_source,1,sizeof *owner_source,f)==sizeof *owner_source,"load closed actual sporting image");fclose(f);}
            owner_source->phase.status.world_epoch=9;prepare_owner(2,1,2,1760);
            CHECK(fm08_uefa_coefficient_owner_process(owner_source,1,&owner_api)==1,"same annual generation distinct explicit command allowed");
            CHECK(fm08_uefa_coefficient_owner_get_retained(2,&owner_api,&out,sizeof out)==1&&out.mode==2&&out.operation_id_low==1760,"closed receipt independent of prior initial mode");
            // Cache1 exists but no longer matches current native afterimages.
            CHECK(fm08_uefa_coefficient_owner_get_retained(1,&owner_api,&out,sizeof out)==0,"old cache cannot mask later closure changes");
        }
    }
    printf("PASS %d native coefficient owner %s SOURCE_OWNED_NOT_FM\n",checks,scenario);return 0;
}
