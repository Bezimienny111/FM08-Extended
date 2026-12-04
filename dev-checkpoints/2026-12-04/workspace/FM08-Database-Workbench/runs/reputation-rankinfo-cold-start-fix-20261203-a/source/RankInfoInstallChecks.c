#include "ReputationRankInfoInstall.h"
#include "ReputationRankInfoRuntime.h"
#include "RankInfoSites.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks,failures;
static void check(int v){++checks;if(!v)++failures;}
int main(int argc,char **argv)
{
    FILE *f;unsigned char *image,code[32],before[32];unsigned i,j,refusals=0,relative;
    fm08_reputation_rankinfo_dispatch_api a={0};
    if(argc!=2)return 2;f=fopen(argv[1],"rb");if(!f)return 3;
    image=malloc(0x1804000);if(!image){fclose(f);return 3;}
    if(fread(image,1,0x1804000,f)!=0x1804000||fgetc(f)!=EOF){fclose(f);free(image);return 3;}fclose(f);
    check(fm08_reputation_rankinfo_preflight(image,0x1804000)==1);
    check(!fm08_reputation_rankinfo_preflight(image,0x1803FFF)&&!fm08_reputation_rankinfo_preflight(NULL,0x1804000));
    for(i=0;i<FM08_REP_CHECK_SITES;++i)for(j=0;j<32;++j){
        unsigned off=rank_sites[i].address-0x400000+j;image[off]^=1;
        check(!fm08_reputation_rankinfo_preflight(image,0x1804000));++refusals;image[off]^=1;
    }
    for(j=0;j<4;++j){unsigned off=0x15F6D4C-0x400000+0x284+j;image[off]^=1;
        check(!fm08_reputation_rankinfo_preflight(image,0x1804000));++refusals;image[off]^=1;}
    for(i=0;i<8;++i){unsigned off=(i<5?0xD80944+i:0xD8095D+i-5)-0x400000;image[off]^=1;
        check(!fm08_reputation_rankinfo_preflight(image,0x1804000));++refusals;image[off]^=1;}
    for(i=0;i<9;++i){unsigned off=(i<6?0xD64992+i:0xD64AEA+i-6)-0x400000;image[off]^=1;
        check(!fm08_reputation_rankinfo_preflight(image,0x1804000));++refusals;image[off]^=1;}
    image[0]^=1;check(!fm08_reputation_rankinfo_preflight(image,0x1804000));image[0]^=1;
    for(i=0;i<FM08_REP_PATCH_SITES;++i){
        unsigned address=0x30000000+32*i;memset(code,0xCC,sizeof code);
        check(fm08_reputation_rankinfo_build_trampoline(i,address,code,sizeof code)==1);
        check(!memcmp(code,rank_sites[i].original,rank_sites[i].prefix)&&code[rank_sites[i].prefix]==0xE9);
        memcpy(&relative,code+rank_sites[i].prefix+1,4);
        check(address+rank_sites[i].prefix+5+relative==rank_sites[i].address+rank_sites[i].prefix);
        for(j=rank_sites[i].prefix+5;j<sizeof code;++j)check(code[j]==0xCC);
    }
    memset(code,0xA7,sizeof code);memcpy(before,code,sizeof before);
    check(!fm08_reputation_rankinfo_build_trampoline(FM08_REP_PATCH_SITES,0x30000000,code,sizeof code)&&!memcmp(code,before,sizeof code));
    check(!fm08_reputation_rankinfo_build_trampoline(0,0,code,sizeof code)&&!memcmp(code,before,sizeof code));
    check(!fm08_reputation_rankinfo_build_trampoline(0,0x30000000,code,31)&&!memcmp(code,before,sizeof code));
    check(fm08_reputation_rankinfo_runtime_owner()==NULL);
    /* A non-FM host cannot configure/install this candidate, even with an API. */
    check(fm08_reputation_rankinfo_install_prepare(&a,(fm08_rep_call_year)0x1234)==-1);
    check(fm08_reputation_rankinfo_install_commit()==-8&&fm08_reputation_rankinfo_runtime_owner()==NULL);
    printf("{\"Status\":\"%s\",\"Checks\":%u,\"OriginalByteRefusals\":%u,\"Trampolines\":6,\"Failures\":%u}\n",
        failures?"FAIL":"PASS_PINNED_STARTUP_PREFLIGHT_AND_TRAMPOLINES_NO_FM_INSTALL",checks,refusals,failures);
    free(image);return failures?1:0;
}
