#include "Fm08UefaPickerTransport.h"
#include <windows.h>
#include <string.h>

typedef unsigned char byte;
typedef struct picker_frame {
    struct picker_frame *parent;
    fm08_uefa_picker_prepared prepared;
    int mode,row,info_echo;
} picker_frame;
static fm08_uefa_picker_transport_api api;
static int configured;
/* Bounded atomic diagnostics only; never read by sporting/save logic. Useful
 * when the native request returns0 and the client retains its loading cursor. */
volatile LONG fm08_uefa_picker_transport_events[24];
volatile LONG fm08_uefa_picker_transport_last_info[4]; /* mode,viewUID,input,native */
static void event(int index){InterlockedIncrement(&fm08_uefa_picker_transport_events[index]);}
/* Nested requests restore the previous frame in finally, including exceptions.
 * An unrelated stock request pushes a mask rather than inheriting its parent. */
static __declspec(thread) picker_frame *frame;

int __cdecl fm08_uefa_picker_transport_configure(const fm08_uefa_picker_transport_api *a)
{
    if(configured||!a||a->abi!=1||!a->prepare||!a->check||!a->default_stage||!a->info||!a->stream
        ||!a->stage||!a->one||!a->label||!a->name||!a->byte||!a->rules)return 0;
    api=*a;configured=1;return 1;
}
static int coherent(const picker_frame *f)
{return f&&f->mode==1&&api.check(api.context,&f->prepared)==1;}
static int enter(picker_frame *f,const void *comp,int info)
{
    int i,n;
    memset(f,0,sizeof *f);f->parent=frame;f->row=-1;f->info_echo=info;frame=f;
    f->mode=api.prepare(api.context,comp,&f->prepared);
    if(f->mode!=1)return f->mode;
    if(f->prepared.competition!=comp||!f->prepared.epoch||!f->prepared.token
        ||f->prepared.view.count<1||f->prepared.view.count>FM08_UEFA_PICKER_MAX)return f->mode=-1;
    for(i=0;i<f->prepared.view.count;++i)
        if(!fm08_uefa_picker_to_native(&f->prepared.view,i,&n)||!f->prepared.stages[i]
            ||!f->prepared.originals[i]||!f->prepared.labels[i])return f->mode=-1;
    return coherent(f)?1:(f->mode=-1);
}
static int incoming(const picker_frame *f,int value,int *out)
{
    int index=(signed char)value,ordinal;
    if(index==-1){*out=-1;return 1;}
    if(fm08_uefa_picker_to_native(&f->prepared.view,index,out))return 1;
    /* A first-open/native cross-link can identify an already allocated stage
     * before any chronological picker has been delivered. Accept ONLY a
     * coordinate outside the view range with a proven native inverse. There
     * is no overlap/guess here; valid view positions always keep precedence. */
    if(index>=f->prepared.view.count&&fm08_uefa_picker_to_view(&f->prepared.view,index,&ordinal)){
        *out=index;event(19);return 1;
    }
    return 0;
}
unsigned char __cdecl fm08_uefa_picker_transport_info(void *stream,unsigned int flags,const void *comp,
    int stage,int round,int date_from,int date_to,int extra)
{
    picker_frame f={0};int mode,native=stage;unsigned char result=0;
    if(!configured)return 0;
    event(0);
    f.parent=frame;
    __try{
        mode=enter(&f,comp,1);
        fm08_uefa_picker_transport_last_info[0]=mode;
        fm08_uefa_picker_transport_last_info[1]=mode==1?f.prepared.view.competition_uid:0;
        fm08_uefa_picker_transport_last_info[2]=stage;
        event(mode<0?3:mode==0?1:2);
        if(mode>=0){
            /* Native D78B30 resolves date filters to NATIVE coordinates inside
             * info. Do not map those as incoming picker ordinals first. */
            if(!mode||date_from||date_to||incoming(&f,stage,&native)){
                result=api.info(stream,flags,comp,native,round,date_from,date_to,extra);
                event(result?6:5);
            }else event(4);
        }
        fm08_uefa_picker_transport_last_info[3]=native;
    }__finally{frame=f.parent;}
    return result;
}
unsigned char __cdecl fm08_uefa_picker_transport_stage(void *stream,unsigned int flags,const void *stage,signed char *round)
{
    picker_frame *f=frame;int old=-1,i;unsigned char result=0;
    if(!configured)return 0;
    if(f){old=f->row;f->row=-1;}
    __try{
        if(coherent(f))for(i=0;i<f->prepared.view.count;++i)if(f->prepared.stages[i]==stage){f->row=i;break;}
        result=api.stage(stream,flags,stage,round);
        if(!result)event(10);
    }__finally{if(f)f->row=old;}
    return result;
}
unsigned char __cdecl fm08_uefa_picker_transport_stream(void *stream,const void *comp,int selected,int round,signed char *out_round)
{
    picker_frame *f=frame;int i,active=(signed char)selected,ordinal;unsigned char result;
    if(!configured)return 0;
    if(!f||f->mode==0||f->prepared.competition!=comp)return api.stream(stream,comp,selected,round,out_round);
    event(7);if(!coherent(f)){event(8);return 0;}
    if(active==-1)active=(signed char)api.default_stage(api.context,comp);
    if(!fm08_uefa_picker_to_view(&f->prepared.view,active,&ordinal)){event(9);return 0;}
    for(i=0;i<f->prepared.view.count;++i){signed char current=(signed char)round;
        if(!coherent(f)||!api.byte(stream,NULL,1))return 0;
        result=fm08_uefa_picker_transport_stage(stream,i==ordinal?0x2040u:0x2000u,f->prepared.stages[i],&current);
        if(!result)return 0;if(i==ordinal&&out_round)*out_round=current;
    }
    if(!coherent(f)){event(8);return 0;}event(11);return api.byte(stream,NULL,0);
}
unsigned char __cdecl fm08_uefa_picker_transport_one(void *stream,unsigned int flags,const void *comp,
    signed char *stage,signed char *round)
{
    picker_frame f={0};int mode,native,ordinal;signed char native_stage,native_round;unsigned char result=0;
    if(!configured||!stage||!round)return 0;
    event(12);
    f.parent=frame;
    __try{
        mode=enter(&f,comp,0);
        if(mode==0)result=api.one(stream,flags,comp,stage,round);
        else if(mode==1&&incoming(&f,*stage,&native)){
            native_stage=(signed char)native;native_round=*round;
            result=api.one(stream,flags,comp,&native_stage,&native_round);
            if(result){
                if(!coherent(&f)||!fm08_uefa_picker_to_view(&f.prepared.view,native_stage,&ordinal))result=0;
                else {*stage=(signed char)ordinal;*round=native_round;}
            }
        }
    }__finally{frame=f.parent;}
    if(!result)event(13);
    return result;
}
unsigned char __cdecl fm08_uefa_picker_transport_label(void *stream,unsigned int flags,const void *name,const void *parent)
{
    picker_frame *f=frame;const void *label=name;
    if(!configured)return 0;
    if(f&&f->mode==1&&f->row>=0&&parent==f->prepared.stage_owner){
        if(!coherent(f))return 0;
        if(name==f->prepared.originals[f->row]){
            label=f->prepared.labels[f->row];
            event(14);
        }
    }
    return api.label(stream,flags,label,parent);
}
unsigned char __fastcall fm08_uefa_picker_transport_name(void *database,void *unused,const void *name,void *stream)
{
    picker_frame *f=frame;const void *label=name;(void)unused;
    if(!configured)return 0;
    if(f&&f->mode==1&&f->row>=0){
        if(!coherent(f))return 0;
        if(name==f->prepared.originals[f->row]){
            label=f->prepared.labels[f->row];
            event(15);
        }
    }
    return api.name(database,NULL,label,stream);
}
unsigned char __fastcall fm08_uefa_picker_transport_echo(void *stream,void *unused,int stage)
{
    picker_frame *f=frame;int ordinal,value=(signed char)stage;(void)unused;
    if(!configured)return 0;
    if(f&&f->mode==1&&f->info_echo&&value!=-1){
        if(!coherent(f)||!fm08_uefa_picker_to_view(&f->prepared.view,value,&ordinal)){event(16);return 0;}
        return api.byte(stream,NULL,ordinal);
    }
    return api.byte(stream,NULL,stage);
}
void *__fastcall fm08_uefa_picker_transport_rules(const void *comp,void *unused,int stage,int round,int flag)
{
    picker_frame f={0};void *result=NULL;int mode,native=stage;(void)unused;
    if(!configured)return NULL;
    event(17);
    f.parent=frame;
    __try{
        mode=enter(&f,comp,0);
        if(mode>=0&&(!mode||incoming(&f,stage,&native)))result=api.rules(comp,NULL,native,round,flag);
    }__finally{frame=f.parent;}
    return result;
}
