#include "Fm08UefaPrivateTransport.h"
#include <windows.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef char modern_header32[offsetof(fm08_uefa_private_modern_transport_state,snapshot)==32?1:-1];
typedef char modern_capture_exact[sizeof(fm08_uefa_private_modern_transport_state)==FM08_UEFA_MODERN_CAPTURE_BYTES?1:-1];
fm08_uefa_private_modern_transport_state fm08_uefa_private_modern_capture={
    FM08_UEFA_MODERN_CAPTURE_ABI,FM08_UEFA_MODERN_CAPTURE_BYTES,0,0,0,0,0,0,{0},{0}};

int fm08_uefa_private_modern_capture_with_api(void *save_gate,const fm08_uefa_private_modern_capture_api *api)
{
    volatile unsigned int *gate=(volatile unsigned int *)save_gate;
    fm08_uefa_private_modern_transport_state *out=&fm08_uefa_private_modern_capture;
    fm08_uefa_runtime_status status,after_status;
    fm08_uefa_world4_snapshot *frame=NULL,*after=NULL;
    fm08_uefa_calendar_snapshot calendar;
    int result=0,has_calendar=0,cup;
    if(!gate||gate[1]!=1||!api||!api->ready||!api->status||!api->export_world4||!api->ready())return 0;
    api->status(&status);
    if(status.configured&&status.world_mode==1)return 2;
    if(!status.configured||status.world_mode!=2||status.setup_status<1||!status.world_epoch
       ||out->serial==LONG_MAX||InterlockedCompareExchange(&out->writing,1,0))return 0;
    // Two complete immutable frames on heap, never the native thread stack.
    frame=malloc(sizeof *frame);after=malloc(sizeof *after);
    if(!frame||!after)goto done;
    if(!api->export_world4(frame,sizeof *frame)||!fm08_uefa_world4_validate(frame,status.world_epoch))goto done;
    for(cup=0;cup<3;++cup)if(frame->full.phase.cards[cup].problem)goto done;
    memset(&calendar,0,sizeof calendar);
    if((frame->full.annual_flags==3||frame->full.annual_flags==7)&&api->calendar){
        if(api->calendar(&frame->full,&calendar,sizeof calendar)==1
           &&calendar.abi==1&&calendar.bytes==sizeof calendar
           &&calendar.season==frame->phase_season&&calendar.count==396)has_calendar=1;
        else memset(&calendar,0,sizeof calendar);
    }
    // Always re-export, including absent/invalid calendars: callbacks may have
    // advanced receipts without changing a sporting epoch. No mixed publish.
    if(!api->ready()||!api->export_world4(after,sizeof *after)
       ||!fm08_uefa_world4_validate(after,status.world_epoch)||memcmp(frame,after,sizeof *frame))goto done;
    api->status(&after_status);
    if(gate[1]!=1||!after_status.configured||after_status.world_mode!=2
       ||after_status.setup_status<1||after_status.world_epoch!=status.world_epoch)goto done;
    memcpy(&out->snapshot,frame,sizeof *frame);memcpy(&out->calendar,&calendar,sizeof calendar);
    out->abi=FM08_UEFA_MODERN_CAPTURE_ABI;out->bytes=FM08_UEFA_MODERN_CAPTURE_BYTES;
    out->epoch=frame->epoch;out->watermark=frame->whole_event_sequence;
    out->flags=has_calendar?1u:0u;out->reserved=0;
    gate[10]=out->watermark;gate[11]=0;
    InterlockedIncrement(&out->serial);result=1;
done:
    free(after);free(frame);InterlockedExchange(&out->writing,0);return result;
}
