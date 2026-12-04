#include "../UefaModern/Fm08UefaQualifying.h"
#include <stdio.h>

/* Resolve ABI2 source-tie tokens with the exact owned production object. */
int main(int argc,char **argv)
{
    fm08_uefa_qualifying_state s;fm08_uefa_qualifying_node n;
    FILE *f;int i,j,count=0,pairs[128];
    if(argc!=2 || (f=fopen(argv[1],"rb"))==NULL)return 2;
    if(fread(&s,1,sizeof s,f)!=sizeof s || fgetc(f)!=EOF){fclose(f);return 3;}
    fclose(f);if(!fm08_uefa_qualifying_validate(&s))return 4;
    printf("{\"status\":\"PASS_OWNED_RESOLVED_OUTCOMES_NOT_ENGINE_CALL\",\"season\":%d,\"nodes\":[",s.season);
    for(i=0;i<19;++i){
        if(!(s.completed&(1u<<i)))continue;
        if(!fm08_uefa_qualifying_node_info(&s,i,&n))return 5;
        if(fm08_uefa_qualifying_pair_uids(&s,i,pairs,128)!=n.teams)return 6;
        printf("%s{\"node\":%d,\"cup\":%d,\"stage\":%d,\"teams\":%d,\"pairs\":[",count++?",":"",i,n.cup,n.native_stage,n.teams);
        for(j=0;j<n.teams;++j){if(pairs[j]<=0)return 7;printf("%s%d",j?",":"",pairs[j]);}
        printf("],\"winners\":[");
        for(j=0;j<n.teams/2;++j){
            int w=s.winners[i][j];if(w!=pairs[j*2]&&w!=pairs[j*2+1])return 8;
            printf("%s%d",j?",":"",w);
        }
        printf("]}");
    }
    puts("]}");return 0;
}
