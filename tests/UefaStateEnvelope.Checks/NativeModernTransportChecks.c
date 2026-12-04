#include "Fm08UefaPrivateTransport.h"
#include "Fm08UefaPrivateLoad.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stddef.h>
typedef char modern_load_size[sizeof(fm08_uefa_private_modern_load_state)==8262444?1:-1];
typedef char modern_load_restore2112[offsetof(fm08_uefa_private_modern_load_state,restore)==2112?1:-1];
typedef char modern_load_metadata8229652[offsetof(fm08_uefa_private_modern_load_state,qualifying_metadata)==8229652?1:-1];
typedef char modern_load_log8246052[offsetof(fm08_uefa_private_modern_load_state,log_writing)==8246052?1:-1];

static fm08_uefa_world4_snapshot *source;
static int checks,exports,ready=1,mode=2,corrupt,epoch_change,status_calls;
static int calendar_calls,calendar_result=1;
#define NEED(c) do {if(!(c)){fprintf(stderr,"check failed line %d\n",__LINE__);return 1;}++checks;}while(0)
static int __cdecl is_ready(void){return ready;}
static void __cdecl status(fm08_uefa_runtime_status *s)
{memset(s,0,sizeof *s);s->configured=1;s->world_mode=mode;s->setup_status=1;
 s->world_epoch=source->epoch+(unsigned int)(epoch_change&&status_calls++>0);}
static int __cdecl export_world(fm08_uefa_world4_snapshot *out,unsigned int bytes)
{if(bytes!=sizeof *out)return 0;memcpy(out,source,bytes);if(corrupt&&exports++>0)out->reserved=1;return 1;}
static int __cdecl calendar(const fm08_uefa_runtime_full_snapshot *full,
    fm08_uefa_calendar_snapshot *out,unsigned int bytes)
{
    ++calendar_calls;
    if(bytes!=sizeof *out||memcmp(full,&source->full,sizeof *full))return -1;
    memset(out,0,sizeof *out);out->abi=1;out->bytes=sizeof *out;
    out->season=full->phase_season;out->count=396;
    return calendar_result;
}
int main(int argc,char **argv)
{
    FILE *file;unsigned int gate[12]={0};
    fm08_uefa_private_modern_transport_state *saved;
    fm08_uefa_private_modern_capture_api api={is_ready,status,export_world,NULL};
    NEED(argc==3);file=fopen(argv[2],"rb");if(file){fclose(file);NEED(0);}
    source=malloc(sizeof *source);saved=malloc(sizeof *saved);NEED(source&&saved);
    file=fopen(argv[1],"rb");NEED(file!=NULL);
    NEED(fread(source,1,sizeof *source,file)==sizeof *source&&fgetc(file)==EOF);NEED(fclose(file)==0);
    NEED(fm08_uefa_world4_validate(source,source->epoch));
    gate[1]=1;gate[10]=12345;gate[11]=678;
    NEED(fm08_uefa_private_modern_capture_with_api(gate,&api)==1);
    NEED(fm08_uefa_private_modern_capture.abi==5&&fm08_uefa_private_modern_capture.bytes==8235508);
    NEED(fm08_uefa_private_modern_capture.serial==1&&!fm08_uefa_private_modern_capture.writing);
    NEED(!memcmp(&fm08_uefa_private_modern_capture.snapshot,source,sizeof *source));
    NEED(gate[10]==source->whole_event_sequence&&gate[11]==0);
    memcpy(saved,&fm08_uefa_private_modern_capture,sizeof *saved);
    gate[1]=0;NEED(!fm08_uefa_private_modern_capture_with_api(gate,&api));gate[1]=1;
    ready=0;NEED(!fm08_uefa_private_modern_capture_with_api(gate,&api));ready=1;
    mode=1;NEED(fm08_uefa_private_modern_capture_with_api(gate,&api)==2);mode=2;
    source->flags=1;NEED(!fm08_uefa_private_modern_capture_with_api(gate,&api));source->flags=2;
    corrupt=1;exports=0;NEED(!fm08_uefa_private_modern_capture_with_api(gate,&api));corrupt=0;
    epoch_change=1;status_calls=0;NEED(!fm08_uefa_private_modern_capture_with_api(gate,&api));epoch_change=0;
    NEED(!memcmp(saved,&fm08_uefa_private_modern_capture,sizeof *saved));
    fm08_uefa_private_modern_capture.writing=1;
    NEED(!fm08_uefa_private_modern_capture_with_api(gate,&api));fm08_uefa_private_modern_capture.writing=0;
    fm08_uefa_private_modern_capture.serial=LONG_MAX;
    NEED(!fm08_uefa_private_modern_capture_with_api(gate,&api));fm08_uefa_private_modern_capture.serial=1;
    NEED(!memcmp(saved,&fm08_uefa_private_modern_capture,sizeof *saved));
    // Real captured first-season phase state: bit4 is provenance, not a
    // reason to skip the SAME strict native-calendar callback as later years.
    if(source->full.annual_flags==7){
        unsigned int initial_flags=source->full.annual_flags;
        api.calendar=calendar;calendar_calls=0;
        NEED(fm08_uefa_private_modern_capture_with_api(gate,&api)==1);
        NEED(calendar_calls==1&&fm08_uefa_private_modern_capture.flags==1);
        NEED(fm08_uefa_private_modern_capture.calendar.count==396);
        NEED(!memcmp(&fm08_uefa_private_modern_capture.snapshot,source,sizeof *source));
        source->full.annual_flags=3;
        NEED(fm08_uefa_world4_validate(source,source->epoch));
        NEED(fm08_uefa_private_modern_capture_with_api(gate,&api)==1);
        NEED(calendar_calls==2&&fm08_uefa_private_modern_capture.flags==1);
        source->full.annual_flags=initial_flags;
        calendar_result=0;
        NEED(fm08_uefa_private_modern_capture_with_api(gate,&api)==1);
        NEED(calendar_calls==3&&fm08_uefa_private_modern_capture.flags==0
            &&fm08_uefa_private_modern_capture.calendar.count==0);
        calendar_result=-1;
        NEED(fm08_uefa_private_modern_capture_with_api(gate,&api)==1);
        NEED(calendar_calls==4&&fm08_uefa_private_modern_capture.flags==0
            &&fm08_uefa_private_modern_capture.calendar.count==0);
        calendar_result=1;api.calendar=NULL;
    }
    file=fopen(argv[2],"wb");NEED(file!=NULL);
    NEED(fwrite(saved,1,sizeof *saved,file)==sizeof *saved);NEED(fclose(file)==0);
    printf("{\"Status\":\"PASS_OWNED_X86_MODERN_CAPTURE_ABI5_NOT_ACTIVATED_IN_FM\",\"Checks\":%d,\"Bytes\":%u,\"RetainedFinancialEvents\":%u,\"ModernLoadBytes\":%u}\n",checks,(unsigned int)sizeof *saved,source->finance_event_count,(unsigned int)sizeof(fm08_uefa_private_modern_load_state));
    free(saved);free(source);return 0;
}
