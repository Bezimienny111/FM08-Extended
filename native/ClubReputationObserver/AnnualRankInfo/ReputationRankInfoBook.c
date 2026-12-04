#include "ReputationRankInfoBook.h"
#include <string.h>

int __cdecl fm08_reputation_rankinfo_book_publish(fm08_reputation_rankinfo_owner *owner,
    unsigned int epoch,unsigned int token,const void *image,unsigned int bytes)
{
    unsigned int h[8],i;const fm08_uefa_qualifying_state *graphs;
    if(!owner||!epoch||!token||!image||bytes<FM08_REP_BOOK_HEADER)return -1;
    memcpy(h,image,sizeof h);
    if(h[0]!=FM08_REP_BOOK_MAGIC||h[1]!=1||h[2]!=bytes||h[3]!=epoch||h[4]!=token
        ||h[5]<1||h[5]>FM08_REP_RANK_YEARS||h[6]<1900||h[7]>2200
        ||h[7]!=h[6]+h[5]-1||bytes!=FM08_REP_BOOK_HEADER+h[5]*sizeof *graphs)return -1;
    graphs=(const fm08_uefa_qualifying_state *)((const unsigned char *)image+FM08_REP_BOOK_HEADER);
    for(i=0;i<h[5];++i)if(graphs[i].season!=(int)(h[6]+i))return -1;
    return fm08_reputation_rankinfo_owner_publish(owner,epoch,token,graphs,h[5]*sizeof *graphs,h[5]);
}
