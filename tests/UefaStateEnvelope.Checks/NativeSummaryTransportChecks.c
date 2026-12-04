#include "Fm08UefaSummaryTransport.h"
#include "Fm08UefaSummaryCache.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char byte;
typedef struct {const void *team,*comp;signed char reason;byte pad[3];} row;
static byte panel[0xA8],root[0x3C],nation[0x20],teams[512][0x20],comps[3][0x20];
static const int cups[3]={1301394,1301396,99000001};
static fm08_uefa_summary_view view;
static int checks,mode=1,invalid,epoch=2,token=71,generation=4,language,nested;
static int renderer_calls,projected_calls,text_calls,last_rows,last_season,expected;
static char labels[641][256];
static void need(int v,const char *s){++checks;if(!v){fprintf(stderr,"FAIL %s\n",s);exit(1);}}
static int __cdecl get_mode(void *ctx){(void)ctx;return mode;}
static int __cdecl prepare(void *ctx,int year,int uid,fm08_uefa_summary_prepared *p)
{
    const fm08_uefa_summary_entry *e;const fm08_uefa_summary_notice *n;int count;(void)ctx;
    if(year<view.seasons[0])return 0;
    if(!fm08_uefa_summary_country_at(&view,year,uid,&p->country))return -1;
    p->epoch=epoch;p->token=token;p->generation=generation;p->polish=language;
    count=fm08_uefa_summary_entries_at(&view,year,uid,&e);need(count>=0&&count<=512,"entry copy bounded");
    p->entry_count=count;if(count)memcpy(p->entries,e,count*sizeof *e);
    count=fm08_uefa_summary_notices_at(&view,year,uid,&n);need(count>=0&&count<=128,"notice copy bounded");
    p->notice_count=count;if(count)memcpy(p->notices,n,count*sizeof *n);
    if(invalid==1)p->token=0;if(invalid==2)p->country.season++;
    if(invalid==3&&p->entry_count)p->entries[0].seed=8;
    if(invalid==4&&p->notice_count)p->notices[0].kind=8;
    return 1;
}
static int __cdecl check(void *ctx,const fm08_uefa_summary_prepared *p)
{(void)ctx;return mode==1&&p->epoch==(unsigned int)epoch&&p->token==(unsigned int)token&&p->generation==(unsigned int)generation;}
static const void *__cdecl team(void *ctx,int uid)
{
    int i;(void)ctx;if(invalid==5)return NULL;
    for(i=0;i<512;++i){if(*(int *)(teams[i]+0x14)==uid)return teams[i];
        if(!*(int *)(teams[i]+0x14)){*(int *)(teams[i]+0x14)=uid;return teams[i];}}
    return NULL;
}
static const void *__cdecl competition(void *ctx,int uid)
{int i;(void)ctx;for(i=0;i<3;++i)if(uid==cups[i])return comps[i];return NULL;}
static void *__fastcall text(void *receiver,void *unused,const char *s)
{(void)unused;strcpy_s((char *)receiver,256,s);++text_calls;return receiver;}
static void __fastcall render(const void *object,void *unused)
{
    const byte *p=object,*r=*(const byte *const *)(p+0x90);const void *const *vt;
    const row *(__fastcall *at)(const void *,void *,int);const row *e;int count,i;
    char output[256];(void)unused;++renderer_calls;
    if(object==panel){need(fm08_uefa_summary_transport_text(output,NULL,"stock")==output&&!strcmp(output,"stock"),"stock path masks parent");return;}
    ++projected_calls;need(p!=panel&&r!=root,"modern renderer receives private clones");
    need(!memcmp(p,panel,0x90)&&!memcmp(p+0x94,panel+0x94,sizeof panel-0x94),"unrelated panel fields unchanged");
    need(!memcmp(r,root,0x2C),"native season and other sections unchanged");
    count=*(const short *)(r+0x34);if(count!=expected)fprintf(stderr,"count=%d expected=%d year=%d country=%d invalid=%d\n",count,expected,*(short *)r,*(int *)(nation+0x14),invalid);
    need(count==expected,"every actual entry and notice included once");
    vt=*(const void *const *const *)(r+0x2C);at=(const row *(__fastcall *)(const void *,void *,int))vt[11];
    if(nested){int saved=mode;nested=0;mode=0;need(fm08_uefa_summary_transport_render(panel,NULL)==1,"nested classic render");mode=saved;}
    last_rows=count;last_season=*(const unsigned short *)r;
    for(i=0;i<count;++i){e=at(r+0x2C,NULL,i);need(e&&e->comp&&!e->reason,"valid neutral native row");
        need(fm08_uefa_summary_transport_text(output,NULL,"<%team#1-short>")==output,"native string receiver returned");
        strcpy_s(labels[i],256,output);
        if(e->team)need(strstr(output,"<%team#1-short>")!=NULL||strstr(output,"adjustment")!=NULL||strstr(output,"Zmiana")!=NULL,"TEAM-bearing label retains valid template");
        if(i+1<count)need(at(r+0x2C,NULL,i+1)!=NULL,"native next-row lookahead");
    }
    if(invalid==6)++epoch;
}
int main(int argc,char **argv)
{
    FILE *file;byte *data;long length=0;unsigned int i;fm08_uefa_summary_transport_api a={0};
    byte original_panel[sizeof panel],original_root[sizeof root];int before,found_eps=0,found_holder=0;
    need(argc==2||argc==3,"actual summary fixture supplied");need(!fopen_s(&file,argv[1],"rb"),"open fixture");
    need(!fseek(file,0,SEEK_END)&&(length=ftell(file))>0&&!fseek(file,0,SEEK_SET),"fixture length");
    data=malloc((size_t)length);need(data&&fread(data,1,(size_t)length,file)==(size_t)length,"fixture read");fclose(file);
    need(fm08_uefa_summary_open(data,(unsigned int)length,&view),"actual managed summary accepted");
    {fm08_uefa_summary_prepared p={0};byte *copy=malloc((size_t)length);
        need(copy!=NULL,"cache source copy");memcpy(copy,data,(size_t)length);
        fm08_uefa_summary_publication.epoch=2;fm08_uefa_summary_publication.token=71;
        fm08_uefa_summary_publication.payload_bytes=(unsigned int)length;
        memcpy(fm08_uefa_summary_publication.payload,data,(size_t)length);fm08_uefa_summary_publication.generation=2;
        need(fm08_uefa_summary_cache_prepare(2008,765,2,71,&p)==1&&p.country.season==2008,"actual immutable cache snapshot");
        need(fm08_uefa_summary_cache_check(&p),"cache binding current");
        fm08_uefa_summary_publication.generation=3;
        need(!fm08_uefa_summary_cache_check(&p)&&fm08_uefa_summary_cache_prepare(2008,765,2,71,&p)==-1,"in-flight publication masks old view");
        fm08_uefa_summary_publication.generation=4;
        need(fm08_uefa_summary_cache_prepare(2008,765,2,71,&p)==1&&p.generation==4,"new publication replaces cache");
        need(fm08_uefa_summary_cache_prepare(2008,765,3,71,&p)==-1,"wrong native epoch rejected");
        need(fm08_uefa_summary_cache_prepare(2008,765,2,72,&p)==-1,"wrong world token rejected");
        need(fm08_uefa_summary_cache_prepare(1999,765,2,71,&p)==0,"pre-modern cache delegates native");
        need(fm08_uefa_summary_cache_prepare(2009,765,2,71,&p)==-1,"cache has no latest-year fallback");
        need(fm08_uefa_summary_cache_prepare(2008,99999999,2,71,&p)==0,"outside UEFA delegates native");
        fm08_uefa_summary_publication.generation=5;fm08_uefa_summary_publication.payload[0]=0;fm08_uefa_summary_publication.generation=6;
        need(fm08_uefa_summary_cache_prepare(2008,765,2,71,&p)==-1,"invalid complete publication cannot retain stale view");
        need(!memcmp(copy,data,(size_t)length),"cache parsing leaves authenticated fixture unchanged");
    }
    if(argc==3){fm08_uefa_summary_prepared p={0};fm08_uefa_rules_prepared q={0};byte *bundle;long n=0;unsigned int rules_at;
        need(!fopen_s(&file,argv[2],"rb"),"open actual summary/Rules bundle");
        need(!fseek(file,0,SEEK_END)&&(n=ftell(file))>32&&!fseek(file,0,SEEK_SET),"bundle size");
        bundle=malloc((size_t)n);need(bundle&&fread(bundle,1,(size_t)n,file)==(size_t)n,"bundle bytes");fclose(file);
        fm08_uefa_summary_publication.generation=7;fm08_uefa_summary_publication.payload_bytes=(unsigned int)n;
        memcpy(fm08_uefa_summary_publication.payload,bundle,(size_t)n);fm08_uefa_summary_publication.generation=8;
        need(fm08_uefa_summary_cache_prepare(2008,771,2,71,&p)==1&&p.country.cl_direct+p.country.cl_qualifying==5,"bundle preserves actual German fifthCL place");
        need(fm08_uefa_rules_cache_prepare(2008,771,2,71,&q)==1&&q.row.places[0]==4&&q.row.rank==4,"base Rules separate from actual EPS counts");
        need(fm08_uefa_rules_cache_prepare(2008,776,2,71,&q)==1&&q.row.places[0]==4&&q.row.places[1]==2&&q.row.places[2]==1&&q.row.league==32,"base Italy4/2/1 and exact leagueUID");
        need(fm08_uefa_rules_cache_prepare(2009,776,2,71,&q)==-1,"Rules do not invent a future ranking");
        rules_at=32+*(unsigned int *)(bundle+12);fm08_uefa_summary_publication.generation=9;
        fm08_uefa_summary_publication.payload[rules_at+20]=2;fm08_uefa_summary_publication.generation=10;
        need(fm08_uefa_summary_cache_prepare(2008,771,2,71,&p)==-1&&fm08_uefa_rules_cache_prepare(2008,771,2,71,&q)==-1,"invalid policy rejects whole derived bundle");
        fm08_uefa_summary_publication.generation=11;memcpy(fm08_uefa_summary_publication.payload,bundle,(size_t)n);fm08_uefa_summary_publication.generation=12;
        need(fm08_uefa_summary_cache_prepare(2008,771,2,71,&p)==1&&fm08_uefa_rules_cache_prepare(2008,771,2,71,&q)==1,"fresh complete bundle recovers without stale views");
    }
    *(const void **)panel=(const void *)0x1234;*(const void **)(panel+0x88)=nation;*(const void **)(panel+0x90)=root;
    *(const void **)nation=(const void *)0x2345;*(const void **)(root+4)=nation;*(const void **)(root+0x2C)=(const void *)0x3456;
    a.abi=1;a.mode=get_mode;a.prepare=prepare;a.check=check;a.team=team;a.competition=competition;a.render=render;a.text=text;
    a.panel_vtable=(const void *)0x1234;a.nation_vtable=(const void *)0x2345;a.source_array_vtable=(const void *)0x3456;
    need(fm08_uefa_summary_transport_configure(&a),"configure renderer");need(!fm08_uefa_summary_transport_configure(&a),"configuration immutable");
    for(i=0;i<3;++i)*(int *)(comps[i]+0x14)=cups[i];
    for(i=0;i<view.header->countries;++i){const fm08_uefa_summary_country *c=&view.countries[i];
        const fm08_uefa_summary_entry *e;const fm08_uefa_summary_notice *n;int ec,nc,j;
        *(short *)root=(short)(c->season-1);*(int *)(nation+0x14)=c->nation;memset(teams,0,sizeof teams);
        memcpy(original_panel,panel,sizeof panel);memcpy(original_root,root,sizeof root);
        ec=fm08_uefa_summary_entries_at(&view,c->season,c->nation,&e);nc=fm08_uefa_summary_notices_at(&view,c->season,c->nation,&n);
        expected=ec+nc+((ec+nc)?1:0);language=i%2;nested=1;
        need(fm08_uefa_summary_transport_render(panel,NULL)==1,"render actual country-season");
        need(last_rows==expected&&last_season==c->season-1,"exact selected year, no latest fallback");
        need(!memcmp(original_panel,panel,sizeof panel)&&!memcmp(original_root,root,sizeof root),"original panel/root untouched");
        for(j=0;j<last_rows;++j){if(strstr(labels[j],"EPS:"))found_eps=1;if(strstr(labels[j],"title ->")||strstr(labels[j],"Trofeum"))found_holder=1;}
    }
    need(found_eps&&found_holder,"EPS and holder explanations exercised from actual fixture");
    *(short *)root=2007;*(int *)(nation+0x14)=765;
    {const fm08_uefa_summary_entry *e;const fm08_uefa_summary_notice *n;
        expected=fm08_uefa_summary_entries_at(&view,2008,765,&e)+fm08_uefa_summary_notices_at(&view,2008,765,&n)+1;}
    for(invalid=1;invalid<=5;++invalid){before=renderer_calls;need(!fm08_uefa_summary_transport_render(panel,NULL),"bad modern data refused");need(renderer_calls==before,"refusal does not show old list");}invalid=0;
    invalid=6;need(!fm08_uefa_summary_transport_render(panel,NULL),"epoch change during renderer refused");invalid=0;
    *(short *)root=1999;need(fm08_uefa_summary_transport_render(panel,NULL)==1,"pre-modern native history retained");
    *(short *)root=2199;before=renderer_calls;need(!fm08_uefa_summary_transport_render(panel,NULL)&&renderer_calls==before,"missing modern year never replaced by latest");
    mode=0;need(fm08_uefa_summary_transport_render(panel,NULL)==1,"classic renderer unchanged");mode=-1;
    before=renderer_calls;need(!fm08_uefa_summary_transport_render(panel,NULL)&&renderer_calls==before,"loading world refuses modern presentation");
    printf("PASS %d OWNED_X86_SUMMARY_RENDERER_NOT_FM (%u country-years)\n",checks,view.header->countries);return 0;
}
