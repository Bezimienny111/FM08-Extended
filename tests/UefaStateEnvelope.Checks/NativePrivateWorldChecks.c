#include "Fm08UefaPrivateTransport.h"
#include "Fm08UefaPrivateLoad.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
static fm08_uefa_world_snapshot *frame,*saved;
static fm08_uefa_runtime_full_snapshot sport;
static fm08_uefa_runtime_status runtime;
static int checks,ready_value=1,mutation,calendar_calls,export_calls,finish_calls,prepare_calls;
static unsigned int finish_watermark,ack_watermark;
#define CHECK(x,msg) do{++checks;if(!(x)){printf("FAIL %s line%d\n",msg,__LINE__);return 1;}}while(0)
int __cdecl fm08_uefa_runtime_ready(void){return ready_value;}
void __cdecl fm08_uefa_runtime_read_status(fm08_uefa_runtime_status *s){*s=runtime;}
int __cdecl fm08_uefa_runtime_export_full(fm08_uefa_runtime_full_snapshot *p,unsigned int bytes)
{if(bytes!=sizeof *p)return 0;*p=sport;return 1;}
int __cdecl fm08_uefa_runtime_begin_world(void *db,unsigned int epoch){(void)db;runtime.world_epoch=epoch;ready_value=0;return 1;}
int __cdecl fm08_uefa_runtime_enable_initial_qualifying(void){return 1;}
int __cdecl fm08_uefa_runtime_finish_load(unsigned int epoch,unsigned int watermark)
{finish_calls++;finish_watermark=watermark;if(epoch!=runtime.world_epoch||watermark!=sport.event_sequence)return 0;ready_value=1;return 1;}
int __cdecl fm08_uefa_runtime_prepare_restore_full(const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch,uefa_qualifying_draw_callback cb,void *ctx)
{(void)cb;(void)ctx;if(bytes!=sizeof *p||p->phase.status.world_epoch!=epoch)return 0;sport=*p;runtime=p->phase.status;prepare_calls++;return 1;}
int __cdecl fm08_uefa_runtime_prepare_restore_seeded(const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch,const fm08_uefa_qualifier_metadata *m,compdraw_rnd_t random,void *ctx,complg_log_t log)
{(void)m;(void)random;(void)log;return fm08_uefa_runtime_prepare_restore_full(p,bytes,epoch,0,ctx);}
int __cdecl fm08_uefa_runtime_prepare_restore_initial(const fm08_uefa_runtime_full_snapshot *p,unsigned int bytes,unsigned int epoch,const fm08_uefa_qualifier_metadata *m,compdraw_rnd_t random,void *ctx,complg_log_t log)
{return fm08_uefa_runtime_prepare_restore_seeded(p,bytes,epoch,m,random,ctx,log);}
int __cdecl fm08_uefa_runtime_acknowledge_qualifying(const fm08_uefa_qualifying_state *p,unsigned int bytes,unsigned int epoch,unsigned int watermark)
{if(bytes!=sizeof *p||epoch!=runtime.world_epoch)return 0;ack_watermark=watermark;return 1;}
int __cdecl fm08_uefa_game_rng(void *ctx,int bound){(void)ctx;return bound>0?0:-1;}
static int __cdecl world_export(fm08_uefa_world_snapshot *p,unsigned int bytes,unsigned int epoch)
{export_calls++;if(bytes!=sizeof *p||epoch!=frame->epoch)return 0;memcpy(p,frame,sizeof *p);return 1;}
static int __cdecl calendar(const fm08_uefa_runtime_full_snapshot *p,fm08_uefa_calendar_snapshot *out,unsigned int bytes)
{
    int c,d,s,n=0;(void)bytes;calendar_calls++;memset(out,0,sizeof *out);out->abi=1;out->bytes=sizeof *out;out->season=p->phase_season;
    for(c=0;c<3;c++)for(d=0;d<(c==2?6:8);d++)for(s=0;s<36;s++){
        int other=(signed char)((const unsigned char *)&p->plans[c])[20+d*64+s];if(other>0){
            fm08_uefa_calendar_record *r=&out->records[n++];r->competition_uid=c==0?1301394:c==1?1301396:99000001;
            r->season=p->phase_season;r->home_uid=p->phase.slot_uids[c][s];r->away_uid=p->phase.slot_uids[c][other-1];
            r->native_date=((unsigned int)p->phase_season<<16)|(unsigned int)(240+d*7);
        }
    }out->count=n;
    if(mutation==1)frame->finance.years[0].cl_entry[0].amount_base++;
    if(mutation==2)frame->full.phase.status.result_calls++;
    return n==396?1:0;
}
static fm08_uefa_private_world_capture_api capture_api={fm08_uefa_runtime_ready,fm08_uefa_runtime_read_status,world_export,calendar};
static unsigned int __cdecl token(void){return 77;}
static unsigned int __cdecl date(void){return 0x07D800FA;}
static void __cdecl yield(void)
{
    fm08_uefa_private_world_load_state *s=&fm08_uefa_private_world_load_control;
    if(s->phase==1)s->begin_decision=1;
    if(s->phase==3){memcpy(&s->restore,frame,sizeof *frame);s->restore.epoch=s->epoch;
        s->restore.full.phase.status.world_epoch=s->epoch;s->prestate_decision=1;}
    if(s->phase==5)s->finish_decision=1;
    if(s->phase==7||s->phase==6)s->finish_decision=2;
}
static int read_file(const char *p,void *out,size_t bytes)
{FILE *f=fopen(p,"rb");int ok;if(!f)return 0;ok=fread(out,1,bytes,f)==bytes&&fgetc(f)==EOF;fclose(f);return ok;}
static int emit(const char *folder,const char *name,const void *p,size_t bytes)
{char path[2048];FILE *f;if(sprintf_s(path,sizeof path,"%s/%s",folder,name)<0)return 0;f=fopen(path,"wbx");if(!f)return 0;
 if(fwrite(p,1,bytes,f)!=bytes){fclose(f);return 0;}return fclose(f)==0;}
int main(int argc,char **argv)
{
    unsigned int gate[16]={1,1},before_gate[16];fm08_uefa_private_world_transport_state *before;
    fm08_uefa_private_load_api load_api;fm08_uefa_runtime_full_snapshot aggregate;int i;unsigned int raw_watermark;
    volatile unsigned int options_size=sizeof fm08_uefa_private_world_options,capture_size=sizeof fm08_uefa_private_world_capture,load_size=sizeof fm08_uefa_private_world_load_control,old_capture_size=sizeof fm08_uefa_private_transport,old_load_size=sizeof fm08_uefa_private_load_control;
    CHECK(argc==3,"actual complete ownerWorld andoutputFolder");frame=malloc(sizeof *frame);saved=malloc(sizeof *saved);before=malloc(sizeof *before);
    CHECK(frame&&saved&&before&&read_file(argv[1],frame,sizeof *frame),"heapinput actual ownedFinancialWorld packet");
    CHECK(fm08_uefa_world_validate(frame,frame->epoch),"retained complete Worldvalid");memcpy(saved,frame,sizeof *frame);
    runtime=frame->full.phase.status;sport=frame->full;sport.retired_events-=frame->finance_event_count;sport.event_sequence-=frame->finance_event_count;
    CHECK(fm08_uefa_private_world_mode()==0&&!fm08_uefa_private_financial_world_owner(),"defaultOFF null owner/legacyselection");
    CHECK(options_size==32&&capture_size==1072912
        &&load_size==1099848,"exactnewoptions/capture/loadbytecontracts");
    CHECK(old_capture_size==72332&&old_load_size==99276,"oldcapture/loadcapacitiesunchanged");
    CHECK(fm08_uefa_private_world_capture_with_api(gate,&capture_api)==1&&fm08_uefa_private_world_capture.flags==1
        &&fm08_uefa_private_world_capture.abi==4&&fm08_uefa_private_world_capture.serial==1&&export_calls==2
        &&gate[10]==frame->whole_event_sequence&&!memcmp(&fm08_uefa_private_world_capture.snapshot,frame,sizeof *frame),"completeWorld+calendar atomicserial publishes financialcounteronce");
    CHECK(emit(argv[2],"transport-world4.bin",&fm08_uefa_private_world_capture,sizeof fm08_uefa_private_world_capture),"retain actualnativeWorld4capture");
    calendar_calls=0;capture_api.calendar=0;
    CHECK(fm08_uefa_private_world_capture_with_api(gate,&capture_api)==1&&!calendar_calls&&fm08_uefa_private_world_capture.flags==1,"calendarcacheownsitscopy");
    for(i=1;i<=2;i++){
        memcpy(frame,saved,sizeof *frame);frame->epoch++;frame->full.phase.status.world_epoch++;runtime=frame->full.phase.status;
        capture_api.calendar=calendar;mutation=i;memcpy(before,&fm08_uefa_private_world_capture,sizeof *before);memcpy(before_gate,gate,sizeof gate);
        CHECK(!fm08_uefa_private_world_capture_with_api(gate,&capture_api)&&!memcmp(before,&fm08_uefa_private_world_capture,sizeof *before)
            &&!memcmp(before_gate,gate,sizeof gate),"changedfinanceorFullbeforeafter refuses alloutputbytes");
    }
    mutation=0;memcpy(frame,saved,sizeof *frame);runtime=frame->full.phase.status;
    frame->epoch+=2;frame->full.phase.status.world_epoch+=2;runtime=frame->full.phase.status;capture_api.calendar=0;
    CHECK(fm08_uefa_private_world_capture_with_api(gate,&capture_api)==1&&!fm08_uefa_private_world_capture.flags,"absentcalendar stillrequiredWorld4, neverlegacyFull2");
    CHECK(emit(argv[2],"transport-world4-no-calendar.bin",&fm08_uefa_private_world_capture,sizeof fm08_uefa_private_world_capture),"retain no-calendar World4packet");
    memcpy(frame,saved,sizeof *frame);runtime=frame->full.phase.status;
    fm08_uefa_private_world_options.flags=1;runtime.world_epoch=frame->epoch-1;ready_value=1;
    memset(&load_api,0,sizeof load_api);load_api.database=&load_api;load_api.token=token;load_api.date=date;load_api.yield=yield;
    load_api.random=fm08_uefa_game_rng;load_api.log=fm08_uefa_private_log;
    CHECK(fm08_uefa_world_load_begin_with_api(0,&load_api)==1&&fm08_uefa_private_world_load_control.phase==2
        &&fm08_uefa_private_world_options.sealed==1&&!ready_value,"Worldloadbegin createsblockedowner BEFOREruntimebegin");
    CHECK(fm08_uefa_world_load_open_with_api(L"J:\\owned-not-game.fm",L"rb",(void *)1,&load_api)==1
        &&fm08_uefa_private_world_load_control.phase==4&&prepare_calls==1&&!finish_calls&&!ready_value,"allfinance+sportstagedprearchive, finishdeliberatelypending");
    raw_watermark=frame->whole_event_sequence-frame->finance_event_count;
    CHECK(!fm08_uefa_private_world_export_full(&aggregate,sizeof aggregate),"pendingnativearchive cannotexpose ready financialWorld");
    CHECK(fm08_uefa_world_load_end_with_api(&load_api)==1&&fm08_uefa_private_world_load_control.phase==7
        &&!fm08_uefa_private_world_load_control.active&&finish_calls==1&&finish_watermark==raw_watermark&&ready_value,"actualtoken/date ownerACK finishesRAWwatermark exactlyonce");
    CHECK(fm08_uefa_private_world_export_full(&aggregate,sizeof aggregate)&&aggregate.event_sequence==frame->whole_event_sequence
        &&aggregate.retired_events==frame->full.retired_events,"boundaryaggregateexport doesnotdoublefinance");
    CHECK(fm08_uefa_financial_world_can_advance(fm08_uefa_private_financial_world_owner(),runtime.world_epoch),"managedadoptedloadreceipt retains exactrebasedfinancialarchive");
    CHECK(fm08_uefa_private_world_ack_qualifying(&aggregate.annual,sizeof aggregate.annual,runtime.world_epoch,aggregate.event_sequence)
        &&ack_watermark==raw_watermark,"qualifyingACK subtractsexactretainedfinanceonce");
    CHECK(fm08_uefa_financial_world_can_advance(fm08_uefa_private_financial_world_owner(),runtime.world_epoch),"retainedcompletearchive gateallows annualadvance");
    fm08_uefa_private_world_options.flags=3;CHECK(fm08_uefa_private_world_mode()==-1,"sealedoptions cannotchange modewhilegameactive");fm08_uefa_private_world_options.flags=1;
    CHECK(!fm08_uefa_private_load_control.active&&!fm08_uefa_private_load_control.generation,"legacyloadglobaluntouchedbyWorld4");
    printf("PASS %d native World4 transport/load controls OWNED ONLY noFM\n",checks);return 0;
}
