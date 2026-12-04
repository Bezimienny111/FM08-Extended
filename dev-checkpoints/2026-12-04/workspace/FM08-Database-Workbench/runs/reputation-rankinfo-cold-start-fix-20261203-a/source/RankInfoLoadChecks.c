/* Real Load4 implementation and rank-book runtime; sporting/finance owner and
 * archive deserialization remain the existing explicit owned mocks. */
#define main retained_modern_load_main
#include "../../../tests/UefaStateEnvelope.Checks/NativeModernLoadChecks.c"
#undef main
#include "ReputationRankInfoRuntime.h"

static unsigned char *book_image;static unsigned book_bytes,book_token,book_date;
static int selected_case,begin_closed,rank_polls,drain_polls;
static HANDLE held_event,release_event,reader_thread;
static unsigned int __cdecl rank_token(void){return book_token;}
static unsigned int __cdecl rank_date(void){return book_date;}
static DWORD WINAPI hold_reader(void *unused)
{
    fm08_reputation_rankinfo_lease pin;fm08_reputation_rankinfo_owner *o=fm08_reputation_rankinfo_runtime_owner();(void)unused;
    if(fm08_reputation_rankinfo_owner_enter(o,&pin)!=1)return 1;
    SetEvent(held_event);if(WaitForSingleObject(release_event,10000)!=WAIT_OBJECT_0)return 2;
    return fm08_reputation_rankinfo_owner_release(o,pin.lease)==1?0:3;
}
static int __cdecl closed_begin(void *ctx,unsigned int epoch)
{
    fm08_reputation_rankinfo_lease pin;
    if(fm08_reputation_rankinfo_owner_enter(fm08_reputation_rankinfo_runtime_owner(),&pin)!=-1)return 0;
    ++begin_closed;return owner_begin(ctx,epoch);
}
static int __cdecl rank_coefficient(unsigned int action)
{
    fm08_reputation_rankinfo_lease year;fm08_reputation_rankinfo_control_state *r=&fm08_reputation_rankinfo_control;
    if(r->phase!=2||r->result!=1||r->years!=3||r->first!=2007||r->last!=2009)return -1;
    if(fm08_reputation_rankinfo_owner_acquire(fm08_reputation_rankinfo_runtime_owner(),1301396,2009,&year)!=1)return -1;
    if(year.counts[10]!=5||fm08_reputation_rankinfo_owner_release(fm08_reputation_rankinfo_runtime_owner(),year.lease)!=1)return -1;
    ++rank_polls;return coefficient(action);
}
static void __cdecl rank_yield(void)
{
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;
    fm08_reputation_rankinfo_control_state *r=&fm08_reputation_rankinfo_control;
    if(reader_thread&&s->phase==1){
        fm08_reputation_rankinfo_lease pin;
        if(fm08_reputation_rankinfo_owner_enter(fm08_reputation_rankinfo_runtime_owner(),&pin)==1)
            (void)fm08_reputation_rankinfo_owner_release(fm08_reputation_rankinfo_runtime_owner(),pin.lease);
        else{++drain_polls;SetEvent(release_event);(void)WaitForSingleObject(reader_thread,10000);}
    }
    if(s->phase==5){
        if(selected_case!=1){
            memcpy(r->image,book_image,book_bytes);((unsigned *)r->image)[3]=s->epoch;
            if(selected_case==2)((unsigned *)r->image)[4]++;
            r->image_bytes=book_bytes;InterlockedExchange(&r->decision,1);
        }
        s->finish_decision=1;return;
    }
    yield();
}
typedef struct {fm08_uefa_private_load_api *api;fm08_uefa_private_modern_load_owner *owner;} classic_request;
static DWORD WINAPI load_classic(void *raw)
{
    classic_request *r=raw;
    if(fm08_uefa_modern_load_begin_with_api(0,r->api,r->owner)!=1)return 1;
    if(fm08_uefa_modern_load_open_with_api(L"OWNED_CLASSIC.fm",L"rb",(void *)1,r->api)!=1)return 2;
    return fm08_uefa_modern_load_end_with_api(r->api)==1?0:3;
}
int main(int argc,char **argv)
{
    fm08_uefa_private_load_api api;fm08_uefa_private_modern_load_owner owner_api={NULL,closed_begin,owner_restore,owner_finish,owner_retain};
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;FILE *f;unsigned old_epoch;long length;
    fm08_reputation_rankinfo_owner *o;fm08_reputation_rankinfo_lease pin={0};int result;DWORD exitcode;
    NEED(argc==5);selected_case=atoi(argv[3]);book_date=(unsigned)strtoul(argv[4],NULL,10);NEED(selected_case>=0&&selected_case<=6&&book_date!=0);
    fixture=malloc(sizeof *fixture);NEED(fixture!=NULL);f=fopen(argv[1],"rb");NEED(f!=NULL);
    NEED(fread(fixture,1,sizeof *fixture,f)==sizeof *fixture&&fgetc(f)==EOF);NEED(fclose(f)==0);
    NEED(fm08_uefa_world4_validate(fixture,fixture->epoch));runtime=fixture->full.phase.status;runtime.configured=1;old_epoch=runtime.world_epoch;
    f=fopen(argv[2],"rb");NEED(f!=NULL);NEED(fseek(f,0,SEEK_END)==0&&(length=ftell(f))>32&&(unsigned long)length<=FM08_REP_BOOK_MAX_BYTES&&fseek(f,0,SEEK_SET)==0);
    book_bytes=(unsigned)length;book_image=malloc(book_bytes);NEED(book_image!=NULL);
    NEED(fread(book_image,1,book_bytes,f)==book_bytes&&fgetc(f)==EOF);NEED(fclose(f)==0);book_token=((unsigned *)book_image)[4];
    memset(&api,0,sizeof api);api.database=(void *)1;api.token=rank_token;api.date=rank_date;api.yield=rank_yield;api.coefficient_load=rank_coefficient;
    if(selected_case!=3)NEED(fm08_reputation_rankinfo_runtime_configure()==1);
    o=fm08_reputation_rankinfo_runtime_owner();
    if(selected_case==4||selected_case==5){
        ((unsigned *)book_image)[3]=old_epoch;
        NEED(fm08_reputation_rankinfo_owner_begin_world(o,old_epoch)==1);
        NEED(fm08_reputation_rankinfo_book_publish(o,old_epoch,book_token,book_image,book_bytes)==1);
        if(selected_case==4)NEED(fm08_reputation_rankinfo_owner_enter(o,&pin)==1);
        else{
            held_event=CreateEventW(NULL,TRUE,FALSE,NULL);release_event=CreateEventW(NULL,TRUE,FALSE,NULL);NEED(held_event&&release_event);
            reader_thread=CreateThread(NULL,0,hold_reader,NULL,0,NULL);NEED(reader_thread!=NULL&&WaitForSingleObject(held_event,10000)==WAIT_OBJECT_0);
        }
    }
    result=fm08_uefa_modern_load_begin_with_api(0,&api,&owner_api);
    if(selected_case==3||selected_case==4){
        NEED(result==-230&&runtime.world_epoch==old_epoch&&begin_closed==0&&s->active);
        if(selected_case==4)NEED(fm08_reputation_rankinfo_owner_release(o,pin.lease)==1);
    }else{
        NEED(result==1&&begin_closed==1&&runtime.world_epoch==old_epoch+1);
        NEED(fm08_uefa_modern_load_open_with_api(L"OWNED_RANKINFO.fm",L"rb",(void *)1,&api)==1);
        NEED(s->phase==4&&prepared&&!finished);result=fm08_uefa_modern_load_end_with_api(&api);
        if(selected_case==1||selected_case==2){
            NEED(result==-232&&retained==0&&!finished&&coefficient_polls==0&&s->active);
            NEED(fm08_reputation_rankinfo_owner_enter(o,&pin)==-1);
        }else{
            NEED(result==1&&s->phase==7&&!s->active&&retained==1&&finished==1&&rank_polls==4);
            NEED(!memcmp(&s->restore.finance,&fixture->finance,sizeof fixture->finance));
        }
    }
    if(reader_thread){NEED(drain_polls==1&&GetExitCodeThread(reader_thread,&exitcode)&&exitcode==0);CloseHandle(reader_thread);CloseHandle(held_event);CloseHandle(release_event);}
    if(selected_case==6){
        classic_request r={&api,&owner_api};HANDLE thread;
        classic=1;thread=CreateThread(NULL,0,load_classic,&r,0,NULL);NEED(thread!=NULL&&WaitForSingleObject(thread,10000)==WAIT_OBJECT_0);
        NEED(GetExitCodeThread(thread,&exitcode)&&exitcode==0);CloseHandle(thread);
        NEED(fm08_reputation_rankinfo_control.phase==3&&fm08_reputation_rankinfo_owner_enter(o,&pin)==-1);
        classic=0;coefficient_polls=0;
        NEED(fm08_uefa_modern_load_begin_with_api(0,&api,&owner_api)==1);
        NEED(fm08_uefa_modern_load_open_with_api(L"OWNED_MODERN_AGAIN.fm",L"rb",(void *)1,&api)==1);
        NEED(fm08_uefa_modern_load_end_with_api(&api)==1&&retained==2&&!s->active&&rank_polls==8);
    }
    printf("{\"Status\":\"PASS_REAL_LOAD4_RANKBOOK_BOUNDARIES_OWNED_MOCK_ARCHIVE_NOT_FM\",\"Case\":%d,\"Checks\":%d,\"Result\":%d,\"ClosedBeforeReset\":%d,\"RankChecksBeforeRelease\":%d,\"DrainPolls\":%d,\"PackedDate\":%u,\"Token\":%u}\n",selected_case,checks,result,begin_closed,rank_polls,drain_polls,book_date,book_token);
    free(book_image);free(fixture);return 0;
}
