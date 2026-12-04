#include "Fm08UefaWorld4.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int checks;
#define NEED(c) do {if(!(c)){fprintf(stderr,"check failed line %d\n",__LINE__);return 1;}++checks;}while(0)
int main(int argc,char **argv)
{
    FILE *file;unsigned int epoch;
    fm08_uefa_runtime_full_snapshot *full;
    fm08_uefa_finance2_state *finance;
    fm08_uefa_world4_snapshot *frame,*saved;
    NEED(argc==3);
    file=fopen(argv[2],"rb");if(file){fclose(file);NEED(0);}
    full=calloc(1,sizeof *full);finance=calloc(1,sizeof *finance);
    frame=malloc(sizeof *frame);saved=malloc(sizeof *saved);
    NEED(full&&finance&&frame&&saved);
    file=fopen(argv[1],"rb");NEED(file!=0);
    NEED(fread(&full->phase,1,sizeof full->phase,file)==sizeof full->phase);
    NEED(fgetc(file)==EOF);NEED(fclose(file)==0);
    epoch=full->phase.status.world_epoch;NEED(epoch!=0);
    full->abi=2;full->bytes=sizeof *full;full->phase_season=2007;full->annual_flags=4;
    NEED(fm08_uefa_finance2_init(finance,sizeof *finance));
    NEED(fm08_uefa_full_envelope_validate(full,epoch));
    NEED(fm08_uefa_world4_wrap(full,finance,epoch,frame,sizeof *frame));
    NEED(fm08_uefa_world4_validate(frame,epoch));
    NEED(frame->abi==4&&frame->bytes==8227540&&frame->flags==2);
    memcpy(saved,frame,sizeof *saved);
    NEED(!fm08_uefa_world4_wrap(full,finance,epoch,frame,1064944));
    NEED(!memcmp(saved,frame,sizeof *saved));
    NEED(!fm08_uefa_world4_wrap(full,finance,epoch+1,frame,sizeof *frame));
    NEED(!memcmp(saved,frame,sizeof *saved));
    full->annual_flags=0;
    NEED(!fm08_uefa_world4_wrap(full,finance,epoch,frame,sizeof *frame));
    NEED(!memcmp(saved,frame,sizeof *saved));full->annual_flags=4;
    frame->flags=1;NEED(!fm08_uefa_world4_validate(frame,epoch));frame->flags=2;
    frame->abi=3;NEED(!fm08_uefa_world4_validate(frame,epoch));frame->abi=4;
    frame->reserved=1;NEED(!fm08_uefa_world4_validate(frame,epoch));frame->reserved=0;
    frame->finance_event_count=1;NEED(!fm08_uefa_world4_validate(frame,epoch));frame->finance_event_count=0;
    frame->finance.years[300].season=2200;
    NEED(!fm08_uefa_world4_validate(frame,epoch));frame->finance.years[300].season=0;
    NEED(!memcmp(saved,frame,sizeof *saved));
    file=fopen(argv[2],"wb");NEED(file!=0);
    NEED(fwrite(frame,1,sizeof *frame,file)==sizeof *frame);NEED(fclose(file)==0);
    printf("{\"Status\":\"PASS_OWNED_X86_WORLD4_ENVELOPE_NOT_NATIVE_OWNER_OR_FM\",\"Checks\":%d,\"Bytes\":%u}\n",checks,(unsigned int)sizeof *frame);
    free(saved);free(frame);free(finance);free(full);return 0;
}
