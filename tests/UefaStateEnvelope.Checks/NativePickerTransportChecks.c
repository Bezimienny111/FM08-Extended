#include "Fm08UefaPickerTransport.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static LONG checks;
#define CHECK(x) do {InterlockedIncrement(&checks);if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);ExitProcess(1);}} while(0)
typedef struct {int uid,number,rule_round;fm08_uefa_picker_prepared p;int stages[13];} profile;
typedef struct {
    int info_calls,stock_stream_calls,stage_calls,selected,bytes[64],nb,native_arg,last_rule,rule_round;
    int stage_ids[13],label_uids[13],wrong_parent,nested,raise,one_fail,force_stage;
    const void *parent,*last_label;
} stream;
static profile profiles[3];static int names[200],prepare_mode=1,deny_check,default_upper_bits;
static profile *find(const void *comp){int i;for(i=0;i<3;++i)if(comp==&profiles[i])return &profiles[i];return NULL;}
static int __cdecl prepare(void *ctx,const void *comp,fm08_uefa_picker_prepared *p)
{profile *s=find(comp);(void)ctx;if(!s)return 0;if(prepare_mode!=1)return prepare_mode;*p=s->p;return 1;}
static int __cdecl check(void *ctx,const fm08_uefa_picker_prepared *p)
{(void)ctx;return !deny_check&&p->epoch==1&&p->token==2&&find(p->competition)!=NULL;}
static int __cdecl default_stage(void *ctx,const void *comp)
{profile *s=find(comp);(void)ctx;return (s?s->p.view.rows[0].native_stage:0)|default_upper_bits;}
static unsigned char __fastcall put_byte(void *raw,void *unused,int value)
{stream *s=raw;(void)unused;CHECK(s->nb<64);s->bytes[s->nb++]=(signed char)value;return 1;}
static unsigned char __cdecl label(void *raw,unsigned int flags,const void *name,const void *parent)
{stream *s=raw;(void)flags;s->last_label=name;if(s->parent&&parent!=s->parent)++s->wrong_parent;return 1;}
static unsigned char __fastcall name_out(void *db,void *unused,const void *name,void *raw)
{(void)db;(void)unused;((stream *)raw)->last_label=name;return 1;}
static unsigned char __cdecl stage_out(void *raw,unsigned int flags,const void *stage,signed char *round)
{
    stream *s=raw;profile *p;int c,i,row=-1,native=-1;
    for(c=0;c<3;++c)for(i=0;i<profiles[c].p.view.count;++i)
        if(profiles[c].p.stages[i]==stage){row=i;native=profiles[c].p.view.rows[i].native_stage;p=&profiles[c];goto found;}
    return 0;
found:
    CHECK(s->stage_calls<13);i=s->stage_calls++;s->stage_ids[i]=native;
    if(flags&0x40)++s->selected;s->last_label=NULL;
    if(s->raise){s->raise=0;RaiseException(0xE055CA11u,0,0,NULL);}
    if(s->nested){stream nested={0};const void *expected=p->p.originals[row];s->nested=0;
        nested.parent=p->p.stage_owner;
        CHECK(fm08_uefa_picker_transport_info(&nested,1,(void *)99,17,0,0,0,0));
        CHECK(nested.native_arg==17&&nested.stock_stream_calls==1&&nested.bytes[nested.nb-1]==17);
        CHECK(fm08_uefa_picker_transport_label(&nested,flags,expected,p->p.stage_owner));
        CHECK(nested.last_label==p->p.labels[row]); /* outer stage frame restored */
    }
    if(native==0)CHECK(fm08_uefa_picker_transport_name((void *)88,NULL,p->p.originals[row],s));
    else CHECK(fm08_uefa_picker_transport_label(s,flags,p->p.originals[row],p->p.stage_owner));
    CHECK(s->last_label!=NULL);s->label_uids[i]=*(const int *)s->last_label;
    *round=native==0?-1:0;return 1;
}
static unsigned char __cdecl stock_stream(void *raw,const void *comp,int stage,int round,signed char *out)
{stream *s=raw;(void)comp;(void)stage;(void)round;(void)out;++s->stock_stream_calls;return 1;}
static unsigned char __cdecl info(void *raw,unsigned int flags,const void *comp,int stage,int round,int from,int to,int extra)
{stream *s=raw;signed char actual=(signed char)round;(void)flags;(void)extra;++s->info_calls;s->native_arg=stage;
    if(from||to)stage=s->force_stage;
    if(!fm08_uefa_picker_transport_stream(raw,comp,stage,round,&actual))return 0;
    return fm08_uefa_picker_transport_echo(raw,NULL,stage);
}
static unsigned char __cdecl one(void *raw,unsigned int flags,const void *comp,signed char *stage,signed char *round)
{stream *s=raw;profile *p=find(comp);int row;(void)flags;
    if(!p)return 1;s->native_arg=*stage;if(*stage==-1)*stage=(signed char)default_stage(NULL,comp);
    if(s->one_fail){*stage=2;*round=5;return 0;}
    CHECK(fm08_uefa_picker_to_view(&p->p.view,*stage,&row));
    return fm08_uefa_picker_transport_stage(raw,0x40,p->p.stages[row],round);
}
static void *__fastcall rules(const void *comp,void *unused,int stage,int round,int flag)
{profile *p=find(comp);(void)unused;(void)flag;if(p){p->number=stage;p->rule_round=round;}return (void *)comp;}
static void check_profile(profile *p)
{
    int i,j,n=p->p.view.count;fm08_uefa_picker_view *v=&p->p.view;
    for(i=0;i<n;++i){stream s={0};signed char stage=(signed char)i,round=0;s.parent=p->p.stage_owner;
        CHECK(fm08_uefa_picker_transport_info(&s,1,p,i,0,0,0,0));
        CHECK(s.native_arg==v->rows[i].native_stage&&s.stage_calls==n&&s.selected==1&&s.stock_stream_calls==0);
        CHECK(s.nb==n+2&&s.bytes[n]==0&&s.bytes[n+1]==i&&s.wrong_parent==0);
        for(j=0;j<n;++j){CHECK(s.stage_ids[j]==v->rows[j].native_stage);CHECK(s.label_uids[j]==v->rows[j].display_name_uid);}
        memset(&s,0,sizeof s);s.parent=p->p.stage_owner;
        CHECK(fm08_uefa_picker_transport_one(&s,0x40,p,&stage,&round));
        CHECK(s.native_arg==v->rows[i].native_stage&&stage==i&&round==(v->rows[i].native_stage==0?-1:0));
        CHECK(s.label_uids[0]==v->rows[i].display_name_uid);
        CHECK(fm08_uefa_picker_transport_rules(p,NULL,i,7,0)==p);
        CHECK(p->number==v->rows[i].native_stage&&p->rule_round==7);
    }
}
static DWORD WINAPI worker(void *raw)
{profile *p=raw;int i;for(i=0;i<10;++i)check_profile(p);return 0;}
int main(int argc,char **argv)
{
    FILE *f;int c,i,n,alias,original;char key[5];fm08_uefa_picker_input input[13];fm08_uefa_picker_transport_api api;
    CHECK(argc==2);f=fopen(argv[1],"r");CHECK(f!=NULL);for(i=0;i<200;++i)names[i]=i;
    for(c=0;c<3;++c){profile *p=&profiles[c];CHECK(fscanf(f,"%d%d",&p->uid,&n)==2);
        for(i=0;i<n;++i){CHECK(fscanf(f,"%d %4s%d%d",&input[i].native_stage,key,&alias,&original)==4);memcpy(input[i].key,key,5);}
        CHECK(fm08_uefa_picker_build(p->uid,input,n,&p->p.view));p->p.competition=p;p->p.stage_owner=p;p->p.epoch=1;p->p.token=2;
        for(i=0;i<n;++i){fm08_uefa_picker_row *r=&p->p.view.rows[i];p->stages[i]=r->native_stage;
            p->p.stages[i]=&p->stages[i];p->p.originals[i]=&names[r->native_name_uid];p->p.labels[i]=&names[r->display_name_uid];}
    }fclose(f);memset(&api,0,sizeof api);api.abi=1;api.prepare=prepare;api.check=check;api.default_stage=default_stage;
    api.info=info;api.stream=stock_stream;api.stage=stage_out;api.one=one;api.label=label;api.name=name_out;api.byte=put_byte;api.rules=rules;
    CHECK(fm08_uefa_picker_transport_configure(&api));CHECK(!fm08_uefa_picker_transport_configure(&api));
    for(c=0;c<3;++c){
        profile *p=&profiles[c];int canonical;
        check_profile(p);
        p->p.stage_owner=&canonical;
        check_profile(p);
        p->p.stage_owner=p;
    }
    /* Actual initial CL layout: allocated native6/10, no phase0 yet. Opening
     * from a native cross-link may send6/10 before view0/1 has been delivered. */
    {profile *p=&profiles[0];fm08_uefa_picker_prepared full=p->p;fm08_uefa_picker_input part[2];stream s={0};
        int j,oldrow;part[0].native_stage=6;memcpy(part[0].key,"c1ch",5);
        part[1].native_stage=10;memcpy(part[1].key,"c2lg",5);
        CHECK(fm08_uefa_picker_build(p->uid,part,2,&p->p.view));
        for(j=0;j<2;++j){CHECK(fm08_uefa_picker_to_view(&full.view,part[j].native_stage,&oldrow));
            p->p.stages[j]=full.stages[oldrow];p->p.originals[j]=full.originals[oldrow];p->p.labels[j]=full.labels[oldrow];}
        s.parent=p;CHECK(fm08_uefa_picker_transport_info(&s,1,p,6,0,0,0,0)&&s.native_arg==6&&s.bytes[s.nb-1]==0);
        memset(&s,0,sizeof s);CHECK(fm08_uefa_picker_transport_info(&s,1,p,10,0,0,0,0)&&s.native_arg==10&&s.bytes[s.nb-1]==1);
        memset(&s,0,sizeof s);CHECK(!fm08_uefa_picker_transport_info(&s,1,p,2,0,0,0,0)&&!s.info_calls);
        /* D75C40's native return is AL, not a full EAX integer. An otherwise
         * valid default6 must survive arbitrary nonzero upper24 bits. */
        default_upper_bits=0x12345600;
        memset(&s,0,sizeof s);CHECK(fm08_uefa_picker_transport_info(&s,1,p,-1,0,0,0,0));
        CHECK(s.stage_calls==2&&s.selected==1&&s.label_uids[0]==189);
        default_upper_bits=0;
        CHECK(fm08_uefa_picker_transport_rules(p,NULL,10,0,0)==p&&p->number==10);
        {signed char st=6,rd=0;memset(&s,0,sizeof s);CHECK(fm08_uefa_picker_transport_one(&s,0x40,p,&st,&rd)&&st==0);}
        check_profile(p);p->p=full;
    }
    {stream s={0};profile *p=&profiles[0];s.parent=p;s.force_stage=3;
        CHECK(fm08_uefa_picker_transport_info(&s,1,p,2,0,123,0,0)&&s.native_arg==2);
        CHECK(fm08_uefa_picker_to_view(&p->p.view,3,&i)&&s.bytes[s.nb-1]==i);
        memset(&s,0,sizeof s);s.parent=p;s.nested=1;
        CHECK(fm08_uefa_picker_transport_info(&s,1,p,0,0,0,0,0)&&!s.wrong_parent);
        memset(&s,0,sizeof s);s.parent=p;
        CHECK(fm08_uefa_picker_transport_info(&s,1,p,-1,-1,0,0,0)&&s.bytes[s.nb-1]==-1&&s.selected==1);
        memset(&s,0,sizeof s);prepare_mode=0;
        CHECK(fm08_uefa_picker_transport_info(&s,1,p,7,0,0,0,0)&&s.native_arg==7&&s.stock_stream_calls==1&&s.bytes[s.nb-1]==7);
        prepare_mode=-1;memset(&s,0,sizeof s);CHECK(!fm08_uefa_picker_transport_info(&s,1,p,0,0,0,0,0)&&s.info_calls==0);
        prepare_mode=1;deny_check=1;CHECK(!fm08_uefa_picker_transport_info(&s,1,p,0,0,0,0,0)&&s.info_calls==0);deny_check=0;
        {signed char st=0,rd=0;s.one_fail=1;CHECK(!fm08_uefa_picker_transport_one(&s,0,p,&st,&rd)&&st==0&&rd==0);}
        memset(&s,0,sizeof s);s.parent=p;s.raise=1;
        __try{fm08_uefa_picker_transport_info(&s,1,p,0,0,0,0,0);CHECK(0);}
        __except(GetExceptionCode()==0xE055CA11u?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){}
        memset(&s,0,sizeof s);CHECK(fm08_uefa_picker_transport_label(&s,0,&names[30],p)&&s.last_label==&names[30]);
        check_profile(p);
    }
    {HANDLE threads[2];threads[0]=CreateThread(NULL,0,worker,&profiles[1],0,NULL);threads[1]=CreateThread(NULL,0,worker,&profiles[2],0,NULL);
        CHECK(threads[0]&&threads[1]);CHECK(WaitForMultipleObjects(2,threads,TRUE,30000)==WAIT_OBJECT_0);CloseHandle(threads[0]);CloseHandle(threads[1]);}
    printf("PASS %ld owned x86 request/stream/label/echo/rules/nested/TLS checks; NOT installed or FM-tested\n",checks);return 0;
}
