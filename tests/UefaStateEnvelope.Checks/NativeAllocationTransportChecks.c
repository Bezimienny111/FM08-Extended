#include "Fm08UefaAllocationTransport.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int checks,world_mode=1,prepare_bad,nested,wrong_row,change_epoch;
static int original_calls,stock_counts,last_comp,rows[64];
static unsigned int epoch=7,token=123;
static char last_text[128];
static fm08_uefa_allocation_prepared prepared;
static void need(int ok,const char *message)
{++checks;if(!ok){fprintf(stderr,"FAIL %s\n",message);exit(1);}}
static int __cdecl prepare(void *context,fm08_uefa_allocation_prepared *out)
{
    (void)context;if(world_mode!=1)return world_mode;
    *out=prepared;out->epoch=epoch;out->token=token;
    if(prepare_bad)out->rows[0]=NULL;
    return 1;
}
static int __cdecl coherent(void *context,const fm08_uefa_allocation_prepared *p)
{(void)context;return world_mode==1&&p->epoch==epoch&&p->token==token;}
static int __cdecl mode(void *context){(void)context;return world_mode;}
static unsigned char __fastcall original_count(const void *row,void *unused,const void *comp)
{(void)row;(void)unused;(void)comp;++stock_counts;return 37;}
static void *__fastcall text(void *receiver,void *unused,const char *label,int flags)
{(void)unused;(void)flags;strcpy_s(last_text,sizeof last_text,label);return receiver;}
static void *__fastcall competition(void *receiver,void *unused,int uid)
{(void)unused;last_comp=uid;return receiver;}
static unsigned char __cdecl original_stream(void *stream,int type,const void *filter)
{
    int i,c;unsigned char got;fm08_uefa_allocation_row row;
    unsigned char (__fastcall *get[3])(const void *,void *,const void *)={fm08_uefa_allocation_cl,fm08_uefa_allocation_el,fm08_uefa_allocation_cf};
    (void)stream;(void)filter;++original_calls;
    if(type==1){need(fm08_uefa_allocation_cl(prepared.rows[0],NULL,NULL)==37,"nested club request inherits no country view");return 1;}
    if(nested){nested=0;need(fm08_uefa_allocation_stream(NULL,1,NULL)==1,"nested request succeeds");}
    for(i=0;i<prepared.row_count;++i){
        need(fm08_uefa_allocation_find(&prepared.view,prepared.nations[i],&row),"expected country");
        for(c=0;c<3;++c){
            if(change_epoch&&i==0&&c==0)++epoch;
            got=get[c](wrong_row?(const void *)&original_calls:prepared.rows[i],NULL,NULL);
            if(wrong_row||change_epoch)need(got==0,"invalidated response does not return native places");
            else need(got==(world_mode==0?37:row.places[c][0]+row.places[c][1]),"serialized actual quota differs");
        }
    }
    return 1;
}
static void read_exact(const char *path,void *value,size_t bytes)
{FILE *f=fopen(path,"rb");need(f!=NULL,"fixture open");need(fread(value,1,bytes,f)==bytes&&fgetc(f)==EOF,"fixture exact");fclose(f);}
int main(int argc,char **argv)
{
    fm08_uefa_qualifying_state *s;fm08_uefa_qualifier_metadata *m;
    fm08_uefa_allocation_api api={0};int i,previous;
    need(argc==3,"arguments");s=malloc(sizeof *s);m=malloc(sizeof *m);need(s&&m,"fixture memory");
    read_exact(argv[1],s,sizeof *s);read_exact(argv[2],m,sizeof *m);
    need(fm08_uefa_allocation_project(s,m,&prepared.view),"actual view");
    prepared.row_count=prepared.view.count;
    for(i=0;i<prepared.row_count;++i){prepared.rows[i]=&rows[i];prepared.nations[i]=prepared.view.rows[i].nation;}
    api.abi=1;api.prepare=prepare;api.check=coherent;api.mode=mode;api.stream=original_stream;
    api.count=original_count;api.text=text;api.competition=competition;
    need(fm08_uefa_allocation_configure(&api)==1,"configure complete API");
    need(fm08_uefa_allocation_configure(&api)==0,"configuration immutable");
    need(fm08_uefa_allocation_stream(NULL,2,NULL)==1&&stock_counts==0,"modern actual only");
    nested=1;need(fm08_uefa_allocation_stream(NULL,2,NULL)==1&&stock_counts==1,"parent restored after nested stock request");
    previous=original_calls;world_mode=-1;
    need(!fm08_uefa_allocation_stream(NULL,2,NULL)&&original_calls==previous,"loading modern request refused before serialization");world_mode=1;
    prepare_bad=1;need(!fm08_uefa_allocation_stream(NULL,2,NULL)&&original_calls==previous,"incomplete row map refused before serialization");prepare_bad=0;
    wrong_row=1;need(!fm08_uefa_allocation_stream(NULL,2,NULL),"foreign row invalidates whole response");wrong_row=0;
    change_epoch=1;need(!fm08_uefa_allocation_stream(NULL,2,NULL),"world change invalidates response");change_epoch=0;
    need(fm08_uefa_allocation_stream(NULL,2,NULL)==1,"next authenticated request independent");
    world_mode=0;previous=stock_counts;
    need(fm08_uefa_allocation_stream(NULL,2,NULL)==1&&stock_counts==previous+prepared.row_count*3,"classic counts untouched");
    fm08_uefa_allocation_header(&rows[0],NULL,"native",0);need(!strcmp(last_text,"native"),"classic header unchanged");
    fm08_uefa_allocation_hint_comp(&rows[0],NULL,1301398);need(last_comp==1301398,"classic Intertoto unchanged");
    world_mode=1;
    need(fm08_uefa_allocation_header(&rows[0],NULL,(const char *)0x015755D8,0)==&rows[0]&&!strcmp(last_text,"UCL"),"CL header ABI/label");
    fm08_uefa_allocation_header(&rows[0],NULL,(const char *)0x0157559C,0);need(!strcmp(last_text,"UEL"),"EL header");
    fm08_uefa_allocation_header(&rows[0],NULL,(const char *)0x01575574,0);need(!strcmp(last_text,"UECL"),"Conference header");
    fm08_uefa_allocation_hint_comp(&rows[0],NULL,1301398);need(last_comp==99000001,"Conference localized tooltip binding");
    fm08_uefa_allocation_hint_comp(&rows[0],NULL,1301394);need(last_comp==1301394,"other competition identity unchanged");
    printf("PASS %d checks; actual country serialization, nested requests, load/world guards and classic passthrough; owned x86 only\n",checks);
    return 0;
}
