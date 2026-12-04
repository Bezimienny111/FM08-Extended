#include "ReputationRankInfoCounts.h"
#include <stdio.h>
#include <string.h>

/* Offline reader of an authenticated graph, never a process-memory adapter. */
int main(int argc,char **argv)
{
    fm08_uefa_qualifying_state state;short out[3][11];FILE *f;int c,l;
    if(argc!=2)return 2;
    f=fopen(argv[1],"rb");if(!f)return 2;
    if(fread(&state,1,sizeof state,f)!=sizeof state||fgetc(f)!=EOF){fclose(f);return 2;}
    fclose(f);memset(out,0xA7,sizeof out);
    if(!fm08_reputation_rankinfo_counts(&state,sizeof state,out))return 3;
    printf("{\"Season\":%d,\"Counts\":[",state.season);
    for(c=0;c<3;++c){if(c)printf(",");printf("[");
        for(l=0;l<11;++l)printf("%s%d",l?",":"",out[c][l]);printf("]");}
    printf("]}\n");return 0;
}
