#include "Fm08UefaPhaseDisplay.h"
#include <windows.h>
#include <string.h>

typedef unsigned char byte;
typedef struct phase_frame {
    struct phase_frame *parent;
    fm08_uefa_picker_prepared prepared;
    const void *stage,*settings;void *stream;
    int mode,in_settings,zone_index,flags_seen,failed;
} phase_frame;
static fm08_uefa_phase_display_api api;
static int configured;
static __declspec(thread) phase_frame *frame;
/* No sporting reader consumes these diagnostics. */
volatile LONG fm08_uefa_phase_display_events[8];
static void event(int n){InterlockedIncrement(&fm08_uefa_phase_display_events[n]);}
static const byte *league_stage(const fm08_uefa_picker_prepared *p)
{
    int i;
    for(i=0;i<p->view.count;++i)if(p->view.rows[i].native_stage==0)return p->stages[i];
    return NULL;
}
unsigned int __fastcall fm08_uefa_phase_display_style_key(const void *stage,void *unused,unsigned int key)
{
    const byte *s=stage,*settings,*canonical;const void *parent;fm08_uefa_picker_prepared p={0};(void)unused;
    if(!configured||!s||(key!=0x70726F6Du&&key!=0x7470706Fu))return key;
    __try{
        parent=*(const void *const *)(s+0x30);
        if(api.prepare(api.context,parent,&p)!=1)return key;
        canonical=league_stage(&p);
        if(!canonical&&p.native_archive&&api.prepare(api.context,p.native_archive,&p)==1)
            canonical=league_stage(&p);
        /* Client stage is a deserialized copy, NOT the canonical server stage.
         * Require the authenticated parent/class and our emitted phase shape.
         * Native domestic stages and original canonical settings never match. */
        if(!canonical||canonical==s||!*(const void *const *)s
            ||*(const void *const *)s!=*(const void *const *)canonical
            ||(parent!=p.competition&&parent!=p.stage_owner)||s[0x38]!=36)return key;
        settings=*(const byte *const *)(s+0x3C);
        if(!settings||*(const unsigned int *)(settings+0x14)!=0x00001008u
            ||(*(const unsigned int *)(settings+0xC)&0x101u)||!api.check(api.context,&p))return key;
        event(7);return key==0x70726F6Du?0x7470706Fu:0x70726F6Du;
    }__except(EXCEPTION_EXECUTE_HANDLER){return key;}
}
void __declspec(naked) fm08_uefa_phase_display_style(void)
{
    __asm {
        push ecx
        push edx
        push dword ptr [esp+12]
        mov ecx,dword ptr [ebp+8]
        xor edx,edx
        call fm08_uefa_phase_display_style_key
        pop edx
        pop ecx
        mov dword ptr [esp+4],eax
        push dword ptr [esp+8]
        push dword ptr [esp+8]
        call dword ptr [edx+4]
        mov edx,dword ptr [esi]
        ret 8
    }
}
static int coherent(phase_frame *f)
{return f&&f->mode==1&&api.check(api.context,&f->prepared)==1;}
static int enter(phase_frame *f,const void *stage)
{
    const byte *s=stage;int i,mode;
    memset(f,0,sizeof *f);f->parent=frame;f->stage=stage;frame=f;
    if(!s)return f->mode=-1;
    mode=api.prepare_stage(api.context,stage,&f->prepared);
    if(mode!=1)return f->mode=mode;
    for(i=0;i<f->prepared.view.count;++i)if(f->prepared.stages[i]==stage){
        if(f->prepared.view.rows[i].native_stage!=0)return f->mode=0;
        if(s[0x18]||s[0x38]!=36||!*(const void *const *)(s+0x3C))return f->mode=-1;
        f->settings=*(const void *const *)(s+0x3C);f->mode=1;
        return coherent(f)?1:(f->mode=-1);
    }
    return f->mode=-1;
}
int __cdecl fm08_uefa_phase_display_configure(const fm08_uefa_phase_display_api *a)
{
    if(configured||!a||a->abi!=1||!a->prepare||!a->prepare_stage||!a->check||!a->table||!a->settings
        ||!a->rules||!a->byte||!a->dword||!a->line)return 0;
    api=*a;configured=1;return 1;
}
unsigned char __fastcall fm08_uefa_phase_display_table(const void *stage,void *unused,void *stream)
{
    phase_frame f={0};unsigned char result=0;int mode;(void)unused;
    if(!configured)return 0;f.parent=frame;event(0);
    __try{
        mode=enter(&f,stage);
        if(mode>=0){
            f.stream=stream;result=api.table(stage,NULL,stream);
            if(mode==1&&(!coherent(&f)||f.failed||f.zone_index!=4||f.flags_seen!=1))result=0;
        }
        if(mode==1&&result)event(1);else if(mode<0||!result)event(2);
    }__finally{frame=f.parent;}
    return result;
}
unsigned char __fastcall fm08_uefa_phase_display_settings(const void *settings,void *unused,void *stream)
{
    phase_frame *f=frame;int active=0,previous=0;unsigned char result=0;(void)unused;
    if(!configured)return 0;
    if(f){previous=f->in_settings;f->in_settings=0;}
    __try{
        if(f&&f->mode==1&&settings==f->settings&&stream==f->stream){
            if(!coherent(f)||previous||f->zone_index||f->flags_seen){f->failed=1;return 0;}
            active=1;f->in_settings=1;
        }
        result=api.settings(settings,NULL,stream);
        if(active&&(!coherent(f)||f->failed||f->zone_index!=4||f->flags_seen!=1))result=0;
    }__finally{if(f)f->in_settings=previous;}
    return result;
}
unsigned char __fastcall fm08_uefa_phase_display_zone(void *stream,void *unused,unsigned int value)
{
    static const unsigned int zones[4]={8,16,0,0};phase_frame *f=frame;(void)unused;
    if(!configured)return 0;
    if(f&&f->in_settings&&f->mode==1){
        if(stream!=f->stream||!coherent(f)||f->zone_index>=4){f->failed=1;return 0;}
        value=zones[f->zone_index++];
    }
    return api.byte(stream,NULL,value);
}
unsigned char __fastcall fm08_uefa_phase_display_flags(void *stream,void *unused,unsigned int value)
{
    phase_frame *f=frame;(void)unused;
    if(!configured)return 0;
    if(f&&f->in_settings&&f->mode==1){
        if(stream!=f->stream||!coherent(f)||f->flags_seen++){f->failed=1;return 0;}
        /* Client rendering only: enable ranges, do not paint first place as a
         * domestic champion. Every other serialized flag is unchanged. */
        value&=~0x101u;
    }
    return api.dword(stream,NULL,value);
}
static unsigned char __fastcall target_kind(const void *target,void *unused)
{(void)target;(void)unused;return 10;}
static const void *name(const fm08_uefa_picker_prepared *p,int uid)
{
    const byte *const *names=p->native_name_data;const void *found=NULL;int i;
    if(!names||p->native_name_count<199||p->native_name_count>4096)return NULL;
    for(i=0;i<p->native_name_count;++i)if(names[i]&&*(const int *)(names[i]+0x14)==uid){
        if(found)return NULL;found=names[i];
        if(*(const int *)(names[i]+0x18)!=i)return NULL;
    }
    return found;
}
unsigned char __fastcall fm08_uefa_phase_display_rules(const void *stage,void *unused,void *out,int flag)
{
    phase_frame f={0};int mode,i;unsigned char result=0;const void *targets[2];
    const void *vtable[3]={NULL,NULL,(const void *)target_kind};
    const void *target[6]={vtable,NULL,NULL,NULL,NULL,NULL};(void)unused;
    if(!configured)return 0;f.parent=frame;event(3);
    __try{
        mode=enter(&f,stage);
        if(mode==0)result=api.rules(stage,NULL,out,flag);
        else if(mode==1&&out){
            const byte *settings=f.settings;
            /* Stock would emit its own qualification lines if native ranges or
             * fate rows were introduced later. Refuse that incompatible shape
             * rather than append duplicate/conflicting advancement rules. */
            if(settings[0x14]||settings[0x15]||settings[0x16]||settings[0x17]||settings[0xC8]){
                event(6);return 0;
            }
            /* Resolve both future round NAMEs before emitting anything; the
             * round stage need not exist yet in an early-season career. */
            targets[0]=name(&f.prepared,188);targets[1]=name(&f.prepared,187);
            if(targets[0]&&targets[1]&&coherent(&f)){
                result=api.rules(stage,NULL,out,flag);
                for(i=0;result&&i<2;++i){
                    if(!coherent(&f)){result=0;break;}
                    target[5]=targets[i];
                    result=api.line((byte *)out+8,14,i?8:0,i?23:7,36,f.prepared.competition,target,0,2,0,0,0);
                }
                if(!coherent(&f))result=0;
            }
        }
        if(mode==1&&result)event(4);else if(mode<0||!result)event(5);
    }__finally{frame=f.parent;}
    return result;
}
