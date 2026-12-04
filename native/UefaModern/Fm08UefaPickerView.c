#include "Fm08UefaPickerView.h"
#include <string.h>

typedef struct { char key[5]; int order,round,path; } picker_spec;
/* Native indices stay in their original positions. Order is a VIEW sort key.
 * Path disambiguation is retained independently of native STAGE_NAME values;
 * no new NAME UID/index is allocated or substituted here. */
static const picker_spec common[]={
    {"leag",100,0,0},{"play",110,0,0},{"r16x",120,0,0},
    {"qfin",130,0,0},{"sfin",140,0,0},{"finl",150,0,0}
};
static const picker_spec cl[]={
    {"c1ch",10,1,1},{"c2ch",20,2,1},{"c3ch",30,3,1},{"c4ch",40,4,1},
    {"c2lg",21,2,2},{"c3lg",31,3,2},{"c4lg",41,4,2}
};
static const picker_spec el[]={
    {"e1mn",11,1,2},{"e2mn",21,2,2},{"e3mn",31,3,2},{"e3ch",30,3,1},{"e4mn",41,4,2}
};
static const picker_spec cf[]={
    {"f1mn",11,1,2},{"f2mn",21,2,2},{"f3mn",31,3,2},{"f4mn",41,4,2},
    {"f2ch",20,2,1},{"f3ch",30,3,1},{"f4ch",40,4,1}
};
static const picker_spec *profile(int uid,int *n)
{
    switch(uid){
    case 1301394:*n=7;return cl;
    case 1301396:*n=5;return el;
    case 99000001:*n=7;return cf;
    default:return NULL;
    }
}
static const picker_spec *at(const picker_spec *q,int n,int stage)
{return stage<0||stage>=6+n?NULL:stage<6?&common[stage]:&q[stage-6];}
static int alias_uid(int uid,int native_stage,const picker_spec *s)
{
    static const int base[]={186,187,188,17,18,20};
    if(native_stage<6)return base[native_stage];
    if(s->round==1)return s->path==1?189:190;
    return 191+(s->round-2)*3+(s->path==1?0:uid==1301394?1:2);
}
static int native_name_uid(int uid,int stage,const picker_spec *s)
{
    static const int base[]={145,21,164,17,18,20};
    if(stage<6)return base[stage];
    if(uid==1301396&&s->round<3)return s->round==1?149:150;
    return s->round==4?6:29+s->round;
}
int __cdecl fm08_uefa_picker_slot(int uid,int stage,fm08_uefa_picker_input *out)
{
    const picker_spec *q,*s;fm08_uefa_picker_input value;int n=0;
    if(!out||(q=profile(uid,&n))==NULL||(s=at(q,n,stage))==NULL)return 0;
    value.native_stage=stage;memcpy(value.key,s->key,5);*out=value;return 1;
}
static int validate(const fm08_uefa_picker_view *v)
{
    const picker_spec *q,*s;int i,j,n=0,previous=-1;
    if(!v||(q=profile(v->competition_uid,&n))==NULL||v->count<1||v->count>6+n)return 0;
    for(i=0;i<v->count;++i){
        s=at(q,n,v->rows[i].native_stage);
        if(!s||memcmp(v->rows[i].key,s->key,5)||v->rows[i].qualifying_round!=s->round
            ||v->rows[i].path!=s->path||v->rows[i].display_name_uid!=alias_uid(v->competition_uid,v->rows[i].native_stage,s)
            ||v->rows[i].native_name_uid!=native_name_uid(v->competition_uid,v->rows[i].native_stage,s)
            ||s->order<=previous)return 0;
        previous=s->order;
        for(j=0;j<i;++j)if(v->rows[j].native_stage==v->rows[i].native_stage)return 0;
    }
    return 1;
}
int __cdecl fm08_uefa_picker_build(int uid,const fm08_uefa_picker_input *stages,int count,fm08_uefa_picker_view *out)
{
    fm08_uefa_picker_view v;const picker_spec *q,*s;int n=0,i,j,orders[FM08_UEFA_PICKER_MAX];
    if(!out||!stages||(q=profile(uid,&n))==NULL||count<1||count>6+n)return 0;
    memset(&v,0,sizeof v);v.competition_uid=uid;v.count=count;
    for(i=0;i<count;++i){
        s=at(q,n,stages[i].native_stage);
        if(!s||memcmp(s->key,stages[i].key,5))return 0;
        for(j=0;j<i;++j)if(stages[j].native_stage==stages[i].native_stage)return 0;
        v.rows[i].native_stage=stages[i].native_stage;v.rows[i].qualifying_round=s->round;
        v.rows[i].path=s->path;v.rows[i].display_name_uid=alias_uid(uid,stages[i].native_stage,s);
        v.rows[i].native_name_uid=native_name_uid(uid,stages[i].native_stage,s);
        memcpy(v.rows[i].key,s->key,5);orders[i]=s->order;
    }
    for(i=1;i<count;++i){fm08_uefa_picker_row row=v.rows[i];int order=orders[i];
        for(j=i;j>0&&orders[j-1]>order;--j){v.rows[j]=v.rows[j-1];orders[j]=orders[j-1];}
        v.rows[j]=row;orders[j]=order;
    }
    if(!validate(&v))return 0;*out=v;return 1;
}
int __cdecl fm08_uefa_picker_to_native(const fm08_uefa_picker_view *v,int view_stage,int *out)
{
    if(!out||!validate(v)||view_stage<0||view_stage>=v->count)return 0;
    *out=v->rows[view_stage].native_stage;return 1;
}
int __cdecl fm08_uefa_picker_to_view(const fm08_uefa_picker_view *v,int native_stage,int *out)
{
    int i;if(!out||!validate(v)||native_stage<0)return 0;
    for(i=0;i<v->count;++i)if(v->rows[i].native_stage==native_stage){*out=i;return 1;}
    return 0;
}
