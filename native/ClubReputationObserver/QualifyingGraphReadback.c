#include "../UefaModern/Fm08UefaQualifying.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv)
{
    fm08_uefa_qualifying_state s;fm08_uefa_qualifying_node n;FILE *f;int i;
    if(argc!=2 || (f=fopen(argv[1],"rb"))==NULL)return 2;
    if(fread(&s,1,sizeof s,f)!=sizeof s || fgetc(f)!=EOF){fclose(f);return 3;}
    fclose(f);if(!fm08_uefa_qualifying_validate(&s))return 4;
    printf("{\"status\":\"PASS_OWNED_GRAPH_READBACK_NOT_ENGINE_CALL\",\"season\":%d,\"nodes\":[",s.season);
    for(i=0;i<22;++i){
        if(!fm08_uefa_qualifying_node_info(&s,i,&n))return 5;
        printf("%s{\"node\":%d,\"cup\":%d,\"stage\":%d,\"teams\":%d,\"direct\":%d}",
            i?",":"",i,n.cup,n.native_stage,n.teams,n.direct);
    }
    puts("]}");return 0;
}
