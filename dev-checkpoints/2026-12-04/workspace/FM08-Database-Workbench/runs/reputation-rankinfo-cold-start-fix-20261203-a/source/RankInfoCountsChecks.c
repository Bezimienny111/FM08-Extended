#include "ReputationRankInfoCounts.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "RankInfoCountsFixture.h"
static unsigned checks,failures;
static fm08_uefa_qualifying_state state,before,bad;
static void check(int ok){++checks;if(!ok)++failures;}
static void expect_refusal(const fm08_uefa_qualifying_state *s,unsigned bytes)
{
    short out[3][11],sentinel[3][11];memset(out,0xA7,sizeof out);memcpy(sentinel,out,sizeof out);
    check(!fm08_reputation_rankinfo_counts(s,bytes,out));check(!memcmp(out,sentinel,sizeof out));
}
int main(int argc,char **argv)
{
    short out[3][11];int i,c,l,n,next;FILE *f;int direct[22][128]={{0}};
    const int shape[4]={36,8,22,90};
    const int sizes[22]={16,16,0,4,0,8,0,0,22,3,0,5,16,74,0,5,0,0,0,29,13,0};
    static const short synthetic[3][11]={{1,1,2,4,8,8,12,7,10,12,8},{1,1,2,4,8,8,12,12,13,11,0},{1,1,2,4,8,8,12,24,30,41,8}};
    if(argc!=4)return 3;
    for(i=0;i<3;++i){
        f=fopen(argv[i+1],"rb");if(!f)return 3;
        n=(int)fread(&state,1,sizeof state,f);check(n==sizeof state&&fgetc(f)==EOF);fclose(f);
        before=state;memset(out,0xA7,sizeof out);check(fm08_reputation_rankinfo_counts(&state,sizeof state,out));
        check(!memcmp(&state,&before,sizeof state));
        for(c=0;c<3;++c)for(l=0;l<11;++l)check(out[c][l]==expected_counts[i][c][l]);
        bad=state;bad.bytes--;expect_refusal(&bad,sizeof bad);
        bad=state;bad.abi=3;expect_refusal(&bad,sizeof bad);
        bad=state;bad.season=1899;expect_refusal(&bad,sizeof bad);
        bad=state;bad.shape[0]=35;expect_refusal(&bad,sizeof bad);
        bad=state;bad.completed|=1u<<30;expect_refusal(&bad,sizeof bad);
        bad=state;bad.direct[0][1]=bad.direct[0][0];expect_refusal(&bad,sizeof bad);
        expect_refusal(&state,sizeof state-1);expect_refusal(NULL,sizeof state);
        check(!fm08_reputation_rankinfo_counts(&state,sizeof state,NULL));
    }
    next=1;for(i=0;i<22;++i)for(n=0;n<sizes[i];++n)direct[i][n]=next++;
    check(fm08_uefa_qualifying_init_forecast(2008,shape,&direct[0][0],&state));before=state;
    check(fm08_reputation_rankinfo_counts(&state,sizeof state,out));check(!memcmp(&state,&before,sizeof state));
    check(out[1][10]==0);for(c=0;c<3;++c)for(l=0;l<11;++l)check(out[c][l]==synthetic[c][l]);
    /* Counts describe scheduled fields,not only already resolved rounds. */
    check(state.completed!=0x7FFFFu&&state.drawn!=0x7FFFFu);
    state.abi=1;check(fm08_reputation_rankinfo_counts(&state,sizeof state,out));check(!memcmp(out,synthetic,sizeof out));
    printf("{\"status\":\"%s\",\"checks\":%u,\"actual_graphs\":3,\"count_rows\":99,\"zero_round_fixture\":true,\"failures\":%u}\n",
        failures?"FAIL":"PASS_CANDIDATE_ANNUAL_COUNTS_REAL_GRAPHS_AND_ZERO_FIELD_NOT_INSTALLED",checks,failures);
    return failures?1:0;
}
