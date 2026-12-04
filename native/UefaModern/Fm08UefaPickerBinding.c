#include "Fm08UefaPickerBinding.h"
#include "Fm08UefaPickerLabels.h"
#include <windows.h>
#include <string.h>

typedef unsigned char byte;
typedef char picker_binding_x86[sizeof(void *)==4?1:-1];
static int supported(int uid){return uid==1301394||uid==1301396||uid==99000001;}
static int api_valid(const fm08_uefa_picker_binding_api *a)
{return a&&a->abi==1&&a->snapshot&&a->competition_vtable&&a->stage_array_vtable
    &&a->league_vtable&&a->cup_vtable&&a->name_array_vtable&&a->name_vtable;}
static int names_valid(const fm08_uefa_picker_binding_api *a,const byte *names)
{
    const byte *const *data;int count,capacity,i,uid,aliases[14]={0};
    if(!names||*(const void *const *)names!=a->name_array_vtable)return -1;
    data=*(const byte *const *const *)(names+4);count=*(const int *)(names+8);capacity=*(const int *)(names+12);
    if(!data||count<185||count>4096||capacity<count||capacity>4096)return -1;
    for(i=0;i<count;++i){
        if(!data[i]||*(const void *const *)data[i]!=a->name_vtable||*(const int *)(data[i]+0x18)!=i)return -1;
        uid=*(const int *)(data[i]+0x14);if(uid<=0)return -1;
        if(uid>=186&&uid<=199&&++aliases[uid-186]!=1)return -1;
    }
    if(count==185){for(i=0;i<14;++i)if(aliases[i])return -1;return 0;}
    for(i=0;i<14;++i)if(aliases[i]!=1)return -1;
    return 1;
}
static const void *original_name(const fm08_uefa_picker_binding_api *a,const byte *stage,int slot)
{
    const byte *settings,*round;const void *vt=*(const void *const *)stage;
    if(slot==0){
        if(vt!=a->league_vtable)return NULL;
        settings=*(const byte *const *)(stage+0x3C);return settings?*(const void *const *)(settings+4):NULL;
    }
    if(vt!=a->cup_vtable)return NULL;
    settings=*(const byte *const *)(stage+0x34);
    if(!settings||(signed char)settings[0x14]!=1||!*(const void *const *)(settings+0x10))return NULL;
    round=**(const byte *const *const *)(settings+0x10);
    return round?*(const void *const *)(round+0x1C):NULL;
}
static int check_core(const fm08_uefa_picker_binding_api *a,const fm08_uefa_picker_prepared *p)
{
    fm08_uefa_picker_binding_snapshot s={0};const byte *comp,*names;const byte *const *stages;
    int i,n,allocated=0;
    if(!api_valid(a)||!p||!supported(p->view.competition_uid)||!p->epoch||!p->token||!p->competition
        ||p->view.count<1||p->view.count>FM08_UEFA_PICKER_MAX||p->native_stage_slots<1
        ||p->native_stage_slots>(p->view.competition_uid==1301396?11:13)
        ||p->native_name_count<199||p->native_name_count>4096
        ||p->native_name_capacity<p->native_name_count||p->native_name_capacity>4096
        ||!p->native_name_data||!p->native_stage_data)return 0;
    if(a->snapshot(a->context,p->view.competition_uid,&s)!=1||s.epoch!=p->epoch||s.token!=p->token
        ||s.current!=p->native_current||s.archive!=p->native_archive||s.names!=p->native_names)return 0;
    comp=p->competition;names=s.names;
    if(!s.current||*(const void *const *)s.current!=a->competition_vtable
        ||*(const int *)((const byte *)s.current+0x14)!=p->view.competition_uid
        ||*(const unsigned short *)((const byte *)s.current+0xD8)!=p->current_year)return 0;
    if(comp!=s.current&&(comp!=s.archive||p->native_year>=p->current_year))return 0;
    if(p->stage_owner!=comp&&p->stage_owner!=s.current)return 0;
    if(*(const void *const *)comp!=a->competition_vtable||*(const int *)(comp+0x14)!=p->view.competition_uid
        ||*(const unsigned short *)(comp+0xD8)!=p->native_year
        ||comp[0xE9]!=(p->view.competition_uid==1301394?21:22)
        ||*(const void *const *)(comp+0xCC)!=a->stage_array_vtable
        ||(signed char)comp[0xD4]!=p->native_stage_slots
        ||*(const void *const *)(comp+0xD0)!=p->native_stage_data)return 0;
    if(!names||*(const void *const *)names!=a->name_array_vtable
        ||*(const void *const *)(names+4)!=p->native_name_data||*(const int *)(names+8)!=p->native_name_count
        ||*(const int *)(names+12)!=p->native_name_capacity)return 0;
    stages=p->native_stage_data;
    for(i=0;i<p->native_stage_slots;++i)if(stages[i])++allocated;
    if(allocated!=p->view.count)return 0;
    for(i=0;i<p->view.count;++i){
        const byte *stage=p->stages[i],*name=p->labels[i],*original=p->originals[i];
        if(!fm08_uefa_picker_to_native(&p->view,i,&n)||n>=p->native_stage_slots||!stage||stages[n]!=stage
            ||*(const void *const *)stage!=(n==0?a->league_vtable:a->cup_vtable)||(signed char)stage[0x18]!=n
            ||*(const void *const *)(stage+0x30)!=p->stage_owner||original_name(a,stage,n)!=original||!original||!name)return 0;
        if(*(const void *const *)name!=a->name_vtable||*(const int *)(name+0x14)!=p->view.rows[i].display_name_uid
            ||*(const void *const *)original!=a->name_vtable||*(const int *)(original+0x14)!=p->view.rows[i].native_name_uid)return 0;
        n=*(const int *)(name+0x18);
        if(n<0||n>=p->native_name_count||((const void *const *)p->native_name_data)[n]!=name)return 0;
        n=*(const int *)(original+0x18);
        if(n<0||n>=p->native_name_count||((const void *const *)p->native_name_data)[n]!=original)return 0;
    }
    return 1;
}
static int __cdecl label_ready(void *context,const void *comp,const void *stage)
{
    const fm08_uefa_picker_prepared *p=((const void **)context)[1];
    const fm08_uefa_picker_binding_api *a=((const void **)context)[0];
    fm08_uefa_picker_binding_snapshot s={0};(void)stage;
    return comp==p->stage_owner&&a->snapshot(a->context,p->view.competition_uid,&s)==1
        &&s.epoch==p->epoch&&s.token==p->token&&s.current==p->native_current
        &&s.archive==p->native_archive&&s.names==p->native_names;
}
static int prepare_core(const fm08_uefa_picker_binding_api *a,const byte *comp,fm08_uefa_picker_prepared *out)
{
    fm08_uefa_picker_binding_snapshot s={0};fm08_uefa_picker_prepared p;
    fm08_uefa_picker_input input[FM08_UEFA_PICKER_MAX];fm08_uefa_picker_label_api labels;
    const byte *const *stages;const void *label_context[2];int uid,mode,i,n=0,slot,limit;
    if(!api_valid(a)||!comp||!out)return -1;
    uid=*(const int *)(comp+0x14);if(!supported(uid))return 0;
    mode=a->snapshot(a->context,uid,&s);if(mode!=1)return mode==0?0:-1;
    if(!s.epoch||!s.token||!s.current||*(const void *const *)comp!=a->competition_vtable
        ||*(const void *const *)s.current!=a->competition_vtable
        ||*(const int *)((const byte *)s.current+0x14)!=uid)return -1;
    memset(&p,0,sizeof p);p.competition=comp;p.epoch=s.epoch;p.token=s.token;
    p.native_current=s.current;p.native_archive=s.archive;p.native_names=s.names;
    p.native_year=*(const unsigned short *)(comp+0xD8);
    p.current_year=*(const unsigned short *)((const byte *)s.current+0xD8);
    if(p.native_year<1900||p.current_year<1900||p.current_year>2200
        ||(comp!=s.current&&(comp!=s.archive||p.native_year>=p.current_year)))return -1;
    mode=names_valid(a,s.names);if(mode!=1)return mode; /* frozen185 -> untouched stock */
    p.native_name_data=*(const void *const *)((const byte *)s.names+4);
    p.native_name_count=*(const int *)((const byte *)s.names+8);
    p.native_name_capacity=*(const int *)((const byte *)s.names+12);
    limit=uid==1301396?11:13;p.native_stage_slots=(signed char)comp[0xD4];
    if(comp[0xE9]!=(uid==1301394?21:22)||*(const void *const *)(comp+0xCC)!=a->stage_array_vtable
        ||p.native_stage_slots<1||p.native_stage_slots>limit||!*(const void *const *)(comp+0xD0))return -1;
    stages=*(const byte *const *const *)(comp+0xD0);p.native_stage_data=stages;
    for(i=0;i<p.native_stage_slots;++i)if(stages[i]){
        /* Stages in FM's loaded archive can still identify the live COMP. */
        const void *owner=*(const void *const *)(stages[i]+0x30);
        if((owner!=comp&&owner!=s.current)||(n&&owner!=p.stage_owner))return -1;
        p.stage_owner=owner;
        if(!fm08_uefa_picker_slot(uid,i,&input[n]))return -1;++n;
    }
    if(!fm08_uefa_picker_build(uid,input,n,&p.view))return -1;
    label_context[0]=a;label_context[1]=&p;
    memset(&labels,0,sizeof labels);labels.abi=1;labels.names=s.names;labels.name_vtable=a->name_vtable;
    labels.array_vtable=a->name_array_vtable;labels.competition=p.stage_owner;labels.context=label_context;labels.ready=label_ready;
    for(i=0;i<p.view.count;++i){
        slot=p.view.rows[i].native_stage;p.stages[i]=stages[slot];p.originals[i]=original_name(a,stages[slot],slot);
        labels.stage_vtable=slot==0?a->league_vtable:a->cup_vtable;
        if(!p.originals[i]||fm08_uefa_picker_label(&p.view,i,p.stages[i],p.originals[i],p.stage_owner,&labels,&p.labels[i])!=1)return -1;
    }
    if(!check_core(a,&p))return -1;*out=p;return 1;
}
int __cdecl fm08_uefa_picker_binding_prepare(void *context,const void *comp,fm08_uefa_picker_prepared *out)
{
    __try{return prepare_core(context,comp,out);}
    __except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
static int owns_slot(const fm08_uefa_picker_binding_api *a,const byte *comp,const byte *stage)
{
    const byte *const *stages;int slot=(signed char)stage[0x18],count;
    if(!comp||*(const void *const *)comp!=a->competition_vtable
        ||*(const void *const *)(comp+0xCC)!=a->stage_array_vtable)return 0;
    count=(signed char)comp[0xD4];stages=*(const byte *const *const *)(comp+0xD0);
    return stages&&count<=FM08_UEFA_PICKER_MAX&&slot>=0&&slot<count&&stages[slot]==stage;
}
int __cdecl fm08_uefa_picker_binding_prepare_stage(void *context,const void *stage,fm08_uefa_picker_prepared *out)
{
    const fm08_uefa_picker_binding_api *a=context;
    fm08_uefa_picker_binding_snapshot s={0};
    const byte *row=stage,*parent,*comp;
    fm08_uefa_picker_prepared p;
    int uid,mode,ordinal;
    __try{
        if(!api_valid(a)||!row||!out)return -1;
        parent=*(const byte *const *)(row+0x30);
        if(!parent)return -1;
        uid=*(const int *)(parent+0x14);if(!supported(uid))return 0;
        mode=a->snapshot(a->context,uid,&s);if(mode!=1)return mode==0?0:-1;
        if(parent==s.current&&owns_slot(a,s.current,row))comp=s.current;
        else if((parent==s.current||parent==s.archive)&&owns_slot(a,s.archive,row))comp=s.archive;
        else return -1;
        mode=prepare_core(a,comp,&p);
        if(mode!=1)return mode;
        if(p.stage_owner!=parent||!fm08_uefa_picker_to_view(&p.view,(signed char)row[0x18],&ordinal)
            ||p.stages[ordinal]!=row)return -1;
        *out=p;return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
int __cdecl fm08_uefa_picker_binding_check(void *context,const fm08_uefa_picker_prepared *p)
{
    __try{return check_core(context,p);}
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
