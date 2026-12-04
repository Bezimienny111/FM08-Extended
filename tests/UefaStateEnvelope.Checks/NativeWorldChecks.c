#include "Fm08UefaWorld.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

static int checks,failed;
#define CHECK(test,label) do {++checks;if(!(test)){++failed;printf("FAIL %s\n",label);}}while(0)
static int read_exact(const char *path,void *p,size_t bytes)
{
    FILE *f=fopen(path,"rb");int ok;
    if(!f)return 0;ok=fread(p,1,bytes,f)==bytes&&fgetc(f)==EOF;fclose(f);return ok;
}
static int write_exact(const char *folder,const char *name,const void *p,size_t bytes)
{
    char path[2048];FILE *f;int ok;
    if(sprintf_s(path,sizeof path,"%s/%s",folder,name)<0)return 0;
    f=fopen(path,"wbx");if(!f)return 0;ok=fwrite(p,1,bytes,f)==bytes;
    return fclose(f)==0&&ok;
}
static int mapped(int uid,const fm08_uefa_runtime_full_snapshot *full)
{
    if(!uid)return 0;
    if(uid<1001||uid>1108)return -1;
    return full->phase.slot_uids[(uid-1001)/36][(uid-1001)%36];
}
// These receipts/prices are OWNED synthetic FinanceState fixtures, not native
// credits. Map their IDs1001..1108 onto the actual retained C32 Full cohort.
static void map_finance(fm08_uefa_finance_state *s,const fm08_uefa_runtime_full_snapshot *full)
{
    unsigned int y;int i;
    for(y=0;y<s->year_count;++y){
        fm08_uefa_finance_year *r=&s->years[y];--r->season;
        if(r->modern_cl.abi)--r->modern_cl.season;
        for(i=0;i<108;++i)r->book.teams[i].team_uid=mapped(r->book.teams[i].team_uid,full);
        for(i=0;i<36;++i){
            r->modern_cl.teams[i].team_uid=mapped(r->modern_cl.teams[i].team_uid,full);
            r->cl_entry[i].team_uid=mapped(r->cl_entry[i].team_uid,full);
            r->el_entry[i].team_uid=mapped(r->el_entry[i].team_uid,full);
            r->cl_tv[i].team_uid=mapped(r->cl_tv[i].team_uid,full);
        }
        for(i=0;i<8;++i){r->el_tv[i].team_uid=mapped(r->el_tv[i].team_uid,full);
            r->el_field.quarter[i]=mapped(r->el_field.quarter[i],full);}
        for(i=0;i<4;++i)r->el_field.semi[i]=mapped(r->el_field.semi[i],full);
        for(i=0;i<2;++i)r->el_field.final[i]=mapped(r->el_field.final[i],full);
    }
}
#define NEG(statement,label) do {memcpy(bad,good,sizeof *bad);statement; \
    CHECK(!fm08_uefa_world_validate(bad,epoch),label);}while(0)
int main(int argc,char **argv)
{
    fm08_uefa_runtime_full_snapshot *full,*initial;
    fm08_uefa_finance_state *finance,*empty;
    fm08_uefa_world_snapshot *good,*bad,*output,*saved;
    unsigned int epoch,raw_events,raw_retired;int c,sz,fo,fi;char readback[2048];
    if(argc!=5&&argc!=6){printf("usage Full2008 FinanceNextYear EmptyFinance outputDirectory [initialProofRoot]\n");return 2;}
    full=malloc(sizeof *full);initial=malloc(sizeof *initial);finance=malloc(sizeof *finance);
    empty=malloc(sizeof *empty);good=malloc(sizeof *good);bad=malloc(sizeof *bad);
    output=malloc(sizeof *output);saved=malloc(sizeof *saved);
    CHECK(full&&initial&&finance&&empty&&good&&bad&&output&&saved,"heap allocations, no one-MB stack frame");
    if(failed)return 1;
    sz=(int)sizeof *good;fo=(int)offsetof(fm08_uefa_world_snapshot,full);fi=(int)offsetof(fm08_uefa_world_snapshot,finance);
    CHECK(sz==1064944&&fo==32&&fi==64404,"World ABI3 offsets32/64404 bytes1064944");
    CHECK(read_exact(argv[1],full,sizeof *full)&&read_exact(argv[2],finance,sizeof *finance)
        &&read_exact(argv[3],empty,sizeof *empty),"read retained C32 Full and owned financial fixtures");
    if(failed)return 1;
    epoch=full->phase.status.world_epoch;raw_events=full->event_sequence;raw_retired=full->retired_events;
    CHECK(full->abi==2&&full->phase_season==2008&&full->annual_flags==3&&epoch,
        "actual C32 new-phase2008 fixture, unchanged Full2 contract");
    CHECK(fm08_uefa_finance_state_valid(finance)&&finance->year_count==2&&finance->event_count==122
        &&fm08_uefa_finance_state_valid(empty)&&!empty->year_count,"dependency financial snapshots valid");
    map_finance(finance,full);
    CHECK(fm08_uefa_finance_state_valid(finance)&&finance->years[0].season==2007
        &&finance->years[1].season==2008,"owned two-year receipts remapped to actual C32 cohort");
    full->retired_events+=finance->event_count;full->event_sequence+=finance->event_count;
    memset(good,0xA5,sizeof *good);
    CHECK(fm08_uefa_world_wrap(full,finance,epoch,0,good,sizeof *good)
        &&fm08_uefa_world_validate(good,epoch),"wrap complete Full plus two-year finance archive");
    CHECK(good->whole_event_sequence==raw_events+122&&good->full.retired_events==raw_retired+122
        &&good->finance_event_count==122,"whole watermark includes finance once, no double addition");
    CHECK(!memcmp(&good->full,full,sizeof *full)&&!memcmp(&good->finance,finance,sizeof *finance),
        "nested Full and every financial receipt preserved byte exactly");
    memcpy(saved,good,sizeof *saved);
    CHECK(fm08_uefa_world_validate(good,epoch)&&!memcmp(saved,good,sizeof *saved),"validation is read only");
    CHECK(!fm08_uefa_world_validate(NULL,epoch)&&!fm08_uefa_world_validate(good,0)
        &&!fm08_uefa_world_validate(good,epoch+1),"null, absent and stale expected epochs refuse");
    NEG(bad->abi=2,"unknown World ABI refuses");
    NEG(bad->bytes--,"stale World byte size refuses");
    NEG(bad->epoch++,"outer epoch mismatch refuses");
    NEG(bad->whole_event_sequence++,"outer event mismatch refuses");
    NEG(bad->phase_season++,"outer phase year mismatch refuses");
    NEG(bad->finance_event_count++,"outer financial count mismatch refuses");
    NEG(bad->flags=0,"financial mode cannot be silently disabled");
    NEG(bad->flags=3,"unknown World flag refuses");
    NEG(bad->reserved=1,"reserved header must remain zero");
    NEG(bad->full.abi=3,"nested Full ABI stays2");
    NEG(bad->full.bytes--,"nested Full bytes exact64372");
    NEG(bad->full.phase.status.world_epoch++,"nested phase epoch bound to World");
    NEG(bad->full.phase.abi=2,"nested phase ABI stays1");
    NEG(bad->full.phase.bytes--,"nested phase bytes exact33324");
    NEG(bad->full.phase.status.world_mode=1,"classic phase refuses financial World");
    NEG(bad->full.phase.status.setup_status=0,"unprepared native phase refuses");
    NEG(bad->full.phase_season=1899;bad->phase_season=1899,"phase year bounds refuse");
    NEG(bad->full.annual_flags=1,"invalid annual flags refuse");
    NEG(bad->full.annual_flags=4,"initial marker cannot relabel an already-retired ordinary phase");
    NEG(bad->full.annual.season++,"annual book year coherence refuses");
    NEG(bad->full.annual.abi=99,"public pure qualifying validator rejects unknown ABI");
    NEG(bad->full.proposal.abi=99,"attempted phase proposal ABI refuses");
    NEG(bad->full.proposal.season++,"attempted proposal year refuses");
    NEG(bad->full.phase.slot_uids[0][0]=bad->full.phase.slot_uids[0][1],"duplicate canonical phase cohort refuses");
    NEG(bad->full.phase.phase_seed[0][0].uid=-1,"foreign seed cohort refuses");
    NEG(bad->full.phase.status.completed_stages[0]=2,"nonprefix stage mask refuses");
    NEG(bad->full.phase.cards[0].count=145,"card ledger capacity bounds refuse");
    NEG(bad->full.phase.status.event_sequence++,"phase event sum coherence refuses");
    NEG(bad->full.event_sequence-=bad->full.retired_events-121;
        bad->whole_event_sequence=bad->full.event_sequence;bad->full.retired_events=121,
        "financial events cannot exceed nested retired count even with coherent whole watermark");
    // Do not fabricate proof of prior-world continuity from one snapshot.
    memcpy(bad,good,sizeof *bad);bad->full.retired_events++;bad->full.event_sequence++;bad->whole_event_sequence++;
    CHECK(fm08_uefa_world_validate(bad,epoch),"self-contained frame cannot authenticate prior retained watermark history");
    NEG(bad->finance.abi=99,"unknown financial ABI refuses");
    NEG(bad->finance.bytes--,"financial byte size exact");
    NEG(bad->finance.event_count++,"financial internal event count exact");
    NEG(bad->finance.years[0].season-=1,"financial history year gap refuses");
    NEG(bad->finance.years[1].season++,"financial future year refuses");
    NEG(bad->finance.years[1].season--;bad->finance.years[0].season--;
        bad->finance.years[0].modern_cl.season--,"financial last year must match phase year");
    NEG(bad->finance.years[1].book.teams[0].team_uid=210000001,
        "otherwise-valid current finance foreign canonical UID refuses");
    CHECK(fm08_uefa_finance_state_valid(&bad->finance),"foreign current financial UID is independently valid before cross-domain binding");
    NEG(bad->finance.years[2].season=2009,"financial unused tail must be zero");
    NEG(bad->finance.years[0].book.teams[0].paid=0,"cannot drop old financial receipt");
    NEG(memcpy(&bad->finance,empty,sizeof *empty);bad->finance_event_count=0,
        "empty archive cannot replace active phase or old receipts");
    memset(output,0x5A,sizeof *output);memcpy(saved,output,sizeof *saved);
    CHECK(!fm08_uefa_world_wrap(full,empty,epoch,1,output,sizeof *output)&&!memcmp(output,saved,sizeof *output),
        "bad empty replacement refuses atomically even when bootstrap explicitly requested");
    memcpy(bad,good,sizeof *bad);bad->finance.years[2].flags=1;
    CHECK(!fm08_uefa_world_wrap(full,&bad->finance,epoch,0,output,sizeof *output)
        &&!memcmp(output,saved,sizeof *output),"invalid financial unused tail causes zero output changes");
    CHECK(!fm08_uefa_world_wrap(full,finance,epoch+1,0,output,sizeof *output)
        &&!memcmp(output,saved,sizeof *output),"wrong epoch causes zero output changes");
    CHECK(!fm08_uefa_world_wrap(full,finance,epoch,0,output,sizeof *output-1)
        &&!memcmp(output,saved,sizeof *output),"short output capacity causes zero output changes");
    CHECK(!fm08_uefa_world_wrap(full,finance,epoch,2,output,sizeof *output)
        &&!memcmp(output,saved,sizeof *output),"unknown explicit bootstrap argument refuses atomically");
    memcpy(initial,full,sizeof *initial);initial->retired_events=initial->event_sequence=initial->annual_flags=0;
    memset(&initial->annual,0,sizeof initial->annual);memset(&initial->proposal,0,sizeof initial->proposal);
    memset(initial->plans,0,sizeof initial->plans);initial->phase.status.event_sequence=0;
    for(c=0;c<3;++c){initial->phase.status.completed_stages[c]=0;
        memset(&initial->phase.knockout[c],0,sizeof initial->phase.knockout[c]);
        memset(&initial->phase.cards[c],0,sizeof initial->phase.cards[c]);}
    CHECK(!fm08_uefa_world_wrap(initial,empty,epoch,0,output,sizeof *output)
        &&!memcmp(output,saved,sizeof *output),"empty bootstrap requires explicit authorization argument");
    CHECK(fm08_uefa_world_wrap(initial,empty,epoch,1,output,sizeof *output)
        &&fm08_uefa_world_validate(output,epoch)&&!output->whole_event_sequence,
        "explicit untouched initialized bootstrap has zero invented events");
    memcpy(saved,output,sizeof *saved);initial->proposal.abi=1;
    CHECK(!fm08_uefa_world_wrap(initial,empty,epoch,1,output,sizeof *output)
        &&!memcmp(output,saved,sizeof *output),"unattempted proposal bytes cannot hide in bootstrap");
    memcpy(output,good,sizeof *output);
    CHECK(fm08_uefa_world_wrap(&output->full,&output->finance,epoch,0,output,sizeof *output)
        &&!memcmp(output,good,sizeof *output),"heap staging safely handles aliasing output and nested sources");
    CHECK(write_exact(argv[4],"world-owned-two-year.bin",good,sizeof *good)
        &&write_exact(argv[4],"world-owned-bootstrap.bin",saved,sizeof *saved),"write new owned World proof packets");
    CHECK(sprintf_s(readback,sizeof readback,"%s/world-owned-two-year.bin",argv[4])>0
        &&read_exact(readback,bad,sizeof *bad)&&!memcmp(bad,good,sizeof *good)
        &&fm08_uefa_world_validate(bad,epoch),"owned World exact file readback preserves both years and validates");
    if(argc==6){
        static const char *names[]={"initial-pending.bin","initial-prepared.bin","initial-drawn.bin",
            "initial-partial.bin","initial-qualified.bin","initial-failed.bin"};
        int n,ids[108],events;
        for(n=0;n<6;++n){
            CHECK(sprintf_s(readback,sizeof readback,"%s/%s/%s",argv[5],n==5?"initial-failure":"initial-success",names[n])>0
                &&read_exact(readback,initial,sizeof *initial),"read actual C32 first-career initial packet");
            epoch=initial->phase.status.world_epoch;
            CHECK(fm08_uefa_world_wrap(initial,empty,epoch,0,output,sizeof *output)
                &&fm08_uefa_world_validate(output,epoch)&&output->finance_event_count==0
                &&(output->full.annual_flags&5u)==4u,"World3 explicitly retains pending empty finance throughout actual initial qualifications");
            memcpy(bad,output,sizeof *bad);bad->full.retired_events++;bad->full.event_sequence++;bad->whole_event_sequence++;
            CHECK(!fm08_uefa_world_validate(bad,epoch),"pending initial World rejects invented retired events even with coherent watermark");
            memcpy(bad,output,sizeof *bad);bad->full.proposal.teams[0][0].uid=-1;
            CHECK(!fm08_uefa_world_validate(bad,epoch),"pending initial World binds zero or authenticated direct CL holder envelope");
            if(n>0&&n<5){
                memcpy(bad,output,sizeof *bad);bad->full.proposal.teams[0][1].uid=1234;
                CHECK(!fm08_uefa_world_validate(bad,epoch),"minimal initial proposal rejects hidden extra club data");
            }
            if(n==5){
                memcpy(bad,output,sizeof *bad);bad->full.plans[2].uid=0;
                CHECK(!fm08_uefa_world_validate(bad,epoch),"initial failed attempt requires the retained full three-cup plans");
                memcpy(bad,output,sizeof *bad);bad->full.proposal.teams[2][0].uid=-1;
                CHECK(!fm08_uefa_world_validate(bad,epoch),"initial failed attempt binds all earned cohort rows");
            }
            if(n==4)CHECK(write_exact(argv[4],"world-owned-initial-qualified.bin",output,sizeof *output),
                "retain World initial qualified frame, empty finance is honest before earned active phase");
        }
        CHECK(sprintf_s(readback,sizeof readback,"%s/initial-success/initial-active.bin",argv[5])>0
            &&read_exact(readback,initial,sizeof *initial)&&initial->annual_flags==7,"read actual C32 initial provenance7 active phase");
        epoch=initial->phase.status.world_epoch;
        memset(output,0x5A,sizeof *output);memcpy(saved,output,sizeof *saved);
        CHECK(!fm08_uefa_world_wrap(initial,empty,epoch,1,output,sizeof *output)&&!memcmp(output,saved,sizeof *output),
            "active provenance7 cannot save with empty financial archive even through bootstrap argument");
        memcpy(finance,empty,sizeof *finance);
        memcpy(ids,initial->phase.slot_uids,sizeof ids);
        CHECK(fm08_uefa_finance_state_begin_year(finance,ids,108,initial->phase_season,0,&events)&&events==1,
            "first financial year begins only against actual earned canonical108");
        initial->retired_events++;initial->event_sequence++;
        CHECK(fm08_uefa_world_wrap(initial,finance,epoch,0,output,sizeof *output)
            &&fm08_uefa_world_validate(output,epoch)&&output->finance_event_count==1&&output->whole_event_sequence==42,
            "earned active provenance7 World includes financial begin once,41 sporting+1financial");
        CHECK(write_exact(argv[4],"world-owned-initial-active.bin",output,sizeof *output),"retain active provenance7 World for managed decoder interop");
        memcpy(bad,output,sizeof *bad);bad->full.proposal.teams[0][0].uid=-1;
        CHECK(!fm08_uefa_world_validate(bad,epoch),"active provenance7 also requires its retained real CL holder");
    }
    printf("%s %d checks, %d failures\n",failed?"FAIL":"PASS",checks,failed);
    free(full);free(initial);free(finance);free(empty);free(good);free(bad);free(output);free(saved);
    return failed?1:0;
}
