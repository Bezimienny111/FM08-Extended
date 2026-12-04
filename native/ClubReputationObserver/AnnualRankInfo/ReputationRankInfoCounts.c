#include "ReputationRankInfoCounts.h"
#include <limits.h>
#include <string.h>

int __cdecl fm08_reputation_rankinfo_counts(const fm08_uefa_qualifying_state *s,
    unsigned int bytes,short output[3][11])
{
    static const unsigned char rounds[3][7]={{1,2,3,4,2,3,4},{1,2,3,3,4,0,0},{1,2,3,4,2,3,4}};
    static const short fixed[7]={1,1,2,4,8,8,12};
    short result[3][11]={{0}};fm08_uefa_qualifying_node node;int i,c,round,level,value;
    if(!s||!output||bytes!=sizeof *s)return 0;
    for(i=0;i<19;++i){
        /* Reuse production validation and graph construction;never duplicate
         * its shape formula or wait for unresolved matches to finish. */
        if(!fm08_uefa_qualifying_node_info(s,i,&node)||node.cup<0||node.cup>2
            ||node.native_stage<6||node.native_stage>12||node.teams<0||node.teams%2)return 0;
        c=node.cup;round=rounds[c][node.native_stage-6];if(!round)return 0;
        level=11-round;value=result[c][level]+node.teams/2;
        if(value>SHRT_MAX)return 0;result[c][level]=(short)value;
    }
    for(c=0;c<3;++c)memcpy(result[c],fixed,sizeof fixed);
    memcpy(output,result,sizeof result);return 1;
}
