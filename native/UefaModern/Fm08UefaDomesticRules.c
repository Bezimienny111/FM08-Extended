#include "Fm08UefaDomesticRules.h"
#include <windows.h>
#include <string.h>
#include <stdio.h>
typedef unsigned char byte;
typedef struct rules_frame {struct rules_frame *parent;fm08_uefa_domestic_rules_prepared prepared;int mode,failed;} rules_frame;
static __declspec(thread) rules_frame *frame;
static fm08_uefa_domestic_rules_api api;static int configured;
volatile LONG fm08_uefa_domestic_rules_events[8];
static void event(int n){InterlockedIncrement(&fm08_uefa_domestic_rules_events[n]);}
static int coherent(const rules_frame *f){return f&&f->mode==1&&!f->failed&&api.check(api.context,&f->prepared)==1;}
int __cdecl fm08_uefa_domestic_rules_configure(const fm08_uefa_domestic_rules_api *a)
{
    if(configured||!a||a->abi!=1||!a->prepare||!a->check||!a->text_ready||!a->rules||!a->seed||!a->line||!a->format||!a->text||!a->ref)return 0;
    api=*a;configured=1;return 1;
}
unsigned char __fastcall fm08_uefa_domestic_seed_rules(const void *seed,void *unused,void *out,const void *stage)
{
    rules_frame *f=frame;(void)unused;if(!configured)return 0;
    if(f&&f->mode==1&&f->prepared.stage==stage){
        if(!coherent(f)){f->failed=1;return 0;}
        /* Only the old European-admission subsection is replaced; stock
         * domestic promotion/relegation/match rules keep their original writer. */
        event(2);return 1;
    }
    return api.seed(seed,NULL,out,stage);
}
unsigned char __fastcall fm08_uefa_domestic_rules(const void *stage,void *unused,void *out,int flag)
{
    rules_frame f={0};unsigned char result=0;int i;(void)unused;if(!configured)return 0;
    f.parent=frame;frame=&f;event(0);
    __try{
        f.mode=api.prepare(api.context,stage,&f.prepared);
        if(!f.mode){result=api.rules(stage,NULL,out,flag);event(1);}
        else if(f.mode==1&&out&&coherent(&f)&&f.prepared.stage==stage&&f.prepared.competition
            &&f.prepared.teams>0&&f.prepared.teams<=127){
            for(i=0;i<3;++i)if(!f.prepared.cups[i]||f.prepared.source.row.places[i]<0||f.prepared.source.row.places[i]>64)f.failed=1;
            if(coherent(&f))result=api.rules(stage,NULL,out,flag);
            for(i=0;result&&i<3;++i){int count=f.prepared.source.row.places[i];
                if(!coherent(&f)){result=0;break;}if(!count)continue;
                result=api.line((byte *)out+8,14,0,count-1,f.prepared.teams,f.prepared.cups[i],NULL,
                    FM08_UEFA_RULE_BASE_MARKER,FM08_UEFA_RULE_TEXT_TYPE,0,0,0);
            }
            if(result&&coherent(&f))result=api.line((byte *)out+8,14,0,0,f.prepared.teams,f.prepared.cups[0],NULL,
                FM08_UEFA_RULE_CONDITIONS_MARKER,FM08_UEFA_RULE_TEXT_TYPE,0,0,0);
            if(!coherent(&f))result=0;
            if(result)event(3);
        }
        if(!result)event(4);
    }__finally{frame=f.parent;}
    return result;
}
unsigned int __fastcall fm08_uefa_domestic_rule_text(const void *item,void *unused,void *out)
{
    const byte *p=item,*comp;int polish,count,marker;char text[240];(void)unused;
    if(!configured||!p)return 0;
    if(p[0]!=14||p[0x624]!=FM08_UEFA_RULE_TEXT_TYPE)return api.format(item,NULL,out);
    marker=p[0x60D];comp=*(const byte *const *)(p+0x5F8);count=(signed char)p[0x5F5]+1;
    if(!out||p[0x5F4]||count<1||count>64||!comp
        ||(marker!=FM08_UEFA_RULE_BASE_MARKER&&marker!=FM08_UEFA_RULE_CONDITIONS_MARKER)
        ||!api.text_ready(api.context,comp,&polish)){event(6);return 0;}
    if(marker==FM08_UEFA_RULE_BASE_MARKER){
        sprintf_s(text,sizeof text,polish?"Podstawowy przydzial wedlug rankingu federacji: %d miejsc - <%%comp#1-short>":
            "Base allocation by association ranking: %d places - <%%comp#1-short>",count);
    }else{
        if(count!=1){event(6);return 0;}
        strcpy_s(text,sizeof text,polish?
            "Ostateczny przydzial zalezy od EPS, zdobywcow europejskich trofeow i pucharow krajowych. Faktyczne kluby: podsumowanie zakonczonego sezonu.":
            "Final allocation depends on EPS, European titleholders and domestic cup winners. Actual clubs: completed season summary.");
    }
    if(!api.text(out,NULL,text)){event(6);return 0;}
    if(marker==FM08_UEFA_RULE_BASE_MARKER)api.ref(out,NULL,1,comp+0x10,0,0,0);
    if(!api.text_ready(api.context,comp,&polish)){event(6);return 0;}
    event(5);return 1;
}
