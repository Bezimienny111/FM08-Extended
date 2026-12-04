// Reuse ONLY the existing isolated reader's owned native-layout fixture.
#define main existing_calendar_reader_checks_main
#include "NativeCalendarReaderChecks.c"
#undef main
#include "Fm08UefaPrivateTransport.h"
#include <stddef.h>
#include <limits.h>
static fm08_uefa_runtime_full_snapshot late_source,stable_source;
static fm08_uefa_private_transport_state unchanged;
static int capture_ready=1,capture_mode=2,capture_configured=1,calendar_calls,export_calls,calendar_result=1,mutation;
static unsigned int next_epoch=100;
static int __cdecl capture_is_ready(void){return capture_ready;}
static void __cdecl capture_status(fm08_uefa_runtime_status *status)
{memcpy(status,&source.phase.status,sizeof *status);status->world_mode=capture_mode;status->configured=capture_configured;}
static int __cdecl capture_export(fm08_uefa_runtime_full_snapshot *out,unsigned int bytes)
{
    ++export_calls;if(bytes!=sizeof *out||(mutation==8&&export_calls==2))return 0;
    memcpy(out,&source,sizeof *out);if(mutation==9&&export_calls==2)out->phase.status.entry_calls++;
    return 1;
}
static int __cdecl capture_calendar(const fm08_uefa_runtime_full_snapshot *input,fm08_uefa_calendar_snapshot *out,unsigned int bytes)
{
    int result;++calendar_calls;
    result=calendar_result==1?fm08_uefa_read_phase_calendar(input,&api,out,bytes):calendar_result;
    switch(mutation){
        case 1:source.event_sequence++;break;
        case 2:source.phase.status.world_epoch++;break;
        case 3:source.phase_season++;break;
        case 4:source.plans[0].plan[0]=0;break;
        case 5:source.phase.slot_uids[0][0]++;break;
        case 6:source.phase.cards[0].problem=1;break;
        case 7:capture_ready=0;break;
        case 10:if(result==1)out->bytes--;break;
        case 11:source.phase.phase_seed[0][0].coefficient_milli++;break;
    }
    return result;
}
static fm08_uefa_private_capture_api capture_api={capture_is_ready,capture_status,capture_export,capture_calendar};
static void fresh_capture(void)
{
    reset();source.phase.status.world_epoch=++next_epoch;
    capture_ready=1;capture_mode=2;capture_configured=1;calendar_calls=export_calls=0;calendar_result=1;mutation=0;
    capture_api.calendar=capture_calendar;memcpy(&stable_source,&source,sizeof stable_source);
}
static int write_packet(const char *folder,const char *name)
{
    char path[2048];FILE *file;const fm08_uefa_private_transport_state *t=fm08_uefa_private_transport_address();
    snprintf(path,sizeof path,"%s/%s",folder,name);file=fopen(path,"wb");
    return file&&fwrite(t,t->bytes,1,file)==1&&fclose(file)==0;
}
static int refusal(unsigned int *gate)
{
    unsigned int old_gate[16];memcpy(old_gate,gate,sizeof old_gate);memcpy(&unchanged,&fm08_uefa_private_transport,sizeof unchanged);
    if(fm08_uefa_private_capture_with_api(gate,&capture_api)!=0||memcmp(&unchanged,&fm08_uefa_private_transport,sizeof unchanged)
        ||memcmp(old_gate,gate,sizeof old_gate))return 0;
    ++checks;return 1;
}
int main(int argc,char **argv)
{
    unsigned int gate[16]={1,1},previous_epoch;int i,calls;FILE *file;
    const fm08_uefa_private_transport_state *t=fm08_uefa_private_transport_address();
    volatile unsigned int capacity=sizeof *t;
    if(argc!=4){puts("usage: checks actual-active-C32.bin actual-late-C32.bin output-folder");return 2;}
    file=fopen(argv[1],"rb");CHECK(file&&fread(&original,sizeof original,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0,"read actual active C32 full frame");
    file=fopen(argv[2],"rb");CHECK(file&&fread(&late_source,sizeof late_source,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0,"read actual later completed phase C32 full frame");
    CHECK(capacity==72332&&offsetof(fm08_uefa_private_transport_state,snapshot)==24
        &&offsetof(fm08_uefa_private_transport_state,calendar)==64396&&t->abi==2&&t->bytes==64396,
        "maximum transport capacity72332 preserves default FullABI2 length64396 and header24");
    fresh_capture();move_fixture(0,0,fd[0]+2);
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==3&&t->bytes==72332&&t->serial==1
        &&t->epoch==source.phase.status.world_epoch&&t->watermark==source.event_sequence&&gate[10]==source.event_sequence&&!gate[11]
        &&!memcmp(&t->snapshot,&source,sizeof source)&&calendar_calls==1&&export_calls==2,
        "held native save capture publishes exact Full and complete actual-reader calendar under one serial/header");
    CHECK(t->calendar.abi==1&&t->calendar.bytes==7936&&t->calendar.count==396&&t->calendar.season==2008
        &&(t->calendar.records[0].native_date&65535u)==(unsigned int)fd[0],"bound ABI3 payload retains individual owned postponement date");
    CHECK(write_packet(argv[3],"transport-abi3.bin"),"retain exact72332 ABI3 packet for independent managed reader checks");
    // Cached values own their storage, independent of the exposed transport.
    fm08_uefa_private_transport.calendar.records[0].native_date=0;api.manager=NULL;calendar_result=-1;calls=calendar_calls;
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==3&&calendar_calls==calls
        &&(t->calendar.records[0].native_date&65535u)==(unsigned int)fd[0],"cached calendar has its own copy and skips inaccessible old fixture collections");
    previous_epoch=source.phase.status.world_epoch;memcpy(&source,&late_source,sizeof source);source.phase.status.world_epoch=previous_epoch;
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==3&&calendar_calls==calls
        &&t->watermark==source.event_sequence&&source.phase.cards[0].count>0&&!memcmp(&t->snapshot,&source,sizeof source),
        "same actual plans/slots/world reuse frozen dates while the genuine later C32 phase frame advances events");
    CHECK(write_packet(argv[3],"transport-abi3-late.bin"),"retain actual late-phase Full with the same cached calendar");
    // Every key byte matters; pending replacement may not borrow old dates.
    source.phase.status.world_epoch++;calendar_result=0;
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==2&&t->bytes==64396&&calendar_calls==calls+1,
        "fresh load epoch revokes cache and honestly falls back to FullABI2");
    fresh_capture();history.count=0;
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==2&&t->bytes==64396&&calendar_calls==1,
        "actual reader pending missing native year does not block Full capture or invent a calendar");
    CHECK(write_packet(argv[3],"transport-abi2.bin"),"retain exact64396 fallback packet despite larger struct capacity");
    history.count=1;
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==3&&calendar_calls==2,"pending miss is retried when native fixtures become available");
    calendar_result=0;calls=calendar_calls;source.plans[0].other++;
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==2&&calendar_calls==calls+1,
        "cache compares every exact plan byte, including nonmatrix policy fields");
    source.plans[0].other--;source.phase.slot_uids[0][0]++;
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==2&&calendar_calls==calls+2,"changed exact slot UID cannot reuse cached dates");
    source.phase.slot_uids[0][0]--;source.phase_season++;
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==2&&calendar_calls==calls+3,"changed phase year cannot reuse cached dates");
    fresh_capture();calendar_result=-1;
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==2&&t->bytes==64396&&!t->calendar.abi,"invalid optional native calendar leaves honest FullABI2 and clears appended stale bytes");
    fresh_capture();capture_api.calendar=NULL;
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==2&&!calendar_calls,"optional missing adapter preserves existing FullABI2 capture behavior");
    fresh_capture();source.annual_flags=0;
    CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==2&&!calendar_calls&&export_calls==1,"inactive annual phases do not request a calendar");
    // Deliberate mock mutation verifies that NO stale before/after mixed frame
    // or partially validated calendar can reach the shared serial publication.
    for(i=1;i<=11;++i){
        fresh_capture();mutation=i;gate[10]=0xABCDEF01;gate[11]=0xABCDEF02;
        if(i==10){
            CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==2&&calendar_calls==1,"malformed successful-reader header cannot enter ABI3/cache");
        }else CHECK(refusal(gate),"changed event/epoch/year/plan/slot/cards/readiness/export/diagnostic/seed refuses atomically");
        calls=calendar_calls;memcpy(&source,&stable_source,sizeof source);capture_ready=1;mutation=0;
        CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==1&&t->abi==3&&calendar_calls==calls+1,
            "failed or invalid calendar construction never installs a reusable cache entry");
    }
    fresh_capture();mutation=1;calendar_result=0;
    CHECK(refusal(gate),"even pending calendar cannot publish Full if native state changed during attempted read");
    fresh_capture();mutation=1;calendar_result=-1;
    CHECK(refusal(gate),"even invalid calendar cannot publish Full if native state changed during attempted read");
    fresh_capture();gate[1]=0;CHECK(refusal(gate),"save gate lock is required");gate[1]=1;
    capture_ready=0;CHECK(refusal(gate),"paused native world refuses");capture_ready=1;
    capture_mode=1;memcpy(&unchanged,t,sizeof unchanged);CHECK(fm08_uefa_private_capture_with_api(gate,&capture_api)==2
        &&!memcmp(&unchanged,t,sizeof unchanged),"classic passthrough does not mutate transport or publish optional data");
    capture_mode=2;capture_configured=0;CHECK(refusal(gate),"unconfigured world refuses");capture_configured=1;
    fm08_uefa_private_transport.writing=1;CHECK(refusal(gate),"busy transport cannot overwrite an in-progress capture");fm08_uefa_private_transport.writing=0;
    fm08_uefa_private_transport.serial=LONG_MAX;CHECK(refusal(gate),"exhausted serial cannot wrap or replace a snapshot");
    printf("PASS %d private calendar transport assertions SOURCE/OWNED x86, not FM runtime\n",checks);return 0;
}
