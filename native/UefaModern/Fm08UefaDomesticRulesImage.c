#include "Fm08UefaDomesticRulesImage.h"
#include <string.h>
typedef char rules_header32[sizeof(fm08_uefa_rules_header)==32?1:-1];
typedef char rules_row32[sizeof(fm08_uefa_rules_row)==32?1:-1];
int __cdecl fm08_uefa_rules_open(const void *data,unsigned int bytes,fm08_uefa_rules_view *out)
{
    fm08_uefa_rules_view v={0};unsigned int i,c;int last_season=0;const fm08_uefa_rules_header *h=data;
    if(!data||!out||bytes<32||h->magic!=FM08_UEFA_RULES_MAGIC||h->abi!=1||h->bytes!=bytes
        ||h->seasons<1||h->seasons>301||h->countries!=h->seasons*53||h->policy!=1||h->reserved[0]||h->reserved[1]
        ||(unsigned __int64)h->countries*32+32!=bytes)return 0;
    v.header=h;v.rows=(const fm08_uefa_rules_row *)((const unsigned char *)data+32);
    for(i=0;i<h->countries;++i){const fm08_uefa_rules_row *r=&v.rows[i];
        if(r->season<1901||r->season>2200||r->nation<=0||r->rank<0||r->rank>53||r->league<0||r->reserved)return 0;
        if(i%53){if(r->season!=last_season||r->nation<=v.rows[i-1].nation)return 0;}
        else{if(r->season<=last_season)return 0;last_season=r->season;}
        for(c=0;c<3;++c)if(r->places[c]<0||r->places[c]>64)return 0;
    }
    *out=v;return 1;
}
int __cdecl fm08_uefa_rules_find(const fm08_uefa_rules_view *v,int season,int nation,fm08_uefa_rules_row *out)
{
    unsigned int lo=0,hi;if(!v||!v->header||!out)return 0;hi=v->header->countries;
    while(lo<hi){unsigned int m=lo+(hi-lo)/2;const fm08_uefa_rules_row *r=&v->rows[m];
        if(r->season<season||(r->season==season&&r->nation<nation))lo=m+1;else hi=m;}
    if(lo==v->header->countries||v->rows[lo].season!=season||v->rows[lo].nation!=nation)return 0;
    *out=v->rows[lo];return 1;
}
