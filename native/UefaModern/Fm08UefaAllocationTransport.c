#include "Fm08UefaAllocationTransport.h"
#include <windows.h>
#include <string.h>

typedef struct allocation_frame {
    struct allocation_frame *parent;
    fm08_uefa_allocation_prepared prepared;
    int mode,bad;
} allocation_frame;
static fm08_uefa_allocation_api api;
static int configured;
static __declspec(thread) allocation_frame *frame;

int __cdecl fm08_uefa_allocation_configure(const fm08_uefa_allocation_api *a)
{
    if(configured||!a||a->abi!=1||!a->prepare||!a->check||!a->mode||!a->stream
        ||!a->count||!a->text||!a->competition)return 0;
    api=*a;configured=1;return 1;
}
static int valid_prepared(const fm08_uefa_allocation_prepared *p)
{
    int i,j;fm08_uefa_allocation_row row;
    if(!p->epoch||!p->token||p->view.abi!=1||p->view.bytes!=sizeof p->view
        ||p->view.season<1901||p->view.season>2200||p->view.count<1
        ||p->view.count>FM08_UEFA_ALLOCATION_MAX_ASSOCIATIONS
        ||p->row_count!=p->view.count)return 0;
    for(i=0;i<p->row_count;++i){
        if(!p->rows[i]||!fm08_uefa_allocation_find(&p->view,p->nations[i],&row))return 0;
        for(j=0;j<i;++j)if(p->rows[i]==p->rows[j]||p->nations[i]==p->nations[j])return 0;
        for(j=0;j<3;++j)if(row.places[j][0]<0||row.places[j][1]<0
            ||row.places[j][0]+row.places[j][1]>127)return 0;
    }
    return 1;
}
static int coherent(const allocation_frame *f)
{return f&&f->mode==1&&!f->bad&&api.check(api.context,&f->prepared)==1;}
unsigned char __cdecl fm08_uefa_allocation_stream(void *stream,int mode,const void *filter)
{
    allocation_frame f={0};unsigned char result=0;
    if(!configured)return 0;
    f.parent=frame;frame=&f;
    __try{
        /* A nested club/stock request masks its parent's country projection.
         * Native year/coefficient/history serialization remains untouched. */
        if((unsigned char)mode==2){
            f.mode=api.prepare(api.context,&f.prepared);
            if(f.mode==1&&(!valid_prepared(&f.prepared)||!coherent(&f)))f.mode=-1;
        }
        if(f.mode>=0){
            result=api.stream(stream,mode,filter);
            if(f.mode==1&&!coherent(&f))result=0;
        }
    }__finally{frame=f.parent;}
    return result;
}
static unsigned char count(int cup,const void *row,const void *comp)
{
    allocation_frame *f=frame;fm08_uefa_allocation_row value;int i;
    if(!configured)return 0;
    if(!f||f->mode==0)return api.count(row,NULL,comp);
    if(coherent(f)){
        for(i=0;i<f->prepared.row_count;++i)if(f->prepared.rows[i]==row){
            if(fm08_uefa_allocation_find(&f->prepared.view,f->prepared.nations[i],&value))
                return (unsigned char)(value.places[cup][0]+value.places[cup][1]);
            break;
        }
    }
    f->bad=1;return 0; /* invalidates whole response; never a stock fallback */
}
unsigned char __fastcall fm08_uefa_allocation_cl(const void *row,void *unused,const void *comp)
{(void)unused;return count(0,row,comp);}
unsigned char __fastcall fm08_uefa_allocation_el(const void *row,void *unused,const void *comp)
{(void)unused;return count(1,row,comp);}
unsigned char __fastcall fm08_uefa_allocation_cf(const void *row,void *unused,const void *comp)
{(void)unused;return count(2,row,comp);}
void *__fastcall fm08_uefa_allocation_header(void *text,void *unused,const char *original,int flags)
{
    const char *label=original;(void)unused;
    if(!configured)return NULL;
    if(api.mode(api.context)==1){
        /* International abbreviations, confined to these three header sites.
         * Full native localized competition names remain in their tooltips. */
        if(original==(const char *)0x015755D8)label="UCL";
        else if(original==(const char *)0x0157559C)label="UEL";
        else if(original==(const char *)0x01575574)label="UECL";
    }
    return api.text(text,NULL,label,flags);
}
void *__fastcall fm08_uefa_allocation_hint_comp(void *database,void *unused,int uid)
{
    (void)unused;if(!configured)return NULL;
    if(uid==1301398&&api.mode(api.context)==1)uid=99000001;
    return api.competition(database,NULL,uid);
}
