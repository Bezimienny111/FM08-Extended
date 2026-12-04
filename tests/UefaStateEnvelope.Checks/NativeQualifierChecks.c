#include "Fm08UefaQualifying.h"
#include "Fm08UefaQualifierDraw.h"
#include "Fm08UefaStage.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>

static int checks;
#define CHECK(x,label) do{++checks;if(!(x)){printf("FAIL %s\n",label);return 1;}}while(0)
static unsigned char stage[0x70],comp[0x240],rules[0xD0],seats[128*8],teams[128][0x30],ties[64*0x46],round_data[0x60];
static void *cup_vt[1],*list_vt[12],*tie_buffers[1];
static void *__fastcall round_at(void *list,void *unused,int index)
{(void)unused;return list==rules+0x0C&&index==0?round_data:NULL;}

static int play_round(fm08_uefa_qualifying_state *s,int node)
{
    static const int uids[3]={1301394,1301396,99000001};
    int winners[64],pairs[128],i,j,n;fm08_uefa_qualifying_node info;
    if(!fm08_uefa_qualifying_node_info(s,node,&info))return 0;
    n=info.teams;
    if(fm08_uefa_qualifying_pair_uids(s,node,pairs,128)!=n)return 0;
    memset(stage,0,sizeof stage);memset(comp,0,sizeof comp);memset(rules,0,sizeof rules);
    memset(seats,0,sizeof seats);memset(ties,0,sizeof ties);memset(round_data,0,sizeof round_data);
    *(int *)(comp+0x14)=uids[info.cup];*(unsigned short *)(comp+0xD8)=(unsigned short)s->season;
    *(void ***)stage=cup_vt;stage[0x18]=(unsigned char)info.native_stage;stage[0x20]=1;
    *(void **)(stage+0x30)=comp;*(void **)(stage+0x34)=rules;*(void **)(stage+0x38)=seats;
    *(short *)(stage+0x3C)=(short)n;*(void **)(stage+0x40)=tie_buffers;tie_buffers[0]=ties;
    *(void ***)(rules+0x0C)=list_vt;list_vt[11]=(void *)round_at;rules[0x14]=1;
    *(short *)(round_data+0x2A)=(short)(n/2);
    for(i=0;i<n;++i){*(int *)(teams[i]+0x14)=pairs[i];*(void **)(seats+i*8)=teams[i];}
    for(i=0;i<n/2;++i){
        j=n/2-1-i;
        *(short *)(ties+i*0x46)=(short)(j*2+(i&1));
        *(short *)(ties+i*0x46+8)=(short)(j*2+1-(i&1));
        ties[i*0x46+0x10]=(unsigned char)((i&1)^(j&1));
    }
    if(!fm08_uefa_read_qualifier_winners(stage,comp,cup_vt,s->season,info.native_stage,pairs,n,winners,64))return 0;
    return fm08_uefa_qualifying_complete(s,s->season,info.cup,info.native_stage,winners,n/2);
}
static int next_forecast(fm08_uefa_qualifying_state *s,int action)
{
    int node,n,i,field[128],extra[16];
    if(s->abi!=2)return 0;
    for(node=0;node<19;++node){
        if(action==1){
            if((s->completed&(1u<<node))||!(s->drawn&(1u<<node)))continue;
            n=fm08_uefa_qualifying_pair_uids(s,node,field,128);if(n==-2)continue;
            return n>0?play_round(s,node):0;
        }
        if(s->drawn&(1u<<node))continue;
        n=fm08_uefa_qualifying_forecast_field(s,node,field,128);if(n==-2)continue;if(n<0)return 0;
        if(action==2)return fm08_uefa_qualifying_fail_attempt(s,node);
        for(i=0;i<n/2;++i){int t=field[i];field[i]=field[n-1-i];field[n-1-i]=t;}
        for(i=0;i<16;++i)extra[i]=i;
        return fm08_uefa_qualifying_draw_marked(s,node,field,n,node==0?extra:NULL,node==0?44-s->shape[0]:0,node>=7&&node%2);
    }
    return 0;
}

static int next_round(fm08_uefa_qualifying_state *s,int only_draw)
{
    int node,field[128],extra[16],n,i;
    for(node=0;node<19;++node){
        if(s->completed&(1u<<node))continue;
        if(s->drawn&(1u<<node))return only_draw?0:play_round(s,node);
        n=fm08_uefa_qualifying_field(s,node,field,128);
        if(n==-2)continue;if(n<0)return 0;
        for(i=0;i<n/2;++i){int t=field[i];field[i]=field[n-1-i];field[n-1-i]=t;}
        for(i=0;i<16;++i)extra[i]=i;
        if(!fm08_uefa_qualifying_draw(s,node,field,n,node==0?extra:NULL,node==0?44-s->shape[0]:0))return 0;
        return only_draw?1:play_round(s,node);
    }
    return 0;
}

static int self_checks(void)
{
    static const int shapes[3][4]={{42,10,24,106},{43,11,24,106},{44,10,24,106}};
    fm08_uefa_qualifying_state s,before,tampered;int direct[22][128],field[128],phase[108],out[128];
    int test,i,j,uid,n,m,k,jj,l,e,q,count,played,packet_size=(int)sizeof s;unsigned int revision;
    CHECK(packet_size==25964,"qualifier transport has exact fixed x86 layout");
    for(test=0;test<3;++test){
        int sizes[22]={0};n=shapes[test][0];m=shapes[test][1];k=shapes[test][2];jj=shapes[test][3];l=m-8;e=k-22+2*l;q=164+4*l-2*e-jj;
        sizes[0]=2*(n-28);sizes[1]=52-n;sizes[3]=4;sizes[4]=2*m-16;sizes[5]=16-m;
        sizes[7]=2*e;sizes[8]=44-4*l-k;sizes[9]=3;sizes[11]=5;sizes[12]=jj-q;sizes[13]=q;sizes[15]=5;sizes[19]=29;sizes[20]=13;
        memset(direct,0,sizeof direct);uid=1001;
        for(i=0;i<22;++i)for(j=0;j<sizes[i];++j)direct[i][j]=uid++;
        CHECK(fm08_uefa_qualifying_init(2008,shapes[test],&direct[0][0],&s),"all direct country allocations initialize native annual graph");
        before=s;for(i=0;i<128;++i)out[i]=-777;
        CHECK(fm08_uefa_qualifying_field(&s,19,out,128)==-2&&out[0]==-777&&!memcmp(&before,&s,sizeof s),"phase waits for real qualifying outcomes without mutating state/output");
        played=0;
        while(s.completed!=0x7FFFFu){revision=s.revision;CHECK(next_round(&s,0),"native graph advances from stage-reader outcomes");CHECK(s.revision==revision+2,"round draw and result advance revision once");++played;}
        CHECK(played>0&&fm08_uefa_qualifying_validate(&s),"whole native qualifying graph completes for supported holder-adjusted shapes");
        count=0;
        for(i=19;i<22;++i){CHECK(fm08_uefa_qualifying_field(&s,i,field,128)==36,"each final native league phase has36 clubs");memcpy(phase+count,field,36*sizeof(int));count+=36;}
        for(i=0;i<108;++i)for(j=0;j<i;++j)CHECK(phase[i]!=phase[j],"no club occupies two final European phases");
        before=s;
        CHECK(!fm08_uefa_qualifying_complete(&s,2007,0,6,s.winners[0],sizes[0]/2)&&!memcmp(&before,&s,sizeof s),"old season native result cannot change annual state");
        CHECK(fm08_uefa_qualifying_complete(&s,2008,0,6,s.winners[0],sizes[0]/2)&&!memcmp(&before,&s,sizeof s),"duplicate native completion is idempotent");
        tampered=s;tampered.winners[0][0]=999999;
        CHECK(!fm08_uefa_qualifying_validate(&tampered),"foreign qualifier winner rejected on restore");
        tampered=s;tampered.direct[0][0]=tampered.direct[1][0];
        CHECK(!fm08_uefa_qualifying_validate(&tampered),"duplicated cross-cup direct entrant rejected");
        tampered=s;tampered.revision++;
        CHECK(!fm08_uefa_qualifying_validate(&tampered),"tampered qualifier event revision rejected");
        CHECK(fm08_uefa_qualifying_init_forecast(2008,shapes[test],&direct[0][0],&s)&&s.abi==2,
            "forecast protocol initializes without changing the legacy25964-byte envelope");
        before=s;CHECK(next_forecast(&s,2)&&fm08_uefa_qualifying_failed_node(&s)==0
            &&fm08_uefa_qualifying_revision(&s)==1,"spent failed draw attempt is recorded as one durable event");
        tampered=s;CHECK(fm08_uefa_qualifying_fail_attempt(&s,0)&&!memcmp(&tampered,&s,sizeof s)
            &&!next_forecast(&s,0),"saved failed draw cannot retry RNG or advance a second time");
        s=before;played=0;
        while(s.drawn!=0x7FFFFu){
            revision=fm08_uefa_qualifying_revision(&s);CHECK(next_forecast(&s,0),"next round can be drawn from frozen unresolved source ties");
            CHECK(fm08_uefa_qualifying_revision(&s)==revision+1,"future draw advances exactly one event independent of exception bits");++played;
        }
        CHECK(played>0&&!s.completed&&fm08_uefa_qualifying_exceptions(&s),
            "all19 qualifying draws and country exception markers can precede the first actual result");
        before=s;out[0]=-777;
        CHECK(fm08_uefa_qualifying_pair_uids(&s,1,out,128)==-2&&out[0]==-777&&!memcmp(&s,&before,sizeof s),
            "unresolved source tokens are never supplied as native TEAM UIDs");
        tampered=s;tampered.pairs[1][0]=-2433;
        CHECK(!fm08_uefa_qualifying_validate(&tampered),"foreign source-tie token cannot enter a saved draw");
        while(s.completed!=0x7FFFFu){
            revision=fm08_uefa_qualifying_revision(&s);CHECK(next_forecast(&s,1),"actual stage winners resolve pre-drawn future pairings without redrawing");
            CHECK(fm08_uefa_qualifying_revision(&s)==revision+1,"actual qualifying result advances once without disturbing frozen future draws");
        }
        count=0;for(i=19;i<22;++i){CHECK(fm08_uefa_qualifying_field(&s,i,field,128)==36,
            "pre-drawn forecast graph yields each complete36-club phase after actual native results");memcpy(phase+count,field,36*sizeof(int));count+=36;}
        for(i=0;i<108;++i)for(j=0;j<i;++j)CHECK(phase[i]!=phase[j],"resolved future draws cannot duplicate a club between final phases");
    }
    printf("PASS %d native qualifier checks; actual x86 graph/stage reader, owned objects, no FM\n",checks);return 0;
}

int wmain(int argc,wchar_t **argv)
{
    fm08_uefa_qualifying_state s;DWORD count,payload_size=sizeof s;HANDLE file;int result,phases[108],i;
    fm08_uefa_qualifier_metadata metadata;
    struct { int node,count;fm08_uefa_qualifier_side sides[128]; } resolved;
    const void *payload=&s;
    if(argc==1)return self_checks();
    if(argc!=4)return 2;
    file=CreateFileW(argv[2],GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return 3;
    result=GetFileSize(file,NULL)==sizeof s+(!_wcsicmp(argv[1],L"metadata")?sizeof metadata:0)
        &&ReadFile(file,&s,sizeof s,&count,NULL)&&count==sizeof s;
    if(result&&!_wcsicmp(argv[1],L"metadata"))result=ReadFile(file,&metadata,sizeof metadata,&count,NULL)&&count==sizeof metadata;
    CloseHandle(file);if(!result||!fm08_uefa_qualifying_validate(&s))return 4;
    if(!_wcsicmp(argv[1],L"metadata")){
        memset(&resolved,0,sizeof resolved);resolved.node=(s.drawn&1u)?1:0;
        resolved.count=fm08_uefa_qualifier_field_sides(&s,&metadata,resolved.node,resolved.sides,128);
        result=resolved.count>0;payload=&resolved;payload_size=8+resolved.count*sizeof resolved.sides[0];
    }
    else if(!_wcsicmp(argv[1],L"draw"))result=next_round(&s,1);
    else if(!_wcsicmp(argv[1],L"step"))result=next_round(&s,0);
    else if(!_wcsicmp(argv[1],L"forecast_draw"))result=next_forecast(&s,0);
    else if(!_wcsicmp(argv[1],L"forecast_step"))result=next_forecast(&s,1);
    else if(!_wcsicmp(argv[1],L"forecast_fail"))result=next_forecast(&s,2);
    else if(!_wcsicmp(argv[1],L"fields")){
        result=1;for(i=0;i<3;++i)if(fm08_uefa_qualifying_field(&s,19+i,phases+i*36,36)!=36)result=0;
        payload=phases;payload_size=sizeof phases;
    }
    else return 5;
    if(!result||!fm08_uefa_qualifying_validate(&s))return 6;
    file=CreateFileW(argv[3],GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return 7;
    result=WriteFile(file,payload,payload_size,&count,NULL)&&count==payload_size&&FlushFileBuffers(file);
    CloseHandle(file);return result?0:8;
}
