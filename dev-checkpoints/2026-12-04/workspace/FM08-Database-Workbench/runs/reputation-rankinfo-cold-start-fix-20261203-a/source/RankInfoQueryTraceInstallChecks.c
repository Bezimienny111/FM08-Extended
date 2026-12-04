#include "RankInfoQueryTraceInstall.h"
#include "../../UefaModern/Fm08UefaPrivateLoad.h"
#include <stdio.h>
#include <stdlib.h>
fm08_uefa_private_modern_load_state fm08_uefa_private_modern_load_control;
static unsigned checks;
#define CHECK(v) do{++checks;if(!(v)){printf("FAIL:%u\n",__LINE__);return 1;}}while(0)
int main(int argc,char **argv)
{
    unsigned char *image;unsigned i;FILE *f;
    if(argc!=2)return 2;f=fopen(argv[1],"rb");CHECK(f!=NULL);
    image=VirtualAlloc(NULL,0x1804000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);CHECK(image!=NULL);
    CHECK(fread(image,1,0x1804000,f)==0x1804000&&fgetc(f)==EOF);fclose(f);
    CHECK(fm08_rank_query_trace_preflight(image,0x1804000));
    CHECK(!fm08_rank_query_trace_preflight(NULL,0x1804000));
    CHECK(!fm08_rank_query_trace_preflight(image,0x1803FFF));
    for(i=0;i<32;++i){image[0xD73AE0-0x400000+i]^=1;CHECK(!fm08_rank_query_trace_preflight(image,0x1804000));image[0xD73AE0-0x400000+i]^=1;}
    for(i=0;i<4;++i){image[0x15F6D4C-0x400000+0x284+i]^=1;CHECK(!fm08_rank_query_trace_preflight(image,0x1804000));image[0x15F6D4C-0x400000+0x284+i]^=1;}
    image[0]^=1;CHECK(!fm08_rank_query_trace_preflight(image,0x1804000));image[0]^=1;
    CHECK(fm08_rank_query_trace_install_at_startup()==-2);
    CHECK(!fm08_rankinfo_query_trace.enabled);CHECK(VirtualFree(image,0,MEM_RELEASE));
    printf("{\"Status\":\"PASS_OWNED_STARTUP_TRACE_GUARDS_NATIVE_SITE_REFUSED_NOT_INSTALLED\",\"Checks\":%u,\"OriginalByteMutations\":32,\"VtableMutations\":4}\n",checks);return 0;
}
