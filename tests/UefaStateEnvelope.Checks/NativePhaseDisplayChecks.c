#include "Fm08UefaPhaseDisplay.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char byte;
typedef struct {unsigned int flags;int count;unsigned int zones[8];} stream_data;
static int checks,mode=1,bad,epoch=3,nest,skip_zone,extra_zone,change_epoch,wrong_stream,fail_byte,fail_stock;
static int table_calls,rule_calls,line_calls,current_cup;
static byte comps[3][0x100],stages[3][0x48],other[3][0x48],settings[3][0xD0],names[199][0x20];
static const void *name_data[199];
static fm08_uefa_picker_prepared prepared[3],archive_prepared;
static byte archive_comp[0x100],archive_stage[0x48];
static unsigned int seen_style_key,seen_style_edx,seen_style_result;
static void *__fastcall style_get(void *receiver,void *unused,unsigned int key,void *out)
{(void)receiver;(void)unused;*(unsigned int *)out=key;seen_style_key=key;return (void *)0x2468;}
#pragma warning(push)
#pragma warning(disable:4100) /* exact EBP stack coordinates exercised below */
static void __declspec(naked) invoke_style(void *stage,void *owner,unsigned int key,void *out)
{
    __asm {
        push ebp
        mov ebp,esp
        push esi
        mov esi,dword ptr [ebp+12]
        push dword ptr [ebp+20]
        push dword ptr [ebp+16]
        mov ecx,esi
        mov edx,dword ptr [esi]
        call fm08_uefa_phase_display_style
        mov seen_style_edx,edx
        mov seen_style_result,eax
        pop esi
        pop ebp
        ret
    }
}
#pragma warning(pop)
static void need(int yes,const char *why){++checks;if(!yes){fprintf(stderr,"FAIL %s\n",why);exit(1);}}
static int __cdecl prepare(void *context,const void *comp,fm08_uefa_picker_prepared *out)
{
    int i;(void)context;if(mode!=1)return mode;
    if(comp==archive_comp){*out=archive_prepared;out->epoch=(unsigned int)epoch;return bad?-1:1;}
    for(i=0;i<3;++i)if(comp==comps[i]){*out=prepared[i];out->epoch=(unsigned int)epoch;return bad?-1:1;}
    return 0;
}
static int __cdecl prepare_stage(void *context,const void *stage,fm08_uefa_picker_prepared *out)
{
    if(stage==archive_stage)return prepare(context,archive_comp,out);
    return prepare(context,*(const void *const *)((const byte *)stage+0x30),out);
}
static int __cdecl check(void *context,const fm08_uefa_picker_prepared *p)
{(void)context;return mode==1&&p->epoch==(unsigned int)epoch&&!bad;}
static unsigned char __fastcall put_byte(void *out,void *unused,unsigned int value)
{
    stream_data *s=out;(void)unused;
    need(s&&s->count<8,"bounded serializer writes");s->zones[s->count++]=value;
    return fail_byte?0:1;
}
static unsigned char __fastcall put_dword(void *out,void *unused,unsigned int value)
{(void)unused;((stream_data *)out)->flags=value;return 1;}
static unsigned char __fastcall stock_settings(const void *config,void *unused,void *out)
{
    const byte *s=config;stream_data dummy={0};int i,count=skip_zone?3:extra_zone?5:4;unsigned char ok=1;(void)unused;
    if(!fm08_uefa_phase_display_flags(out,NULL,*(const unsigned int *)(s+0xC)))ok=0;
    for(i=0;i<count;++i){
        if(change_epoch&&i==1)++epoch;
        if(!fm08_uefa_phase_display_zone(wrong_stream?&dummy:out,NULL,s[0x14+i]))ok=0;
    }
    return ok;
}
static unsigned char __fastcall stock_table(const void *stage,void *unused,void *out)
{
    const byte *s=stage;stream_data nested={0};unsigned char result;(void)unused;++table_calls;
    if(nest){
        nest=0;need(fm08_uefa_phase_display_table(other[current_cup],NULL,&nested)==1,"nested non-phase call succeeds");
        need(nested.flags==0xAF01&&nested.zones[0]==2&&nested.zones[1]==3,"nested call masks parent projection");
    }
    result=fm08_uefa_phase_display_settings(*(const void *const *)(s+0x3C),NULL,out);
    return fail_stock?0:result;
}
static unsigned char __fastcall stock_rules(const void *stage,void *unused,void *out,int flag)
{(void)stage;(void)unused;(void)out;need(flag==17,"rules second stack argument preserved");++rule_calls;return fail_stock?0:1;}
static unsigned char __cdecl line(void *out,int kind,int from,int to,int teams,const void *comp,const void *target,
    int value,int type,int cup,int leaguecup,int flag)
{
    const void *const *t=target;const void *const *vt=t[0];
    int uid=*(const int *)((const byte *)t[5]+0x14);(void)out;
    need(kind==14&&teams==36&&comp==comps[current_cup],"qualification record identifies phase and parent");
    need(((unsigned char (__fastcall *)(const void *,void *))vt[2])(target,NULL)==10,"native target kind ABI");
    need(!value&&type==2&&!cup&&!leaguecup&&!flag,"display-only line has no fate/cup flags");
    if(line_calls%2==0)need(from==0&&to==7&&uid==188,"positions1-8 point to R16 NAME188");
    else need(from==8&&to==23&&uid==187,"positions9-24 point to playoff NAME187");
    ++line_calls;return 1;
}
static void init(void)
{
    int i,c;static const int uids[3]={1301394,1301396,99000001};
    for(i=0;i<199;++i){*(int *)(names[i]+0x14)=i+1;*(int *)(names[i]+0x18)=i;name_data[i]=names[i];}
    for(c=0;c<3;++c){
        *(const void **)stages[c]=(const void *)0x1234;
        *(int *)(comps[c]+0x14)=uids[c];
        *(const void **)(stages[c]+0x30)=comps[c];*(const void **)(stages[c]+0x3C)=settings[c];stages[c][0x38]=36;
        memcpy(other[c],stages[c],sizeof stages[c]);other[c][0x18]=6;
        *(unsigned int *)(settings[c]+0xC)=0xAF01;settings[c][0x14]=2;settings[c][0x15]=3;settings[c][0x16]=4;settings[c][0x17]=5;
        prepared[c].view.competition_uid=uids[c];prepared[c].view.count=2;prepared[c].competition=comps[c];
        prepared[c].stages[0]=stages[c];prepared[c].stages[1]=other[c];prepared[c].view.rows[1].native_stage=6;
        prepared[c].native_name_data=name_data;prepared[c].native_name_count=199;
    }
}
static void reset(void)
{bad=nest=skip_zone=extra_zone=change_epoch=wrong_stream=fail_byte=fail_stock=0;mode=1;}
int main(void)
{
    fm08_uefa_phase_display_api a={0};stream_data stream={0};byte output[16]={0};
    byte before_settings[sizeof settings],before_stages[sizeof stages],before_names[sizeof names];
    int c,i,previous;init();memcpy(before_settings,settings,sizeof settings);memcpy(before_stages,stages,sizeof stages);memcpy(before_names,names,sizeof names);
    a.abi=1;a.prepare=prepare;a.prepare_stage=prepare_stage;a.check=check;a.table=stock_table;a.settings=stock_settings;
    a.rules=stock_rules;a.byte=put_byte;a.dword=put_dword;a.line=line;
    need(fm08_uefa_phase_display_configure(&a)==1,"configure complete API");need(!fm08_uefa_phase_display_configure(&a),"immutable API");
    for(c=0;c<3;++c){current_cup=c;
        {
            byte client[0x48],display_settings[0xD0];unsigned int emitted;
            const void *vt[2]={NULL,(const void *)style_get};const void *owner[1]={vt};
            memcpy(client,stages[c],sizeof client);memcpy(display_settings,settings[c],sizeof display_settings);
            *(const void **)(client+0x3C)=display_settings;*(unsigned int *)(display_settings+0x14)=0x00001008;
            *(unsigned int *)(display_settings+0xC)&=~0x101u;
            need(fm08_uefa_phase_display_style_key(client,NULL,0x70726F6D)==0x7470706F,"modern client top8 uses green playoff appearance");
            need(fm08_uefa_phase_display_style_key(client,NULL,0x7470706F)==0x70726F6D,"modern client playoff16 uses yellow promotion appearance");
            invoke_style(client,(void *)owner,0x70726F6D,&emitted);
            need(emitted==0x7470706F&&seen_style_key==emitted&&seen_style_result==0x2468,"real x86 property bridge preserves arguments and return");
            need(seen_style_edx==(unsigned int)vt,"bridge replays following MOV EDX,[ESI]");
            need(fm08_uefa_phase_display_style_key(stages[c],NULL,0x70726F6D)==0x70726F6D,"canonical stage never relabeled");
            display_settings[0x14]=7;need(fm08_uefa_phase_display_style_key(client,NULL,0x70726F6D)==0x70726F6D,"other client range unchanged");display_settings[0x14]=8;
            mode=0;need(fm08_uefa_phase_display_style_key(client,NULL,0x70726F6D)==0x70726F6D,"classic appearance unchanged");mode=-1;need(fm08_uefa_phase_display_style_key(client,NULL,0x70726F6D)==0x70726F6D,"loading does not recolor");reset();
        }
        for(i=0;i<30;++i){
            memset(&stream,0,sizeof stream);need(fm08_uefa_phase_display_table(stages[c],NULL,&stream)==1,"modern table ABI");
            need(stream.count==4&&stream.zones[0]==8&&stream.zones[1]==16&&!stream.zones[2]&&!stream.zones[3],"serialized8+16+0+0");
            need(stream.flags==(0xAF01u&~0x101u),"only two presentation flag bits cleared");
        }
        nest=1;memset(&stream,0,sizeof stream);need(fm08_uefa_phase_display_table(stages[c],NULL,&stream)==1,"nested frame restored");
        need(stream.zones[0]==8&&stream.zones[1]==16,"parent projection survives nested stock request");
        previous=rule_calls;need(!fm08_uefa_phase_display_rules(stages[c],NULL,output,17)&&rule_calls==previous,"existing native ranges cannot duplicate qualification lines");
        memset(settings[c]+0x14,0,4);
        previous=line_calls;need(fm08_uefa_phase_display_rules(stages[c],NULL,output,17)==1&&line_calls==previous+2,"two native localized qualification records");
        settings[c][0x14]=2;settings[c][0x15]=3;settings[c][0x16]=4;settings[c][0x17]=5;
        mode=0;memset(&stream,0,sizeof stream);need(fm08_uefa_phase_display_table(stages[c],NULL,&stream)==1,"classic table unchanged");
        need(stream.flags==0xAF01&&stream.zones[0]==2&&stream.zones[3]==5,"classic flags and ranges preserved");
        previous=line_calls;need(fm08_uefa_phase_display_rules(stages[c],NULL,output,17)==1&&line_calls==previous,"classic no appended rules");reset();
        mode=-1;previous=table_calls;need(!fm08_uefa_phase_display_table(stages[c],NULL,&stream)&&table_calls==previous,"loading refuses before stock");reset();
        for(i=0;i<6;++i){
            if(i==0)skip_zone=1;if(i==1)extra_zone=1;if(i==2)change_epoch=1;if(i==3)wrong_stream=1;if(i==4)fail_byte=1;if(i==5)fail_stock=1;
            memset(&stream,0,sizeof stream);need(!fm08_uefa_phase_display_table(stages[c],NULL,&stream),"invalid or failed stream rejected");reset();
        }
        memset(settings[c]+0x14,0,4);
        previous=rule_calls;prepared[c].native_name_count=185;need(!fm08_uefa_phase_display_rules(stages[c],NULL,output,17)&&rule_calls==previous,"missing aliases refuse before emitting");prepared[c].native_name_count=199;
        *(int *)(names[10]+0x14)=188;need(!fm08_uefa_phase_display_rules(stages[c],NULL,output,17)&&rule_calls==previous,"duplicate NAME UID refuses");*(int *)(names[10]+0x14)=11;
        stages[c][0x38]=35;need(!fm08_uefa_phase_display_table(stages[c],NULL,&stream),"wrong phase size rejected");stages[c][0x38]=36;
        settings[c][0xC8]=1;need(!fm08_uefa_phase_display_rules(stages[c],NULL,output,17)&&rule_calls==previous,"native fate rows cannot duplicate qualification lines");settings[c][0xC8]=0;
        settings[c][0x14]=2;settings[c][0x15]=3;settings[c][0x16]=4;settings[c][0x17]=5;
    }
    {
        byte client[0x48],display_settings[0xD0];
        fm08_uefa_picker_prepared current=prepared[0];
        memcpy(archive_stage,stages[0],sizeof archive_stage);
        archive_prepared=current;archive_prepared.competition=archive_comp;
        archive_prepared.stage_owner=comps[0];archive_prepared.stages[0]=archive_stage;
        prepared[0].view.count=1;prepared[0].view.rows[0].native_stage=6;
        prepared[0].stages[0]=other[0];prepared[0].native_archive=archive_comp;
        memset(&stream,0,sizeof stream);
        need(fm08_uefa_phase_display_table(archive_stage,NULL,&stream)==1,
            "archive table serializes while live cup is still qualifying");
        need(stream.zones[0]==8&&stream.zones[1]==16,"archive table gets the same qualification ranges");
        memcpy(client,archive_stage,sizeof client);
        memcpy(display_settings,settings[0],sizeof display_settings);
        *(const void **)(client+0x3C)=display_settings;
        *(unsigned int *)(display_settings+0x14)=0x00001008;
        *(unsigned int *)(display_settings+0xC)&=~0x101u;
        need(fm08_uefa_phase_display_style_key(client,NULL,0x70726F6D)==0x7470706F,
            "archived client table colors also work before the live league phase exists");
        prepared[0]=current;
    }
    need(!memcmp(before_settings,settings,sizeof settings)&&!memcmp(before_stages,stages,sizeof stages)&&!memcmp(before_names,names,sizeof names),"canonical settings stages and NAMEs byte-exact unchanged");
    printf("PASS %d checks; three cups, display-only ranges/rules, original ABI, nested masking, load/epoch guards, malformed streams and classic passthrough; owned x86 NOT FM\n",checks);return 0;
}
