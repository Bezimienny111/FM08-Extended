#include "Fm08UefaQualifying.h"
#include <limits.h>
#include <string.h>

typedef struct { int source, loser, target, teams; } feed;
typedef struct { fm08_uefa_qualifying_node nodes[22]; feed feeds[40]; int count, extra; } graph;
static int make_graph(const int *shape, graph *g)
{
    int n,m,k,j,l,c,e,q,i,t,inc[22]={0},wins[19]={0},losses[19]={0};
    if(!shape||!g)return 0;
    n=shape[0];m=shape[1];k=shape[2];j=shape[3];
    if(n<36||n>44||m<8||m>16||k<0||k>256||j<0||j>512)return 0;
    l=m-8;c=n-28;e=k-22+2*l;q=164+4*l-2*e-j;
    memset(g,0,sizeof *g);g->extra=16-c;
#define NODE(a,b,d) do{g->nodes[a].teams=(b);g->nodes[a].direct=(d);}while(0)
    NODE(0,2*c,2*c);NODE(1,24,52-n);NODE(2,12,0);NODE(3,10,4);
    NODE(4,2*m-16,2*m-16);NODE(5,8,16-m);NODE(6,4,0);
    NODE(7,2*e,2*e);NODE(8,22-2*l,44-4*l-k);NODE(9,14,3);NODE(10,12,0);NODE(11,24,5);
    NODE(12,j-q,j-q);NODE(13,82+2*l,q);NODE(14,52,0);NODE(15,38,5);
    NODE(16,2*c-16,0);NODE(17,8,0);NODE(18,10,0);
    NODE(19,36,29);NODE(20,36,13);NODE(21,36,0);
#undef NODE
    for(i=0;i<22;++i){
        fm08_uefa_qualifying_node *a=&g->nodes[i];
        a->cup=i<7||i==19?0:i<12||i==20?1:2;
        a->native_stage=i>=19?0:i<7?i+6:i<12?i-1:i-6;
        if(a->teams<0||a->teams>128||a->teams%2||a->direct<0||a->direct>a->teams)return 0;
    }
#define FEED(a,b,d,z) do{t=(z);if(t<0||g->count>=40)return 0;if(t){feed *f=&g->feeds[g->count++];f->source=(a);f->loser=(b);f->target=(d);f->teams=t;inc[d]+=t;if(b)losses[a]+=t;else wins[a]+=t;}}while(0)
    FEED(0,0,1,c);FEED(1,0,2,12);FEED(2,0,3,6);FEED(3,0,19,5);
    FEED(4,0,5,l);FEED(5,0,6,4);FEED(6,0,19,2);
    FEED(0,1,16,2*c-16);FEED(0,1,17,16-c);
    FEED(1,1,10,12);FEED(2,1,11,6);FEED(3,1,20,5);
    FEED(4,1,9,l);FEED(5,1,20,4);FEED(6,1,20,2);
    FEED(7,0,8,e);FEED(8,0,9,11-l);FEED(9,0,11,7);FEED(10,0,11,6);FEED(11,0,20,12);
    FEED(7,1,13,e);FEED(8,1,14,11-l);FEED(9,1,15,7);FEED(10,1,18,6);FEED(11,1,21,12);
    FEED(12,0,13,(j-q)/2);FEED(13,0,14,41+l);FEED(14,0,15,26);FEED(15,0,21,19);
    FEED(16,0,17,c-8);FEED(17,0,18,4);FEED(18,0,21,5);
#undef FEED
    for(i=0;i<22;++i){
        if(inc[i]+g->nodes[i].direct!=g->nodes[i].teams)return 0;
        if(i<19&&(wins[i]!=g->nodes[i].teams/2||losses[i]!=(i<12?g->nodes[i].teams/2:0)))return 0;
    }
    return 1;
}

static int contains(const int *uids,int count,int uid)
{int i;for(i=0;i<count;++i)if(uids[i]==uid)return 1;return 0;}

unsigned int __cdecl fm08_uefa_qualifying_revision(const fm08_uefa_qualifying_state *s)
{return !s?0:s->abi==2?s->revision&255u:s->revision;}
unsigned int __cdecl fm08_uefa_qualifying_exceptions(const fm08_uefa_qualifying_state *s)
{return s&&s->abi==2?(s->revision>>8)&0x7FFFFu:0;}
int __cdecl fm08_uefa_qualifying_failed_node(const fm08_uefa_qualifying_state *s)
{return s&&s->abi==2?(int)(s->revision>>27)-1:-1;}
static int forecast_core(const fm08_uefa_qualifying_state *s,const graph *g,int node,int *out)
{
    int field[128],n=g->nodes[node].direct,i,j,taken,token;
    memcpy(field,s->direct[node],(size_t)n*sizeof(int));
    for(i=0;i<g->count;++i){
        const feed *f=&g->feeds[i];if(f->target!=node)continue;
        if(!(s->drawn&(1u<<f->source)))return -2;
        taken=0;
        for(j=0;j<g->nodes[f->source].teams/2;++j){
            if(f->source==0&&f->loser&&((f->target==17)!=contains(s->extra_ties,s->extra_count,j)))continue;
            token=-1-((f->source*64+j)*2+f->loser);
            if(n>=128||contains(field,n,token))return -1;
            field[n++]=token;++taken;
        }
        if(taken!=f->teams)return -1;
    }
    if(n!=g->nodes[node].teams)return -1;
    memcpy(out,field,(size_t)n*sizeof(int));return n;
}
static int resolve_token(const fm08_uefa_qualifying_state *s,const graph *g,int token,int depth)
{
    int code,node,tie,loser,winner,a,b;
    if(token>0){int i;for(i=0;i<22;++i)if(contains(s->direct[i],g->nodes[i].direct,token))return token;return -1;}
    if(token==0||token<-(19*64*2)||depth>19)return -1;
    code=-token-1;node=code/128;tie=(code/2)%64;loser=code&1;
    if(node>=19||tie>=g->nodes[node].teams/2||!(s->drawn&(1u<<node)))return -1;
    if(!(s->completed&(1u<<node)))return -2;
    a=resolve_token(s,g,s->pairs[node][tie*2],depth+1);
    b=resolve_token(s,g,s->pairs[node][tie*2+1],depth+1);
    winner=s->winners[node][tie];
    if(a<=0||b<=0||a==b||(winner!=a&&winner!=b))return -1;
    return loser?(winner==a?b:a):winner;
}

static int field_core(const fm08_uefa_qualifying_state *s,const graph *g,int node,int *out)
{
    int result[128],n=g->nodes[node].direct,i,j,taken;
    if(s->abi==2){
        n=forecast_core(s,g,node,result);if(n<0)return n;
        for(i=0;i<n;++i){int uid=resolve_token(s,g,result[i],0);if(uid<0)return uid;result[i]=uid;
            if(uid<=0||contains(result,i,uid))return -1;}
        memcpy(out,result,(size_t)n*sizeof(int));return n;
    }
    memcpy(result,s->direct[node],(size_t)n*sizeof(int));
    for(i=0;i<g->count;++i){
        const feed *f=&g->feeds[i];
        if(f->target!=node)continue;
        if(!(s->completed&(1u<<f->source)))return -2;
        taken=0;
        for(j=0;j<g->nodes[f->source].teams/2;++j){
            int a=s->pairs[f->source][2*j],b=s->pairs[f->source][2*j+1],winner=s->winners[f->source][j];
            int uid=f->loser?(winner==a?b:a):winner;
            if(f->source==0&&f->loser){
                int extra=contains(s->extra_ties,s->extra_count,j);
                if((f->target==17)!=extra)continue;
            }
            if(n>=128||uid<=0||contains(result,n,uid))return -1;
            result[n++]=uid;++taken;
        }
        if(taken!=f->teams)return -1;
    }
    if(n!=g->nodes[node].teams)return -1;
    memcpy(out,result,(size_t)n*sizeof(int));return n;
}

static int validate(const fm08_uefa_qualifying_state *s,graph *g)
{
    int i,j,k,a,b,field[128];unsigned int revision=0;
    if(!s||(s->abi!=1&&s->abi!=2)||s->bytes!=sizeof *s||s->season<1900||s->season>2200
        ||!make_graph(s->shape,g)||(s->drawn>>19)||(s->completed>>19)||(s->completed&~s->drawn))return 0;
    if(s->drawn&1u){
        if(s->extra_count!=g->extra)return 0;
        for(i=0;i<s->extra_count;++i)if(s->extra_ties[i]<0||s->extra_ties[i]>=g->nodes[0].teams/2
            ||contains(s->extra_ties,i,s->extra_ties[i]))return 0;
    }else if(s->extra_count!=-1)return 0;
    for(i=s->extra_count<0?0:s->extra_count;i<16;++i)if(s->extra_ties[i])return 0;
    for(i=0;i<22;++i){
        for(j=0;j<128;++j){
            a=s->direct[i][j];if(j>=g->nodes[i].direct){if(a)return 0;continue;}
            if(a<=0)return 0;
            for(k=0;k<=i;++k)if(contains(s->direct[k],k==i?j:g->nodes[k].direct,a))return 0;
        }
        if(i>=19)continue;
        a=(s->drawn&(1u<<i))!=0;b=(s->completed&(1u<<i))!=0;
        if(!g->nodes[i].teams){if(!a||!b)return 0;}else revision+=(unsigned int)(a+b);
        if(a){
            if((s->abi==2?forecast_core(s,g,i,field):field_core(s,g,i,field))!=g->nodes[i].teams)return 0;
            for(j=0;j<g->nodes[i].teams;++j)
                if(!contains(field,g->nodes[i].teams,s->pairs[i][j])||contains(s->pairs[i],j,s->pairs[i][j]))return 0;
        }
        for(j=a?g->nodes[i].teams:0;j<128;++j)if(s->pairs[i][j])return 0;
        for(j=0;j<64;++j){
            int w=s->winners[i][j];
            if(!b||j>=g->nodes[i].teams/2){if(w)return 0;continue;}
            a=s->abi==2?resolve_token(s,g,s->pairs[i][2*j],0):s->pairs[i][2*j];
            b=s->abi==2?resolve_token(s,g,s->pairs[i][2*j+1],0):s->pairs[i][2*j+1];
            if(a<=0||b<=0||a==b||(w!=a&&w!=b))return 0;
        }
    }
    if(s->abi==1)return revision==s->revision;
    {
        unsigned int exceptions=fm08_uefa_qualifying_exceptions(s);int failed=fm08_uefa_qualifying_failed_node(s);
        if((exceptions&~s->drawn)||(exceptions&127u)||failed>=19)return 0;
        if(failed>=0){
            if((s->drawn&(1u<<failed))||!g->nodes[failed].teams||forecast_core(s,g,failed,field)!=g->nodes[failed].teams)return 0;
            ++revision;
        }
        return revision==fm08_uefa_qualifying_revision(s);
    }
}

int __cdecl fm08_uefa_qualifying_validate(const fm08_uefa_qualifying_state *s)
{graph g;return validate(s,&g);}

int __cdecl fm08_uefa_qualifying_init(int season,const int *shape,const int *direct,fm08_uefa_qualifying_state *out)
{
    fm08_uefa_qualifying_state candidate;graph g;int i;
    if(!out||!direct||!make_graph(shape,&g))return 0;
    memset(&candidate,0,sizeof candidate);candidate.abi=1;candidate.bytes=sizeof candidate;candidate.season=season;
    memcpy(candidate.shape,shape,sizeof candidate.shape);memcpy(candidate.direct,direct,sizeof candidate.direct);candidate.extra_count=-1;
    for(i=0;i<19;++i)if(!g.nodes[i].teams)candidate.drawn|=1u<<i,candidate.completed|=1u<<i;
    if(!validate(&candidate,&g))return 0;
    memcpy(out,&candidate,sizeof candidate);return 1;
}
int __cdecl fm08_uefa_qualifying_init_forecast(int season,const int *shape,const int *direct,fm08_uefa_qualifying_state *out)
{
    fm08_uefa_qualifying_state candidate;
    if(!out||!fm08_uefa_qualifying_init(season,shape,direct,&candidate))return 0;
    candidate.abi=2;if(!fm08_uefa_qualifying_validate(&candidate))return 0;
    memcpy(out,&candidate,sizeof candidate);return 1;
}
int __cdecl fm08_uefa_qualifying_node_info(const fm08_uefa_qualifying_state *s,int node,fm08_uefa_qualifying_node *out)
{graph g;if(!out||node<0||node>=22||!validate(s,&g))return 0;*out=g.nodes[node];return 1;}
int __cdecl fm08_uefa_qualifying_field(const fm08_uefa_qualifying_state *s,int node,int *out,int capacity)
{graph g;if(!out||node<0||node>=22||!validate(s,&g)||capacity<g.nodes[node].teams)return -1;return field_core(s,&g,node,out);}
int __cdecl fm08_uefa_qualifying_forecast_field(const fm08_uefa_qualifying_state *s,int node,int *out,int capacity)
{graph g;if(!out||node<0||node>=22||!validate(s,&g)||s->abi!=2||capacity<g.nodes[node].teams)return -1;return forecast_core(s,&g,node,out);}
int __cdecl fm08_uefa_qualifying_resolve_token(const fm08_uefa_qualifying_state *s,int token)
{graph g;if(!validate(s,&g)||s->abi!=2)return -1;return resolve_token(s,&g,token,0);}
int __cdecl fm08_uefa_qualifying_pair_uids(const fm08_uefa_qualifying_state *s,int node,int *out,int capacity)
{
    graph g;int i,n,field[128];
    if(!out||node<0||node>=19||!validate(s,&g)||!(s->drawn&(1u<<node))||capacity<g.nodes[node].teams)return -1;
    n=g.nodes[node].teams;
    for(i=0;i<n;++i){field[i]=s->abi==2?resolve_token(s,&g,s->pairs[node][i],0):s->pairs[node][i];
        if(field[i]<0)return field[i];if(field[i]==0||contains(field,i,field[i]))return -1;}
    memcpy(out,field,(size_t)n*sizeof(int));return n;
}

int __cdecl fm08_uefa_qualifying_draw(fm08_uefa_qualifying_state *s,int node,const int *pairs,int teams,const int *extra,int extra_count)
{return fm08_uefa_qualifying_draw_marked(s,node,pairs,teams,extra,extra_count,0);}
int __cdecl fm08_uefa_qualifying_draw_marked(fm08_uefa_qualifying_state *s,int node,const int *pairs,int teams,const int *extra,int extra_count,int exception)
{
    fm08_uefa_qualifying_state candidate;graph g;int field[128],i;
    if(!pairs||node<0||node>=19||!validate(s,&g)||teams!=g.nodes[node].teams
        ||(exception!=0&&exception!=1)||(exception&&(s->abi!=2||node<7||teams<2))
        ||(s->abi==2?forecast_core(s,&g,node,field):field_core(s,&g,node,field))!=teams
        ||(node==0?(extra_count!=g.extra||(extra_count&&!extra)):extra_count!=0))return 0;
    for(i=0;i<teams;++i)if(!contains(field,teams,pairs[i])||contains(pairs,i,pairs[i]))return 0;
    if(s->drawn&(1u<<node))return !memcmp(s->pairs[node],pairs,(size_t)teams*sizeof(int))
        &&((fm08_uefa_qualifying_exceptions(s)&(1u<<node))!=0)==exception
        &&(node!=0||extra_count==0||!memcmp(s->extra_ties,extra,(size_t)extra_count*sizeof(int)));
    if(s->revision==UINT_MAX||fm08_uefa_qualifying_failed_node(s)>=0)return 0;
    memcpy(&candidate,s,sizeof candidate);candidate.drawn|=1u<<node;++candidate.revision;
    memcpy(candidate.pairs[node],pairs,(size_t)teams*sizeof(int));
    if(exception)candidate.revision|=1u<<(8+node);
    if(node==0){candidate.extra_count=extra_count;if(extra_count)memcpy(candidate.extra_ties,extra,(size_t)extra_count*sizeof(int));}
    if(!validate(&candidate,&g))return 0;memcpy(s,&candidate,sizeof candidate);return 1;
}
int __cdecl fm08_uefa_qualifying_fail_attempt(fm08_uefa_qualifying_state *s,int node)
{
    fm08_uefa_qualifying_state candidate;graph g;int field[128];
    if(!validate(s,&g)||s->abi!=2||node<0||node>=19||!g.nodes[node].teams||(s->drawn&(1u<<node))
        ||forecast_core(s,&g,node,field)!=g.nodes[node].teams)return 0;
    if(fm08_uefa_qualifying_failed_node(s)>=0)return fm08_uefa_qualifying_failed_node(s)==node;
    memcpy(&candidate,s,sizeof candidate);candidate.revision|=(unsigned int)(node+1)<<27;++candidate.revision;
    if(!validate(&candidate,&g))return 0;memcpy(s,&candidate,sizeof candidate);return 1;
}
int __cdecl fm08_uefa_qualifying_complete(fm08_uefa_qualifying_state *s,int season,int cup,int stage,const int *winners,int count)
{
    fm08_uefa_qualifying_state candidate;graph g;int node;
    if(!winners||!validate(s,&g)||s->season!=season)return 0;
    for(node=0;node<19;++node)if(g.nodes[node].cup==cup&&g.nodes[node].native_stage==stage)break;
    if(node==19||!(s->drawn&(1u<<node))||count!=g.nodes[node].teams/2)return 0;
    if(s->completed&(1u<<node))return !memcmp(s->winners[node],winners,(size_t)count*sizeof(int));
    if(s->revision==UINT_MAX)return 0;
    memcpy(&candidate,s,sizeof candidate);candidate.completed|=1u<<node;++candidate.revision;
    memcpy(candidate.winners[node],winners,(size_t)count*sizeof(int));
    if(!validate(&candidate,&g))return 0;memcpy(s,&candidate,sizeof candidate);return 1;
}
