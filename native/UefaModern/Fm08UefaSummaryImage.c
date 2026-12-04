#include "Fm08UefaSummaryImage.h"
#include <string.h>
typedef unsigned char byte;
typedef char summary_header32[sizeof(fm08_uefa_summary_header)==32?1:-1];
typedef char summary_country64[sizeof(fm08_uefa_summary_country)==64?1:-1];
typedef char summary_entry32[sizeof(fm08_uefa_summary_entry)==32?1:-1];
typedef char summary_notice48[sizeof(fm08_uefa_summary_notice)==48?1:-1];
static int cup_index(int uid){return uid==1301394?0:uid==1301396?1:uid==99000001?2:-1;}
static int season_valid(int n){return n>=1901&&n<=2200;}
static int key_before(int ys,int ns,int y,int n){return ys<y||(ys==y&&ns<n);}
static int country_index(const fm08_uefa_summary_view *v,int season,int nation)
{
    int lo=0,hi=(int)v->header->countries;
    while(lo<hi){int mid=lo+(hi-lo)/2;const fm08_uefa_summary_country *c=&v->countries[mid];
        if(key_before(c->season,c->nation,season,nation))lo=mid+1;else hi=mid;}
    return lo<(int)v->header->countries&&v->countries[lo].season==season&&v->countries[lo].nation==nation?lo:-1;
}
int __cdecl fm08_uefa_summary_country_at(const fm08_uefa_summary_view *v,int season,int nation,fm08_uefa_summary_country *out)
{
    int at;if(!v||!v->header||!out||(at=country_index(v,season,nation))<0)return 0;
    *out=v->countries[at];return 1;
}
int __cdecl fm08_uefa_summary_entries_at(const fm08_uefa_summary_view *v,int season,int nation,const fm08_uefa_summary_entry **out)
{
    unsigned int lo=0,hi,start,i;int count=0;if(!v||!v->header||!out||country_index(v,season,nation)<0)return -1;
    hi=v->header->entries;
    while(lo<hi){unsigned int mid=lo+(hi-lo)/2;const fm08_uefa_summary_entry *e=&v->entries[mid];
        if(key_before(e->season,e->nation,season,nation))lo=mid+1;else hi=mid;}
    start=lo;
    for(i=start;i<v->header->entries;++i){const fm08_uefa_summary_entry *e=&v->entries[i];
        if(e->season==season&&e->nation==nation)++count;else break;}
    *out=count?&v->entries[start]:NULL;return count;
}
int __cdecl fm08_uefa_summary_notices_at(const fm08_uefa_summary_view *v,int season,int nation,const fm08_uefa_summary_notice **out)
{
    unsigned int lo=0,hi,start,i;int count=0;if(!v||!v->header||!out||country_index(v,season,nation)<0)return -1;
    hi=v->header->notices;
    while(lo<hi){unsigned int mid=lo+(hi-lo)/2;const fm08_uefa_summary_notice *e=&v->notices[mid];
        if(key_before(e->season,e->nation,season,nation))lo=mid+1;else hi=mid;}
    start=lo;
    for(i=start;i<v->header->notices;++i){const fm08_uefa_summary_notice *e=&v->notices[i];
        if(e->season==season&&e->nation==nation)++count;else break;}
    *out=count?&v->notices[start]:NULL;return count;
}
int __cdecl fm08_uefa_summary_open(const void *data,unsigned int bytes,fm08_uefa_summary_view *out)
{
    fm08_uefa_summary_view v={0};const fm08_uefa_summary_header *h=data;
    unsigned __int64 expected;unsigned int i,j,entry_cursor=0,notice_cursor=0;int counts[6],unique[512],nunique=0,last_season=0;
    if(!data||!out||bytes<sizeof *h||bytes>FM08_UEFA_SUMMARY_MAX_BYTES)return 0;
    if(h->magic!=FM08_UEFA_SUMMARY_MAGIC||h->abi!=1||h->bytes!=bytes||h->reserved||h->seasons<1||h->seasons>301
        ||h->countries!=h->seasons*53||h->entries>h->seasons*512||h->notices>h->seasons*128)return 0;
    expected=32u+(unsigned __int64)h->seasons*4+(unsigned __int64)h->countries*64
        +(unsigned __int64)h->entries*32+(unsigned __int64)h->notices*48;
    if(expected!=bytes)return 0;
    v.header=h;v.seasons=(const int *)((const byte *)data+32);
    v.countries=(const fm08_uefa_summary_country *)(v.seasons+h->seasons);
    v.entries=(const fm08_uefa_summary_entry *)(v.countries+h->countries);
    v.notices=(const fm08_uefa_summary_notice *)(v.entries+h->entries);
    for(i=0;i<h->seasons;++i)if(!season_valid(v.seasons[i])||(i&&v.seasons[i-1]>=v.seasons[i]))return 0;
    for(i=0;i<h->countries;++i){const fm08_uefa_summary_country *c=&v.countries[i];
        if(c->season!=v.seasons[i/53]||c->nation<=0||c->domestic_source<0||c->domestic_source>3
            ||c->main_cup_winner<0||c->league_cup_winner<0||c->reserved||c->eps_rank<0||c->eps_rank>2
            ||c->eps_points_high<0||c->eps_access_rank<0||c->eps_access_rank>53
            ||(!c->eps_rank&&(c->eps_points_low||c->eps_points_high||c->eps_access_rank))
            ||(c->eps_rank&&!c->eps_access_rank))return 0;
        if(i%53&&v.countries[i-1].nation>=c->nation)return 0;
        if(c->cl_direct<0||c->cl_direct>32||c->cl_qualifying<0||c->cl_qualifying>32||c->el_direct<0||c->el_direct>32
            ||c->el_qualifying<0||c->el_qualifying>32||c->cf_direct||c->cf_qualifying<0||c->cf_qualifying>32)return 0;
    }
    for(i=0;i<h->entries;++i){const fm08_uefa_summary_entry *e=&v.entries[i];int cup=cup_index(e->cup);
        if(country_index(&v,e->season,e->nation)<0||e->team<=0||cup<0||e->seed<0||e->seed>(cup==0?7:cup==1?4:3)
            ||e->league_position<0||e->league_position>128||e->holder_via_domestic<0||e->holder_via_domestic>1
            ||(e->holder_title&&cup_index(e->holder_title)<0)||(!e->holder_title&&e->holder_via_domestic))return 0;
        if(i){const fm08_uefa_summary_entry *p=&v.entries[i-1];
            if(key_before(e->season,e->nation,p->season,p->nation)
                ||(p->season==e->season&&p->nation==e->nation&&(p->cup>e->cup||(p->cup==e->cup&&p->team>=e->team))))return 0;}
        if(e->season!=last_season){last_season=e->season;nunique=0;}
        if(nunique>=512)return 0;for(j=0;j<(unsigned int)nunique;++j)if(unique[j]==e->team)return 0;
        unique[nunique++]=e->team;
    }
    for(i=0;i<h->countries;++i){const fm08_uefa_summary_country *c=&v.countries[i];int eps=0;
        memset(counts,0,sizeof counts);
        while(entry_cursor<h->entries){const fm08_uefa_summary_entry *e=&v.entries[entry_cursor];int cup;
            if(e->season!=c->season||e->nation!=c->nation)break;
            cup=cup_index(e->cup);++counts[cup*2+((cup!=2&&e->seed==0)?0:1)];++entry_cursor;}
        if(counts[0]!=c->cl_direct||counts[1]!=c->cl_qualifying||counts[2]!=c->el_direct||counts[3]!=c->el_qualifying
            ||counts[4]!=c->cf_direct||counts[5]!=c->cf_qualifying)return 0;
        while(notice_cursor<h->notices){const fm08_uefa_summary_notice *n=&v.notices[notice_cursor];
            if(n->season!=c->season||n->nation!=c->nation)break;
            if(n->kind==1)++eps;++notice_cursor;}
        if(eps!=(c->eps_rank?1:0))return 0;
    }
    if(entry_cursor!=h->entries||notice_cursor!=h->notices)return 0;
    for(i=0;i<h->notices;++i){const fm08_uefa_summary_notice *n=&v.notices[i];int at=country_index(&v,n->season,n->nation);
        if(at<0||n->kind<1||n->kind>4||n->team<0||cup_index(n->cup)<0||n->from_seed< -1||n->from_seed>8
            ||n->to_seed< -1||n->to_seed>8||n->points_high<0||n->reserved)return 0;
        if(i&&key_before(n->season,n->nation,v.notices[i-1].season,v.notices[i-1].nation))return 0;
        if(n->kind==1){const fm08_uefa_summary_country *c=&v.countries[at];
            if(n->team||n->cup!=1301394||n->from_seed||n->to_seed||n->detail1!=c->eps_rank
                ||n->detail2!=c->eps_access_rank||n->points_low!=c->eps_points_low||n->points_high!=c->eps_points_high)return 0;
        }else if(n->kind==2||n->kind==4){
            const fm08_uefa_summary_entry *found=NULL,*country_entries=NULL;
            int count=fm08_uefa_summary_entries_at(&v,n->season,n->nation,&country_entries);
            if(count<0)return 0;
            for(j=0;j<(unsigned int)count;++j)if(country_entries[j].team==n->team)found=&country_entries[j];
            if(!found||found->nation!=n->nation||found->cup!=n->cup||found->seed!=n->to_seed)return 0;
            if(n->kind==2&&(n->detail1!=found->holder_title||n->detail2!=found->holder_via_domestic))return 0;
        }
    }
    *out=v;return 1;
}
