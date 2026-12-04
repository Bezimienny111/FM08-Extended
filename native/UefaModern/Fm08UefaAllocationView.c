#include "Fm08UefaAllocationView.h"
#include <string.h>

int __cdecl fm08_uefa_allocation_project(const fm08_uefa_qualifying_state *s,
    const fm08_uefa_qualifier_metadata *m,fm08_uefa_allocation_view *out)
{
    fm08_uefa_allocation_view v={0};fm08_uefa_qualifying_node node;
    int n,i,j,k,seen[FM08_UEFA_QDRAW_MAX_CLUBS]={0};
    if(!out||!fm08_uefa_qualifier_metadata_valid(s,m))return 0;
    v.abi=1;v.bytes=sizeof v;v.season=s->season;
    for(n=0;n<FM08_UEFA_QUAL_NODES;++n){
        if(!fm08_uefa_qualifying_node_info(s,n,&node)||node.cup<0||node.cup>2)return 0;
        for(i=0;i<node.direct;++i){
            for(j=0;j<m->count&&m->clubs[j].uid!=s->direct[n][i];++j){}
            if(j==m->count||seen[j])return 0;
            seen[j]=1;
            for(k=0;k<v.count&&v.rows[k].nation!=m->clubs[j].nation;++k){}
            if(k==v.count){
                if(v.count==FM08_UEFA_ALLOCATION_MAX_ASSOCIATIONS)return 0;
                v.rows[k].nation=m->clubs[j].nation;++v.count;
            }
            /* Node19..21 are league-phase DIRECT seats. Seed0 is deliberately
             * not used: Conference's seed0 enters qualifying node15/Q4. */
            ++v.rows[k].places[node.cup][n>=FM08_UEFA_QUAL_ROUNDS?0:1];
            ++v.total;
        }
    }
    if(v.total!=m->count)return 0;
    for(i=0;i<m->count;++i)if(!seen[i])return 0;
    *out=v;return 1;
}
int __cdecl fm08_uefa_allocation_find(const fm08_uefa_allocation_view *v,int nation,
    fm08_uefa_allocation_row *out)
{
    int i;
    if(!v||!out||v->abi!=1||v->bytes!=sizeof *v||v->season<1901||v->season>2200
        ||v->count<1||v->count>FM08_UEFA_ALLOCATION_MAX_ASSOCIATIONS||nation<=0)return 0;
    for(i=0;i<v->count;++i)if(v->rows[i].nation==nation){*out=v->rows[i];return 1;}
    return 0;
}
