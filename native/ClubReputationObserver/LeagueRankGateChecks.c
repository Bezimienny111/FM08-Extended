/* Exercise original predicate bytes with the actual captured league arrays.
 * Reuse the reviewed owned entry setup;never calls or opens FM. */
#define main retained_ko_gate_checks
#include "RankGateChecks.c"
#undef main
#include "LeagueRankFixture.h"

int main(void)
{
    unsigned i,prevented=0;
    int retained_result=retained_ko_gate_checks();
    CHECK(retained_result==0);
    checks=0;
    common_code=clone(common_raw,sizeof common_raw,common_branches,sizeof common_branches/sizeof *common_branches,4);
    CHECK(common_code!=NULL);
    for(i=0;i<sizeof league_cases/sizeof *league_cases;++i){
        const league_rank_case *c=&league_cases[i];
        seat[6]=c->current;high_rank=c->high;low_rank=c->low;disabled=0;
        CHECK(!common());++prevented;
        disabled=1;CHECK(!common());
    }
    CHECK(prevented==108);
    CHECK(VirtualFree(common_code,0,MEM_RELEASE));
    printf("{\"status\":\"PASS_ORIGINAL_X86_GATE_CAPTURED_LEAGUE_ROWS_NOT_FULL_COMPLETION\",\"checks\":%u,\"league_rows\":%u,\"podium_eligible\":0}\n",checks,prevented);
    return 0;
}
