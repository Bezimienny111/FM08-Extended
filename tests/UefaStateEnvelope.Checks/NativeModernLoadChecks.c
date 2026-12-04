#include "Fm08UefaPrivateLoad.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#ifdef FM08_PRIVATE_AI_OBSERVATION
#include "../../native/AiDecisionDiagnostics/DecisionInstall.h"
#endif

// Protocol test with explicit MOCK Runtime/owner. FinancialWorld2's real
// restoration/receipt logic is checked separately; this is not an FM loader.
static fm08_uefa_runtime_status runtime;
static fm08_uefa_world4_snapshot *fixture;
static unsigned int raw_events;
static int checks,prepared,finished,restore_calls,retained,coefficient_polls,classic,bad_header;
static int publication_watch,publication_seen,publication_bad;
static unsigned int publication_generation;
DWORD WINAPI fm08_owned_begin_thread(void)
{
    const fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;
    if(publication_watch){
        ++publication_seen;
        if(s->phase!=0||s->active!=1||s->generation!=publication_generation)++publication_bad;
    }
    return 77;
}
#define NEED(x) do{if(!(x)){fprintf(stderr,"check failed line%d result%d phase%ld\n",__LINE__,fm08_uefa_private_modern_load_control.result,fm08_uefa_private_modern_load_control.phase);return 1;}++checks;}while(0)
void __cdecl fm08_uefa_runtime_read_status(fm08_uefa_runtime_status *out){*out=runtime;}
int __cdecl fm08_uefa_runtime_begin_world(void *db,unsigned int epoch)
{if(!db||epoch!=runtime.world_epoch+1)return 0;runtime.world_epoch=epoch;runtime.world_mode=classic?1:2;prepared=finished=0;return 1;}
int __cdecl fm08_uefa_runtime_finish_load(unsigned int epoch,unsigned int events)
{if(epoch!=runtime.world_epoch||(!classic&&(!prepared||events!=raw_events)))return 0;finished++;return 1;}
static int prepare(const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch)
{if(bytes!=sizeof *p||epoch!=runtime.world_epoch||p->phase.status.world_epoch!=epoch)return 0;prepared=1;raw_events=p->event_sequence;return 1;}
int __cdecl fm08_uefa_runtime_prepare_restore_full(const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch,uefa_qualifying_draw_callback draw,void *context)
{(void)draw;(void)context;return prepare(p,bytes,epoch);}
int __cdecl fm08_uefa_runtime_prepare_restore_seeded(const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch,const fm08_uefa_qualifier_metadata *m,compdraw_rnd_t random,void *ctx,complg_log_t log)
{(void)m;(void)random;(void)ctx;(void)log;return prepare(p,bytes,epoch);}
int __cdecl fm08_uefa_runtime_prepare_restore_initial(const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch,const fm08_uefa_qualifier_metadata *m,compdraw_rnd_t random,void *ctx,complg_log_t log)
{(void)m;(void)random;(void)ctx;(void)log;return prepare(p,bytes,epoch);}
static unsigned int __cdecl token(void){return 338370;}
static unsigned int __cdecl date(void){return 0x07D800FA;}
static int __cdecl coefficient(unsigned int action)
{if(action==0){coefficient_polls++;return 0;}return coefficient_polls>=3?1:0;}
static void __cdecl yield(void)
{
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;
    if(s->phase==1)s->begin_decision=1;
    else if(s->phase==3){
        if(classic)s->prestate_decision=2;
        else{memcpy(&s->restore,fixture,sizeof *fixture);s->restore.epoch=s->epoch;s->restore.full.phase.status.world_epoch=s->epoch;
            if(bad_header)s->restore.flags=1;s->prestate_decision=1;}
    }else if(s->phase==5)s->finish_decision=1;
    else if(s->phase==6)s->finish_decision=2;
    else if(s->phase==7&&coefficient_polls>=3)s->finish_decision=2;
}
static int __cdecl owner_begin(void *ctx,unsigned int epoch)
{(void)ctx;return epoch==runtime.world_epoch+1;}
static int __cdecl owner_restore(void *ctx,const fm08_uefa_world4_snapshot *p,unsigned int bytes,unsigned int epoch)
{
    fm08_uefa_runtime_full_snapshot *raw;int result;(void)ctx;
    if(bytes!=sizeof *p||!fm08_uefa_world4_validate(p,epoch))return 0;restore_calls++;
    raw=malloc(sizeof *raw);if(!raw)return 0;memcpy(raw,&p->full,sizeof *raw);
    raw->retired_events-=p->finance_event_count;raw->event_sequence-=p->finance_event_count;
    result=fm08_uefa_private_modern_prepare_raw(raw,sizeof *raw,epoch,(raw->annual_flags&4u)!=0);free(raw);
    if(!result)return 0;
    return fm08_uefa_private_modern_finish_raw(epoch,raw_events); // must defer, return0.
}
static int __cdecl owner_finish(void *ctx,unsigned int epoch)
{(void)ctx;return fm08_uefa_private_modern_finish_raw(epoch,raw_events);}
static int __cdecl owner_retain(void *ctx,const fm08_uefa_world4_snapshot *p,unsigned int bytes,unsigned int epoch,unsigned int whole)
{
    (void)ctx;
    if(bytes!=sizeof *p||!fm08_uefa_world4_validate(p,epoch)||p->whole_event_sequence!=whole
       ||!finished||coefficient_polls<3||memcmp(&p->finance,&fixture->finance,sizeof p->finance))return 0;
    retained++;return 1;
}
int main(int argc,char **argv)
{
    fm08_uefa_private_load_api api;fm08_uefa_private_modern_load_owner owner={NULL,owner_begin,owner_restore,owner_finish,owner_retain};
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;FILE *file;unsigned int first_epoch;
    NEED(argc==3);file=fopen(argv[2],"rb");if(file){fclose(file);NEED(0);}
    fixture=malloc(sizeof *fixture);NEED(fixture!=NULL);file=fopen(argv[1],"rb");NEED(file!=NULL);
    NEED(fread(fixture,1,sizeof *fixture,file)==sizeof *fixture&&fgetc(file)==EOF);NEED(fclose(file)==0);
    NEED(fm08_uefa_world4_validate(fixture,fixture->epoch));runtime=fixture->full.phase.status;runtime.configured=1;
    memset(&api,0,sizeof api);api.database=(void *)1;api.token=token;api.date=date;api.yield=yield;api.coefficient_load=coefficient;
    NEED(fm08_uefa_modern_load_begin_with_api(1,NULL,NULL)==1);NEED(fm08_uefa_modern_load_end_with_api(NULL)==1);
#ifdef FM08_PRIVATE_AI_OBSERVATION
    fm08_ai_control.installed=1; /* OWNED integration seam, no installer call. */
#endif
    first_epoch=runtime.world_epoch+1;
    publication_generation=s->generation+1;publication_watch=1;
    NEED(fm08_uefa_modern_load_begin_with_api(0,&api,&owner)==1&&s->phase==2&&s->epoch==first_epoch);
    publication_watch=0;NEED(publication_seen==1&&!publication_bad);
#ifdef FM08_PRIVATE_AI_OBSERVATION
    NEED(fm08_ai_control.gate==0&&fm08_ai_control.phase==1&&fm08_ai_control.generation==s->generation);
#endif
    NEED(fm08_uefa_modern_load_open_with_api(L"ignored.txt",L"rb",(void *)1,&api)==1&&s->phase==2);
    NEED(fm08_uefa_modern_load_open_with_api(L"OWNED_MODERN.fm",L"rb",(void *)1,&api)==1&&s->phase==4);
    NEED(restore_calls==1&&prepared&&!finished&&s->has_companion==1);
    NEED(fm08_uefa_modern_load_open_with_api(L"OWNED_MODERN.fm",L"rb",(void *)1,&api)==1&&restore_calls==1);
    NEED(fm08_uefa_modern_load_end_with_api(&api)==1);
    NEED(s->phase==7&&!s->active&&finished==1&&retained==1&&coefficient_polls==3);
#ifdef FM08_PRIVATE_AI_OBSERVATION
    NEED(fm08_ai_control.gate==1&&fm08_ai_control.phase==2&&fm08_ai_control.world_token==338370);
    NEED(fm08_ai_events.enabled==1&&fm08_ai_events.generation==s->generation);
#endif
    NEED(s->expected_events==fixture->whole_event_sequence&&raw_events+fixture->finance_event_count==s->expected_events);
    NEED(!memcmp(&s->restore.finance,&fixture->finance,sizeof fixture->finance));
    file=fopen(argv[2],"wb");NEED(file!=NULL);NEED(fwrite(&s->restore,1,sizeof s->restore,file)==sizeof s->restore);NEED(fclose(file)==0);
    classic=1;publication_generation=s->generation+1;publication_watch=1;
    NEED(fm08_uefa_modern_load_begin_with_api(0,&api,&owner)==1);
    publication_watch=0;NEED(publication_seen==2&&!publication_bad);
    NEED(fm08_uefa_modern_load_open_with_api(L"OWNED_CLASSIC.fm",L"rb",(void *)1,&api)==1&&!s->has_companion);
    NEED(fm08_uefa_modern_load_end_with_api(&api)==1&&s->phase==6&&!s->active&&retained==1);
#ifdef FM08_PRIVATE_AI_OBSERVATION
    NEED(fm08_ai_control.gate==0&&fm08_ai_events.enabled==0);
#endif
    classic=0;bad_header=1;publication_generation=s->generation+1;publication_watch=1;
    NEED(fm08_uefa_modern_load_begin_with_api(0,&api,&owner)==1);
    publication_watch=0;NEED(publication_seen==3&&!publication_bad);
    NEED(fm08_uefa_modern_load_open_with_api(L"INVALID.fm",L"rb",(void *)1,&api)==-214&&s->phase==-214&&s->active);
    NEED(restore_calls==1&&!finished); // invalid header never invokes owner restoration/release.
#ifdef FM08_PRIVATE_AI_OBSERVATION
    NEED(fm08_ai_control.gate==0&&fm08_ai_control.phase==0&&fm08_ai_events.enabled==0);
#endif
    printf("{\"Status\":\"PASS_OWNED_X86_MODERN_LOAD_PROTOCOL_MOCK_RUNTIME_OWNER_NOT_FM\",\"Checks\":%d,\"RetainedFinancialEvents\":%u,\"Bytes\":%u}\n",checks,fixture->finance_event_count,(unsigned int)sizeof *s);
    free(fixture);return 0;
}
