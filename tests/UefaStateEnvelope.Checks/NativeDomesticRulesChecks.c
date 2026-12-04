#include "Fm08UefaDomesticRules.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char byte;
static fm08_uefa_rules_view view;
static fm08_uefa_domestic_rules_prepared prepared;
static byte stage[0x48],other[0x48],league[0x140],cups[3][0x140],stream[16];
static byte records[4][0x648];static char texts[4][320];
static int mode=1,invalid,nested,epoch=2,checks,originals,old_seed_calls,lines,formats,polish;
static void need(int yes,const char *why){++checks;if(!yes){fprintf(stderr,"FAIL %s\n",why);exit(1);}}
static int __cdecl prepare(void *ctx,const void *s,fm08_uefa_domestic_rules_prepared *out)
{(void)ctx;if(s==other)return 0;if(mode!=1)return mode;*out=prepared;out->source.epoch=epoch;return invalid==1?-1:1;}
static int __cdecl check(void *ctx,const fm08_uefa_domestic_rules_prepared *p)
{(void)ctx;return mode==1&&p->source.epoch==(unsigned int)epoch&&invalid!=1;}
static int __cdecl text_ready(void *ctx,const void *object,int *language)
{int i;(void)ctx;if(mode!=1||invalid==2)return 0;for(i=0;i<3;++i)if(object==cups[i]){*language=polish;return 1;}return 0;}
static unsigned char __fastcall seed(const void *s,void *unused,void *out,const void *st)
{(void)s;(void)unused;(void)out;(void)st;++old_seed_calls;return 1;}
static unsigned char __fastcall rules(const void *s,void *unused,void *out,int flag)
{
    (void)unused;++originals;need(out==stream&&flag==17,"native Rules arguments preserved");
    if(nested&&s==stage){int previous=old_seed_calls;nested=0;
        need(fm08_uefa_domestic_rules(other,NULL,out,flag)==1&&old_seed_calls==previous+1,"nested stock masks modern subsection");}
    need(fm08_uefa_domestic_seed_rules((const void *)0x5678,NULL,out,s)==1,"seed subsection handled");
    if(invalid==3)++epoch;return 1;
}
static unsigned char __cdecl line(void *out,int kind,int from,int to,int n,const void *comp,const void *target,
    int marker,int type,int cup,int leaguecup,int flag)
{
    byte *r;need(lines<4&&out==stream+8,"bounded native stream receiver");
    need(kind==14&&!target&&!cup&&!leaguecup&&!flag&&type==FM08_UEFA_RULE_TEXT_TYPE,"display-only existing kind14 format");
    need(from==0&&n==20&&to>=0&&to<64&&(marker==126||marker==127),"counts are not fate assignments");
    r=records[lines++];memset(r,0,0x648);r[0]=14;r[0x5F4]=(byte)from;r[0x5F5]=(byte)to;
    *(short *)(r+0x5F6)=(short)n;*(const void **)(r+0x5F8)=comp;r[0x60D]=(byte)marker;r[0x624]=(byte)type;
    return 1;
}
static unsigned int __fastcall format(const void *item,void *unused,void *out)
{(void)item;(void)unused;strcpy_s(out,320,"stock-format");++formats;return 1;}
static void *__fastcall text(void *out,void *unused,const char *s)
{(void)unused;strcpy_s(out,320,s);return out;}
static void __fastcall ref(void *out,void *unused,int slot,const void *object,int form,int value,int flag)
{int i,found=0;(void)out;(void)unused;for(i=0;i<3;++i)if(object==cups[i]+0x10)found=1;
    need(found&&slot==1&&!form&&!value&&!flag,"localized native competition reference");}
int main(int argc,char **argv)
{
    FILE *file=NULL;byte *data,*copy;long length=0;unsigned int row;int i,before;fm08_uefa_domestic_rules_api api={0};
    need(argc==2&&!fopen_s(&file,argv[1],"rb"),"actual base Rules fixture supplied");
    need(!fseek(file,0,SEEK_END)&&(length=ftell(file))>32&&!fseek(file,0,SEEK_SET),"fixture length");
    data=malloc((size_t)length);copy=malloc((size_t)length);need(data&&copy&&fread(data,1,(size_t)length,file)==(size_t)length,"fixture bytes");fclose(file);memcpy(copy,data,(size_t)length);
    need(fm08_uefa_rules_open(data,(unsigned int)length,&view),"managed314 base image accepted");
    api.abi=1;api.prepare=prepare;api.check=check;api.text_ready=text_ready;api.rules=rules;api.seed=seed;api.line=line;api.format=format;api.text=text;api.ref=ref;
    need(fm08_uefa_domestic_rules_configure(&api),"configure domestic Rules");need(!fm08_uefa_domestic_rules_configure(&api),"immutable bindings");
    prepared.stage=stage;prepared.competition=league;prepared.teams=20;prepared.source.token=71;prepared.source.generation=2;
    for(i=0;i<3;++i)prepared.cups[i]=cups[i];
    for(row=0;row<view.header->countries;++row){const fm08_uefa_rules_row *r=&view.rows[row];int expected=1,previous=old_seed_calls;
        prepared.source.row=*r;polish=row%2;prepared.source.polish=polish;lines=0;nested=1;
        for(i=0;i<3;++i)if(r->places[i])++expected;
        need(fm08_uefa_domestic_rules(stage,NULL,stream,17)==1,"project each country-year base Rules");
        need(lines==expected&&old_seed_calls==previous+1,"old European subsection suppressed only for exact modern stage");
        for(i=0;i<lines;++i){
            need(fm08_uefa_domestic_rule_text(records[i],NULL,texts[i])==1,"format base/conditional record");
            if(records[i][0x60D]==126)need(strstr(texts[i],polish?"Podstawowy":"Base allocation")&&strstr(texts[i],"<%comp#1-short>"),"base label with native localized cup");
            else need(strstr(texts[i],"EPS")&&strstr(texts[i],polish?"podsumowanie":"summary"),"explicit final-allocation conditions and actual-summary pointer");
        }
    }
    before=originals;mode=-1;need(!fm08_uefa_domestic_rules(stage,NULL,stream,17)&&originals==before,"loading world no stale base counts");mode=1;
    invalid=1;need(!fm08_uefa_domestic_rules(stage,NULL,stream,17)&&originals==before,"invalid prepared data refuses before stock stale section");invalid=0;
    mode=0;before=old_seed_calls;need(fm08_uefa_domestic_rules(stage,NULL,stream,17)==1&&old_seed_calls==before+1,"classic unchanged");mode=1;
    lines=0;invalid=3;need(!fm08_uefa_domestic_rules(stage,NULL,stream,17)&&!lines,"epoch changed during stock output refuses append");invalid=0;
    records[0][0x624]=2;before=formats;need(fm08_uefa_domestic_rule_text(records[0],NULL,texts[0])==1&&formats==before+1,"ordinary qualification formatter unchanged");records[0][0x624]=125;
    invalid=2;need(!fm08_uefa_domestic_rule_text(records[0],NULL,texts[0]),"stale native comp/world refuses custom text");invalid=0;
    records[0][0x60D]=0;need(!fm08_uefa_domestic_rule_text(records[0],NULL,texts[0]),"invalid custom marker refused");
    need(!memcmp(data,copy,(size_t)length),"base Rules do not modify frozen source");
    printf("PASS %d OWNED_X86_DOMESTIC_RULES_NOT_FM (%u country-years)\n",checks,view.header->countries);return 0;
}
