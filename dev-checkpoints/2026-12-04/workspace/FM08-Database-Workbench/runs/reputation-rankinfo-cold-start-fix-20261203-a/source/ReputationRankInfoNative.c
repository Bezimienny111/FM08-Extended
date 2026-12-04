#include "ReputationRankInfoNative.h"
#include "ReputationRankInfoInstall.h"
#include "Fm08UefaPrivateTransport.h"
#include <string.h>
#include <stddef.h>

typedef struct {
    unsigned int abi,bytes;long phase;int result;unsigned int serial;long decision;
    unsigned int epoch,token,generation,kind,image_bytes,thread,years,first,last;long writing;
} count_header;
typedef struct {
    unsigned int abi,bytes;long phase;unsigned int generation;long active;
    unsigned int thread,epoch,token,date;long begin_decision,prestate_decision,finish_decision;
    unsigned int path_chars;int result;unsigned int expected_events,has_companion;
} load_header;
typedef char count_header64[sizeof(count_header)==64&&offsetof(fm08_reputation_rankinfo_control_state,image)==64?1:-1];
typedef char load_header64[sizeof(load_header)==64&&offsetof(fm08_uefa_private_modern_load_state,path)==64?1:-1];
static fm08_reputation_rankinfo_native_context native;
static int selected(int uid){return uid==1301394||uid==1301396||uid==99000001;}
static int valid(const fm08_reputation_rankinfo_native_context *a)
{return a&&a->owner&&a->control&&a->load&&a->token&&a->root&&a->database&&a->lookup&&a->world_mode;}
int __cdecl fm08_reputation_rankinfo_native_frame(void *raw,fm08_reputation_rankinfo_gate_frame *out)
{
    const fm08_reputation_rankinfo_native_context *a=raw;count_header h,after;load_header l;
    fm08_reputation_rankinfo_gate_frame f={0};unsigned int token;int mode,kind;
    if(!valid(a)||!out)return -1;
    mode=a->world_mode();if(mode<0)return -1;if(mode!=2){*out=f;return 1;}
    memcpy(&h,a->control,sizeof h);
    if(h.abi!=1||h.bytes!=sizeof *a->control||h.writing||h.phase<0)return -1;
    token=*a->token;
    if(h.phase==2&&h.result==1&&h.epoch&&h.token&&h.token==token&&h.years&&h.years<=FM08_REP_RANK_YEARS
        &&h.first>=1900&&h.last<=2200&&h.last-h.first+1==h.years){
        /* Already admitted old readers can finish while Load4 begins closing.
         * Its native reset cannot run until owner_begin_world has drained them. */
        f.mode=1;f.epoch=h.epoch;f.token=h.token;
    }else{
        memcpy(&l,a->load,sizeof l);
        if(l.abi!=5||l.bytes!=FM08_UEFA_MODERN_LOAD_BYTES||l.phase<0)return -1;
        if(h.phase==3&&h.result==1&&!h.kind&&h.epoch==l.epoch&&h.generation==l.generation
            &&!l.active&&l.phase==6&&l.result==1&&!l.has_companion){*out=f;return 1;}
        if(h.epoch&&h.thread==GetCurrentThreadId()&&h.result==0){
            kind=-1;
            if((h.phase==0||h.phase==1)&&h.kind<=1&&l.active&&l.generation==h.generation&&l.thread==h.thread
                &&l.epoch==h.epoch&&l.phase>=1&&l.phase<=5)kind=0;
            if((h.phase==0||h.phase==1)&&h.kind==2&&h.token==token)kind=0;
            if((h.phase==0||h.phase==1)&&h.kind==3&&h.token==token)kind=1;
            if(kind>=0&&fm08_reputation_rankinfo_owner_mutation_ready(a->owner,h.epoch,h.token,(unsigned)kind)==1){
                f.mode=kind+2;f.epoch=h.epoch;f.token=h.token;
            }
        }
        if(!f.mode){
            const count_header fresh={1,sizeof *a->control};
            const load_header cold={5,FM08_UEFA_MODERN_LOAD_BYTES};
            /* An observed stock template warmer runs before the first UEFA book.
             * This mode grants NO ordinary reads or mutations; Dispatch must
             * acquire a pristine-owner lease before reading a foreign COMP. */
            if(token&&!memcmp(&h,&fresh,sizeof h)&&!memcmp(&l,&cold,sizeof l))f.mode=4;
            else return -1;
        }
    }
    if(f.mode==4&&memcmp(&l,a->load,sizeof l))return -1;
    memcpy(&after,a->control,sizeof after);
    if(memcmp(&h,&after,sizeof h)||a->world_mode()!=mode||*a->token!=token)return -1;
    *out=f;return 1;
}
int __cdecl fm08_reputation_rankinfo_native_snapshot(void *raw,int uid,fm08_uefa_picker_binding_snapshot *out)
{
    const fm08_reputation_rankinfo_native_context *a=raw;
    fm08_reputation_rankinfo_gate_frame before={0},after={0};fm08_uefa_picker_binding_snapshot s={0};const unsigned char *root;
    if(!valid(a)||!out||!selected(uid)||!fm08_reputation_rankinfo_calls_reader()
        ||fm08_reputation_rankinfo_native_frame(raw,&before)!=1||before.mode!=1)return -1;
    __try{
        s.epoch=before.epoch;s.token=before.token;
        s.current=a->lookup(a->database,NULL,uid);
        root=*a->root;s.archive=root?*(const void *const *)(root+0x3514):NULL;
        if(!s.current||fm08_reputation_rankinfo_native_frame(raw,&after)!=1||memcmp(&before,&after,sizeof before))return -1;
        *out=s;return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
int __cdecl fm08_reputation_rankinfo_native_prepare(fm08_rep_call_year year,void (__cdecl *hold)(int,int))
{
    fm08_reputation_rankinfo_dispatch_api a={0};
    if(!year||!hold||!fm08_reputation_rankinfo_runtime_configure())return -1;
    native.owner=fm08_reputation_rankinfo_runtime_owner();native.control=&fm08_reputation_rankinfo_control;
    native.load=&fm08_uefa_private_modern_load_control;native.token=(const unsigned int *)0x01911160;
    native.root=(const unsigned char *const *)0x01B1FAB8;native.database=(void *)0x01B1ECD0;
    native.lookup=(void *(__fastcall *)(void *,void *,int))0x00C21500;native.world_mode=fm08_uefa_private_world_mode;
    a.abi=1;a.context=&native;a.owner=native.owner;a.competition_vtable=(const void *)0x015F6D4C;
    a.frame=fm08_reputation_rankinfo_native_frame;a.snapshot=fm08_reputation_rankinfo_native_snapshot;a.hold=hold;
    return fm08_reputation_rankinfo_install_prepare(&a,year);
}
