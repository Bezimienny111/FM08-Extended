#include "ReputationRankInfoGate.h"
#include <string.h>

typedef struct {
    const fm08_reputation_rankinfo_gate_api *api;
    fm08_reputation_rankinfo_gate_frame frame;
    int depth,kind,failed;
} writer_scope;
__declspec(thread) static writer_scope writer;
static int valid(const fm08_reputation_rankinfo_gate_api *a)
{return a&&a->abi==1&&a->owner&&a->frame&&a->yield;}
static int same(const fm08_reputation_rankinfo_gate_frame *a,const fm08_reputation_rankinfo_gate_frame *b)
{return a->mode==b->mode&&a->epoch==b->epoch&&(a->mode==2||a->token==b->token);}
static int borrowed(const fm08_reputation_rankinfo_gate_api *a,const fm08_reputation_rankinfo_gate_frame *f)
{return (f->mode==2||f->mode==3)&&fm08_reputation_rankinfo_owner_mutation_ready(a->owner,f->epoch,f->token,(unsigned)(f->mode-2))==1;}
int __cdecl fm08_reputation_rankinfo_gate_enter(const fm08_reputation_rankinfo_gate_api *a,int kind)
{
    fm08_reputation_rankinfo_gate_frame f={0},after={0};unsigned polls=0;int result;
    if(!valid(a)||kind<1||kind>5||a->frame(a->context,&f)!=1)return -1;
    if(writer.depth){
        if(writer.api!=a||writer.failed||writer.depth==64||!same(&writer.frame,&f)
            ||(kind==FM08_REP_TEARDOWN&&writer.kind!=FM08_REP_TEARDOWN&&f.mode!=2))return -1;
        ++writer.depth;return 1;
    }
    if(f.mode==0)return 0;
    if(!f.epoch||f.mode<1||f.mode>3)return -1;
    if(f.mode==1){
        if(!f.token)return -1;
        do{
            result=fm08_reputation_rankinfo_owner_begin_archive(a->owner,f.epoch,f.token);
            if(result==FM08_REP_RANK_DRAINING&&polls++<3000)a->yield(a->context);else break;
        }while(1);
        if(result!=FM08_REP_RANK_READY||a->frame(a->context,&after)!=1||!same(&f,&after)
            ||fm08_reputation_rankinfo_owner_start_archive(a->owner,f.epoch,f.token)!=1)return -1;
    }else if(!borrowed(a,&f))return -1;
    writer.api=a;writer.frame=f;writer.depth=1;writer.kind=kind;writer.failed=0;return 1;
}
int __cdecl fm08_reputation_rankinfo_gate_leave(const fm08_reputation_rankinfo_gate_api *a,int normal)
{
    fm08_reputation_rankinfo_gate_frame f={0};int result=-1;
    if(!valid(a)||writer.api!=a||writer.depth<1)return -1;
    if(!normal)writer.failed=1;
    if(--writer.depth)return writer.failed?-1:1;
    if(!writer.failed&&a->frame(a->context,&f)==1&&same(&writer.frame,&f)){
        if(f.mode==1)result=writer.kind==FM08_REP_TEARDOWN?
            fm08_reputation_rankinfo_owner_retire_archive(a->owner,f.epoch,f.token):
            fm08_reputation_rankinfo_owner_finish_archive(a->owner,f.epoch,f.token);
        else result=borrowed(a,&f)?1:-1;
    }
    if(result!=1&&writer.frame.mode==1)(void)fm08_reputation_rankinfo_owner_abort_archive(a->owner,writer.frame.epoch,writer.frame.token);
    memset(&writer,0,sizeof writer);return result;
}
int __cdecl fm08_reputation_rankinfo_gate_warm(const fm08_reputation_rankinfo_gate_api *a,unsigned int caller)
{
    fm08_reputation_rankinfo_gate_frame f={0};
    if(!valid(a)||(caller!=0xD6C94F&&caller!=0xD6C976))return 0;
    if(writer.depth)return writer.api==a&&!writer.failed;
    return a->frame(a->context,&f)==1&&borrowed(a,&f);
}
int __cdecl fm08_reputation_rankinfo_gate_reader(const fm08_reputation_rankinfo_gate_api *a)
{
    if(!valid(a))return 0;
    return !writer.depth||(writer.api==a&&!writer.failed&&writer.frame.mode==1&&writer.kind!=FM08_REP_TEARDOWN);
}
