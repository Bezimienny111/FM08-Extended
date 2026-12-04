#include "Fm08UefaQualifierDraw.h"
#include <string.h>
#include <limits.h>

// Port of pinned OpenFM comphost_generic.c qd_cmp/qd_clash/qd_dfs/qd_draw
// and xdraw_pick; no FM07 addresses, native objects, file IO or OS RNG.
#define QDRAW_STEPS 200000
typedef struct { compdraw_rnd_t next;void *context;int bad; } draw_random;
int __cdecl fm08_uefa_game_rng_binding_valid(void)
{
    static const unsigned char bound_signature[]={0x56,0x8B,0xF1,0x8A,0x86,0xD0,0x09,0,0,0x84,0xC0,0x57,0x74,0x0F};
    static const unsigned char core_signature[]={0x83,0xB9,0xC0,0x09,0,0,0x01,0x7D,0x05,0xE8};
    const unsigned char *object=(const unsigned char *)0x01B212B8;
    int remaining=*(const int *)(object+0x9C8);
    return !memcmp((const void *)0x00F56800,bound_signature,sizeof bound_signature)
        &&!memcmp((const void *)0x00F566E0,core_signature,sizeof core_signature)
        // F56C30 installs GLOBAL_RANDOM at the fixed game-global address.
        // CAA8/CA9C belong to its RANDOM base, not the completed global object.
        &&*(const unsigned int *)object==0x0166CAC0u&&*(const unsigned int *)(object+4)==0x0166CAB4u
        &&object[0x9D0]<=1&&(!object[0x9D0]||*(const unsigned int *)(object+0x9D4)==0x0166C9DCu)
        &&remaining>=0&&remaining<=624;
}
int __cdecl fm08_uefa_game_rng(void *context,int bound)
{
    typedef int (__fastcall *native_rng)(void *,void *,int);
    int result;
    // The native core doubles its bound as a signed32 intermediate.
    if(context!=(void *)0x01B212B8||bound<1||bound>INT_MAX/2||!fm08_uefa_game_rng_binding_valid())return -1;
    result=((native_rng)0x00F56800)(context,NULL,bound);
    return result>=0&&result<bound?result:-1;
}
static int pick(draw_random *rng,int bound)
{
    int value;
    if(rng->bad||bound<1){rng->bad=1;return 0;}
    value=rng->next(rng->context,bound);
    if(value<0||value>=bound){rng->bad=1;return 0;}
    return value;
}
static int side_valid(const fm08_uefa_qualifier_side *s)
{
    int i,j;
    if(!s||!s->token||s->representative_uid<=0||s->coefficient_milli<0||s->coefficient_order<1
        ||s->nation_count<1||s->nation_count>FM08_UEFA_QDRAW_MAX_NATIONS)return 0;
    for(i=0;i<FM08_UEFA_QDRAW_MAX_NATIONS;++i){
        if(i>=s->nation_count){if(s->nations[i])return 0;continue;}
        if(s->nations[i]<=0)return 0;
        for(j=0;j<i;++j)if(s->nations[i]==s->nations[j])return 0;
    }
    return 1;
}
static int coherent(const fm08_uefa_qualifier_side *a,const fm08_uefa_qualifier_side *b)
{
    if(a->representative_uid==b->representative_uid)
        return a->coefficient_milli==b->coefficient_milli&&a->coefficient_order==b->coefficient_order;
    if(a->coefficient_order==b->coefficient_order)return 0;
    if(a->coefficient_milli!=b->coefficient_milli)
        return (a->coefficient_milli>b->coefficient_milli)==(a->coefficient_order<b->coefficient_order);
    return 1;
}
static int compare(const fm08_uefa_qualifier_side *a,const fm08_uefa_qualifier_side *b)
{
    if(a->coefficient_milli!=b->coefficient_milli)return a->coefficient_milli>b->coefficient_milli?-1:1;
    return a->coefficient_order<b->coefficient_order?-1:a->coefficient_order>b->coefficient_order;
}
int __cdecl fm08_uefa_qualifier_metadata_valid(const fm08_uefa_qualifying_state *s,
    const fm08_uefa_qualifier_metadata *m)
{
    int i,j,node,total=0;fm08_uefa_qualifying_node n;
    if(!s||!m||m->abi!=1||m->bytes!=sizeof *m||m->season!=s->season||m->count<1
        ||m->count>FM08_UEFA_QDRAW_MAX_CLUBS||!fm08_uefa_qualifying_validate(s))return 0;
    for(i=0;i<FM08_UEFA_QDRAW_MAX_CLUBS;++i){
        const fm08_uefa_qualifier_club *c=&m->clubs[i];
        if(i>=m->count){if(c->uid||c->nation||c->coefficient_milli||c->order)return 0;continue;}
        if(c->uid<=0||c->nation<=0||c->coefficient_milli<0||c->order!=i+1
            ||(i&&m->clubs[i-1].coefficient_milli<c->coefficient_milli))return 0;
        for(j=0;j<i;++j)if(m->clubs[j].uid==c->uid)return 0;
    }
    for(node=0;node<22;++node){
        if(!fm08_uefa_qualifying_node_info(s,node,&n))return 0;
        total+=n.direct;
        for(i=0;i<n.direct;++i){for(j=0;j<m->count&&m->clubs[j].uid!=s->direct[node][i];++j){}
            if(j==m->count)return 0;}
    }
    return total==m->count;
}
static int token_side(const fm08_uefa_qualifying_state *s,const fm08_uefa_qualifier_metadata *m,
    int token,int depth,fm08_uefa_qualifier_side *out)
{
    int i,resolved,node,tie,loser;fm08_uefa_qualifying_node n;fm08_uefa_qualifier_side a,b;
    if(!token||depth>19)return 0;
    // Legacy protocol1 fields already contain checked actual UIDs. The
    // protocol2 token resolver deliberately rejects protocol1 images.
    resolved=token>0?token:fm08_uefa_qualifying_resolve_token(s,token);
    if(resolved>0){
        for(i=0;i<m->count&&m->clubs[i].uid!=resolved;++i){}
        if(i==m->count)return 0;
        memset(out,0,sizeof *out);out->token=token;out->representative_uid=resolved;
        out->coefficient_milli=m->clubs[i].coefficient_milli;out->coefficient_order=m->clubs[i].order;
        out->nation_count=1;out->nations[0]=m->clubs[i].nation;return 1;
    }
    if(token>0||token<-2432)return 0;
    i=-1-token;loser=i&1;i/=2;node=i/64;tie=i%64;
    if(node>=19||!(s->drawn&(1u<<node))||!fm08_uefa_qualifying_node_info(s,node,&n)
        ||tie>=n.teams/2||!token_side(s,m,s->pairs[node][tie*2],depth+1,&a)
        ||!token_side(s,m,s->pairs[node][tie*2+1],depth+1,&b))return 0;
    return fm08_uefa_qualifier_side_merge(token,&a,&b,loser,out);
}
int __cdecl fm08_uefa_qualifier_field_sides(const fm08_uefa_qualifying_state *s,
    const fm08_uefa_qualifier_metadata *m,int node,fm08_uefa_qualifier_side *out,int capacity)
{
    fm08_uefa_qualifier_side sides[128];int field[128],n,i;
    if(!out||!fm08_uefa_qualifier_metadata_valid(s,m))return -1;
    n=s->abi==2?fm08_uefa_qualifying_forecast_field(s,node,field,128):fm08_uefa_qualifying_field(s,node,field,128);
    if(n<0)return n;
    if(capacity<n)return -1;
    for(i=0;i<n;++i)if(!token_side(s,m,field[i],0,&sides[i]))return -1;
    memcpy(out,sides,(size_t)n*sizeof sides[0]);return n;
}
int __cdecl fm08_uefa_qualifier_side_merge(int token,const fm08_uefa_qualifier_side *a,
    const fm08_uefa_qualifier_side *b,int loser,fm08_uefa_qualifier_side *out)
{
    fm08_uefa_qualifier_side candidate;int i,j;
    if(!out||!token||(loser!=0&&loser!=1)||!side_valid(a)||!side_valid(b)||!coherent(a,b))return 0;
    candidate=*((compare(a,b)<=0)!=loser?a:b);candidate.token=token;
    for(i=0;i<b->nation_count;++i){
        for(j=0;j<candidate.nation_count&&candidate.nations[j]!=b->nations[i];++j){}
        if(j==candidate.nation_count){if(j==FM08_UEFA_QDRAW_MAX_NATIONS)return 0;candidate.nations[candidate.nation_count++]=b->nations[i];}
    }
    for(i=0;i<a->nation_count;++i){
        for(j=0;j<candidate.nation_count&&candidate.nations[j]!=a->nations[i];++j){}
        if(j==candidate.nation_count){if(j==FM08_UEFA_QDRAW_MAX_NATIONS)return 0;candidate.nations[candidate.nation_count++]=a->nations[i];}
    }
    *out=candidate;return 1;
}
static int clash(const fm08_uefa_qualifier_side *a,const fm08_uefa_qualifier_side *b)
{
    int i,j;
    for(i=0;i<a->nation_count;++i)for(j=0;j<b->nation_count;++j)if(a->nations[i]==b->nations[j])return 1;
    return 0;
}
static int pair_search(int at,int count,const int *seeded,const int *unseeded,int *used,int *mate,
    const fm08_uefa_qualifier_side *sides,int associations,int *steps,draw_random *rng)
{
    int candidates[64],n=0,i,j,t;
    if(at==count)return !rng->bad;
    for(i=0;i<count;++i)if(!used[i]&&(!associations||!clash(&sides[seeded[at]],&sides[unseeded[i]])))candidates[n++]=i;
    while(n>0&&++*steps<QDRAW_STEPS){
        t=pick(rng,n);if(rng->bad)return 0;
        j=candidates[t];candidates[t]=candidates[--n];used[j]=1;mate[at]=j;
        if(pair_search(at+1,count,seeded,unseeded,used,mate,sides,associations,steps,rng))return 1;
        used[j]=0;
    }
    return 0;
}
int __cdecl fm08_uefa_qualifier_draw(int node,const fm08_uefa_qualifier_side *sides,int teams,
    int extra_wanted,int allow_fallback,compdraw_rnd_t random,void *context,fm08_uefa_qualifier_draw_result *out)
{
    fm08_uefa_qualifier_draw_result candidate;draw_random rng;
    int order[128],seeded[64],unseeded[64],mate[64],used[64]={0},extra[64];
    int i,j,t,count,steps=0,association;
    if(!out||!sides||!random||node<0||node>=19||teams<2||teams>128||teams%2
        ||extra_wanted<0||extra_wanted>16||extra_wanted>teams/2||(node&&extra_wanted)
        ||(allow_fallback!=0&&allow_fallback!=1))return 0;
    for(i=0;i<teams;++i){
        if(!side_valid(&sides[i]))return 0;
        for(j=0;j<i;++j)if(sides[i].token==sides[j].token||!coherent(&sides[i],&sides[j]))return 0;
        for(j=i;j>0&&compare(&sides[i],&sides[order[j-1]])<0;--j)order[j]=order[j-1];
        order[j]=i;
    }
    memset(&candidate,0,sizeof candidate);rng.next=random;rng.context=context;rng.bad=0;
    count=teams/2;association=node>=7;
    for(i=0;i<count;++i)extra[i]=i;
    // Same once-per-round CL Q1 extra draw, sampled without replacement.
    for(i=0;i<extra_wanted;++i){
        j=i+pick(&rng,count-i);if(rng.bad)return 0;
        t=extra[i];extra[i]=extra[j];extra[j]=t;candidate.extra_ties[i]=extra[i];
    }
    candidate.extra_count=extra_wanted;
    for(i=0;i<count;++i){seeded[i]=order[i];unseeded[i]=order[count+i];}
    for(i=count-1;i>0;--i){
        j=pick(&rng,i+1);if(rng.bad)return 0;t=seeded[i];seeded[i]=seeded[j];seeded[j]=t;
    }
    if(!pair_search(0,count,seeded,unseeded,used,mate,sides,association,&steps,&rng)){
        if(rng.bad||!association||!allow_fallback)return 0;
        candidate.association_fallback=1;candidate.steps=steps;steps=0;memset(used,0,sizeof used);
        if(!pair_search(0,count,seeded,unseeded,used,mate,sides,0,&steps,&rng))return 0;
    }
    candidate.steps+=steps;
    for(i=0;i<count;++i){
        j=pick(&rng,2);if(rng.bad)return 0;
        candidate.pairs[i*2]=sides[j?unseeded[mate[i]]:seeded[i]].token;
        candidate.pairs[i*2+1]=sides[j?seeded[i]:unseeded[mate[i]]].token;
    }
    memcpy(out,&candidate,sizeof candidate);return 1;
}
