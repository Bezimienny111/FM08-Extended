#include "Fm08UefaSummaryTransport.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char byte;
typedef struct {const void *team,*comp;signed char reason;byte padding[3];} native_entry;
typedef char summary_native_entry12[sizeof(native_entry)==12?1:-1];
typedef struct summary_frame {
    struct summary_frame *parent;fm08_uefa_summary_prepared prepared;
    byte panel[0xA8],summary[0x3C];
    const void *array_vtable[12];
    native_entry rows[FM08_UEFA_SUMMARY_ENTRIES+FM08_UEFA_SUMMARY_NOTICES+1];
    const native_entry *row_pointers[FM08_UEFA_SUMMARY_ENTRIES+FM08_UEFA_SUMMARY_NOTICES+1];
    int kinds[FM08_UEFA_SUMMARY_ENTRIES+FM08_UEFA_SUMMARY_NOTICES+1];
    int indexes[FM08_UEFA_SUMMARY_ENTRIES+FM08_UEFA_SUMMARY_NOTICES+1];
    int count,current,mode,failed;char label[256];
} summary_frame;
static fm08_uefa_summary_transport_api api;static int configured;
static __declspec(thread) summary_frame *frame;
volatile LONG fm08_uefa_summary_transport_events[8];
static void event(int n){InterlockedIncrement(&fm08_uefa_summary_transport_events[n]);}
static int coherent(const summary_frame *f)
{return f&&f->mode==1&&api.check(api.context,&f->prepared)==1;}
static int cup_valid(int cup){return cup==1301394||cup==1301396||cup==99000001;}
static int seed_valid(int cup,int seed,int missing)
{return cup_valid(cup)&&seed>=(missing?-1:0)&&seed<=(cup==1301394?7:cup==1301396?4:3);}
static const void *__fastcall row_at(const void *array,void *unused,int index)
{
    summary_frame *f=frame;(void)unused;
    if(!coherent(f)||array!=f->summary+0x2C||index<0||index>=f->count){if(f)f->failed=1;return NULL;}
    f->current=index;return f->row_pointers[index];
}
static const char *cup_name(int cup){return cup==1301394?"UCL":cup==1301396?"UEL":"UECL";}
static void route(char *out,size_t size,int cup,int seed,int polish)
{
    if(seed<0){strcpy_s(out,size,"-");return;}
    if(cup==1301394&&seed==8){sprintf_s(out,size,"UCL %s",polish?"runda wstepna":"preliminary");return;}
    if(cup!=99000001&&!seed){sprintf_s(out,size,"%s %s",cup_name(cup),polish?"faza ligowa":"league phase");return;}
    if(cup==1301394)sprintf_s(out,size,"UCL Q%d %s",seed<4?5-seed:8-seed,seed<4?"LP":"CH");
    else sprintf_s(out,size,"%s Q%d",cup_name(cup),cup==1301396?5-seed:4-seed);
}
static int append(summary_frame *f,int kind,int index,int team,const void *comp)
{
    native_entry *e;int at=f->count;
    if(at>=(int)(sizeof f->rows/sizeof f->rows[0])||!comp||!coherent(f))return 0;
    e=&f->rows[at];memset(e,0,sizeof *e);e->comp=comp;
    if(team){e->team=api.team(api.context,team);if(!e->team)return 0;}
    /* Neutral native reason selects the one scoped text site. Informational
     * rows have no TEAM reference and never enter database/save qualification. */
    f->kinds[at]=kind;f->indexes[at]=index;f->row_pointers[at]=e;++f->count;return 1;
}
static int prepare(summary_frame *f,const byte *panel)
{
    const byte *nation,*summary;int year,uid,mode,c,i,info=0;static const int cups[3]={1301394,1301396,99000001};
    mode=api.mode(api.context);if(mode!=1)return mode;
    if(!panel||*(const void *const *)panel!=api.panel_vtable)return -1;
    nation=*(const byte *const *)(panel+0x88);summary=*(const byte *const *)(panel+0x90);
    if(!nation||!summary||*(const void *const *)nation!=api.nation_vtable
        ||*(const void *const *)(summary+0x2C)!=api.source_array_vtable
        ||*(const void *const *)(summary+4)!=nation)return -1;
    year=*(const unsigned short *)summary;uid=*(const int *)(nation+0x14);
    if(year<1900||year>=2200||uid<=0)return -1;
    mode=api.prepare(api.context,year+1,uid,&f->prepared);if(mode!=1)return mode;
    if(f->prepared.country.season!=year+1||f->prepared.country.nation!=uid
        ||f->prepared.entry_count<0||f->prepared.entry_count>FM08_UEFA_SUMMARY_ENTRIES
        ||f->prepared.notice_count<0||f->prepared.notice_count>FM08_UEFA_SUMMARY_NOTICES
        ||!f->prepared.epoch||!f->prepared.token||!f->prepared.generation)return -1;
    f->mode=1;if(!coherent(f))return -1;
    for(i=0;i<f->prepared.entry_count;++i){const fm08_uefa_summary_entry *e=&f->prepared.entries[i];
        if(e->season!=year+1||e->nation!=uid||e->team<=0||!seed_valid(e->cup,e->seed,0))return -1;
    }
    for(i=0;i<f->prepared.notice_count;++i){const fm08_uefa_summary_notice *n=&f->prepared.notices[i];
        if(n->season!=year+1||n->nation!=uid||n->kind<1||n->kind>4||n->team<0
            ||!cup_valid(n->cup)||n->from_seed< -1||n->from_seed>8||n->to_seed< -1||n->to_seed>8
            ||((n->kind==2||n->kind==4)&&!n->team)
            ||(n->kind==2&&!cup_valid(n->detail1)))return -1;
    }
    memcpy(f->panel,panel,sizeof f->panel);memcpy(f->summary,summary,sizeof f->summary);
    for(c=0;c<3;++c){const void *comp=api.competition(api.context,cups[c]);
        for(i=0;i<f->prepared.entry_count;++i){const fm08_uefa_summary_entry *e=&f->prepared.entries[i];
            if(e->season!=year+1||e->nation!=uid)return -1;if(e->cup!=cups[c])continue;
            if(!info){if(!append(f,5,-1,0,comp))return -1;info=1;}
            if(!append(f,0,i,e->team,comp))return -1;
        }
        for(i=0;i<f->prepared.notice_count;++i){const fm08_uefa_summary_notice *n=&f->prepared.notices[i];
            if(n->season!=year+1||n->nation!=uid)return -1;if(n->cup!=cups[c])continue;
            if(!info){if(!append(f,5,-1,0,comp))return -1;info=1;}
            if(!append(f,n->kind,i,n->team,comp))return -1;
        }
    }
    if(f->count!=f->prepared.entry_count+f->prepared.notice_count+info||!coherent(f))return -1;
    f->array_vtable[11]=(const void *)row_at;
    *(const void **)(f->summary+0x2C)=f->array_vtable;
    *(const void **)(f->summary+0x30)=f->row_pointers;
    *(short *)(f->summary+0x34)=(short)f->count;*(short *)(f->summary+0x38)=(short)f->count;
    *(const void **)(f->panel+0x90)=f->summary;return 1;
}
int __cdecl fm08_uefa_summary_transport_configure(const fm08_uefa_summary_transport_api *a)
{
    if(configured||!a||a->abi!=1||!a->mode||!a->prepare||!a->check||!a->team||!a->competition
        ||!a->panel_vtable||!a->nation_vtable||!a->source_array_vtable||!a->render||!a->text)return 0;
    api=*a;configured=1;return 1;
}
int __fastcall fm08_uefa_summary_transport_render(const void *panel,void *unused)
{
    summary_frame f={0};int mode,result=0;(void)unused;
    if(!configured)return 0;f.parent=frame;f.current=-1;frame=&f;event(0);
    __try{
        mode=prepare(&f,panel);f.mode=mode;
        if(!mode){api.render(panel,NULL);result=1;event(1);}
        else if(mode==1){api.render(f.panel,NULL);result=coherent(&f)&&!f.failed;if(result)event(2);}
        if(!result)event(3);
    }__finally{frame=f.parent;}
    return result;
}
void *__fastcall fm08_uefa_summary_transport_text(void *receiver,void *unused,const char *text)
{
    summary_frame *f=frame;int kind,index,polish;char from[64],to[64];const fm08_uefa_summary_notice *n;
    (void)unused;if(!configured)return receiver;
    if(!f||f->mode!=1)return api.text(receiver,NULL,text);
    if(!coherent(f)||f->current<0||f->current>=f->count){f->failed=1;return api.text(receiver,NULL,"UEFA summary unavailable");}
    kind=f->kinds[f->current];index=f->indexes[f->current];polish=f->prepared.polish;
    if(!kind){const fm08_uefa_summary_entry *e=&f->prepared.entries[index];route(to,sizeof to,e->cup,e->seed,polish);
        sprintf_s(f->label,sizeof f->label,"<%%team#1-short> [%s]",to);
    }else if(kind==5)sprintf_s(f->label,sizeof f->label,polish?"Przydzial na sezon %d/%02d":"Allocation for season %d/%02d",
        f->prepared.country.season,(f->prepared.country.season+1)%100);
    else{
        n=&f->prepared.notices[index];route(from,sizeof from,n->cup,n->from_seed,polish);route(to,sizeof to,n->cup,n->to_seed,polish);
        if(kind==1)sprintf_s(f->label,sizeof f->label,polish?
            "EPS: +1 UCL (poprzedni sezon: miejsce %d; ranking 5-letni: miejsce %d)":
            "EPS: +1 UCL (previous season: %d; five-year rank: %d)",n->detail1,n->detail2);
        else if(kind==2)sprintf_s(f->label,sizeof f->label,polish?"Trofeum %s -> %s: <%%team#1-short>":
            "%s title -> %s: <%%team#1-short>",cup_name(n->detail1),cup_name(n->cup));
        else if(kind==3)sprintf_s(f->label,sizeof f->label,polish?"Zmiana przydzialu: %s -> %s":"Access adjustment: %s -> %s",from,to);
        else sprintf_s(f->label,sizeof f->label,polish?"Wolny los: <%%team#1-short> [%s -> %s]":"Bye: <%%team#1-short> [%s -> %s]",from,to);
    }
    event(4);return api.text(receiver,NULL,f->label);
}
