#include "Fm08UefaSuperCup.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int checks;
#define NEED(x) do{if(!(x)){fprintf(stderr,"supercup source check failed line%d\n",__LINE__);return 1;}++checks;}while(0)
static int read_full(const char *path,fm08_uefa_runtime_full_snapshot *out)
{
    FILE *f=fopen(path,"rb");int ok;if(!f)return 0;
    ok=fread(out,1,sizeof *out,f)==sizeof *out&&fgetc(f)==EOF;return fclose(f)==0&&ok;
}
int main(int argc,char **argv)
{
    static fm08_uefa_runtime_full_snapshot a,b,changed,before;
    fm08_uefa_supercup_pair pair,sentinel={8,7,6,5,4,3,2,1};
    fm08_uefa_supercup_initial_input seed={0},bad;FILE *input;
    NEED((argc==4||argc==5)&&read_full(argv[1],&a)&&read_full(argv[2],&b));
    input=fopen(argv[3],"rb");NEED(input&&fread(&seed,1,sizeof seed,input)==sizeof seed
        &&fgetc(input)==EOF&&fclose(input)==0&&seed.abi==1&&seed.bytes==72&&seed.count==2);
    NEED(fm08_uefa_supercup_select(&a,NULL,2007,&pair)==1&&pair.source_kind==FM08_SUPERCUP_ACTUAL_FINALS
        &&pair.champions==1736&&pair.europe==960&&pair.phase_season==2006&&pair.epoch==a.phase.status.world_epoch);
    NEED(fm08_uefa_supercup_select(&b,NULL,2007,&pair)==1&&pair.source_kind==FM08_SUPERCUP_ACTUAL_FINALS
        &&pair.champions==1736&&pair.europe==960&&pair.epoch==b.phase.status.world_epoch&&b.annual.season==2007);
    before=b;NEED(fm08_uefa_supercup_select(&b,NULL,2007,&pair)==1&&!memcmp(&b,&before,sizeof b));
    pair=sentinel;NEED(fm08_uefa_supercup_select(&b,&seed,2008,&pair)==0&&!memcmp(&pair,&sentinel,sizeof pair));
    changed=b;changed.phase.status.completed_stages[2]&=~32u;pair=sentinel;
    NEED(fm08_uefa_supercup_select(&changed,NULL,2007,&pair)==0&&!memcmp(&pair,&sentinel,sizeof pair));
    changed=b;changed.phase.knockout[0].winners[22]=999999;pair=sentinel;
    NEED(fm08_uefa_supercup_select(&changed,NULL,2007,&pair)==-1&&!memcmp(&pair,&sentinel,sizeof pair));
    changed=b;changed.phase.knockout[1].bracket.competition_uid=1301394;
    NEED(fm08_uefa_supercup_select(&changed,NULL,2007,&pair)==-1);
    changed=b;changed.annual.season=2008;NEED(fm08_uefa_supercup_select(&changed,NULL,2007,&pair)==-1);
    changed=b;changed.phase.status.world_mode=1;NEED(fm08_uefa_supercup_select(&changed,NULL,2007,&pair)==-1);
    changed=b;changed.phase.status.world_epoch=0;NEED(fm08_uefa_supercup_select(&changed,NULL,2007,&pair)==-1);
    changed=b;changed.annual_flags=5;NEED(fm08_uefa_supercup_select(&changed,NULL,2007,&pair)==-1);

    // Minimal owned initial frames test the two approved season mappings.
    // No native game object, fixture, player or database is created here.
    memset(&changed,0,sizeof changed);changed.abi=2;changed.bytes=sizeof changed;
    changed.phase.abi=1;changed.phase.bytes=sizeof changed.phase;
    changed.phase.status.configured=1;changed.phase.status.world_mode=2;
    changed.phase.status.setup_status=1;changed.phase.status.world_epoch=45;
    changed.phase_season=2006;changed.annual_flags=4;changed.proposal.abi=1;
    changed.proposal.season=2006;changed.proposal.teams[0][0].uid=868;
    NEED(fm08_uefa_supercup_select(&changed,&seed,2006,&pair)==1&&pair.source_kind==FM08_SUPERCUP_INITIAL_SOURCE
        &&pair.champions==868&&pair.europe==728&&pair.epoch==45);
    changed.phase_season=changed.proposal.season=2007;
    NEED(fm08_uefa_supercup_select(&changed,&seed,2007,&pair)==1&&pair.europe==603);
    pair=sentinel;NEED(fm08_uefa_supercup_select(&changed,NULL,2007,&pair)==-1&&!memcmp(&pair,&sentinel,sizeof pair));
    bad=seed;bad.count=1;NEED(fm08_uefa_supercup_select(&changed,&bad,2007,&pair)==-1);
    bad=seed;memset(bad.source_sha256,0,32);NEED(fm08_uefa_supercup_select(&changed,&bad,2007,&pair)==-1);
    bad=seed;bad.rows[1].europe=868;NEED(fm08_uefa_supercup_select(&changed,&bad,2007,&pair)==-1);
    bad=seed;bad.rows[0].season=2008;NEED(fm08_uefa_supercup_select(&changed,&bad,2007,&pair)==-1);
    changed.proposal.teams[0][0].uid=1099;NEED(fm08_uefa_supercup_select(&changed,&seed,2007,&pair)==-1);
    changed.proposal.teams[0][0].uid=868;changed.annual_flags=0;pair=sentinel;
    NEED(fm08_uefa_supercup_select(&changed,&seed,2007,&pair)==0&&!memcmp(&pair,&sentinel,sizeof pair));
    changed.annual_flags=4;changed.proposal.abi=0;NEED(fm08_uefa_supercup_select(&changed,&seed,2007,&pair)==0);
    NEED(!fm08_uefa_supercup_select(&a,NULL,2006,&pair));
    NEED(fm08_uefa_supercup_played_pair(2007,2007,1687,907,907,1687)==1);
    NEED(fm08_uefa_supercup_played_pair(2007,2007,1687,907,1687,907)==1);
    NEED(fm08_uefa_supercup_played_pair(2007,2006,1759,1708,907,1687)==0);
    NEED(fm08_uefa_supercup_played_pair(2007,2008,1687,907,907,1687)==-1);
    NEED(fm08_uefa_supercup_played_pair(2007,2007,1687,907,907,1099)==-1);
    NEED(fm08_uefa_supercup_played_pair(2007,2007,1687,907,907,907)==-1);
    NEED(fm08_uefa_supercup_played_pair(2007,2007,0,907,907,1687)==-1);
    NEED(fm08_uefa_supercup_played_pair(2007,2007,1687,1687,907,1687)==-1);
    if(argc==5){
        fm08_uefa_supercup_history_row histories[3]={{2007,1687,1487},{2007,907,1570},{2007,1800400008,432}},bad_history[3];
        NEED(read_full(argv[4],&changed)&&changed.phase_season==2007&&changed.annual_flags==7
            &&changed.phase.status.completed_stages[0]==0&&changed.phase.status.completed_stages[1]==0
            &&changed.phase.status.completed_stages[2]==0);
        before=changed;pair=sentinel;
        NEED(fm08_uefa_supercup_select(&changed,&seed,2007,&pair)==-1&&!memcmp(&pair,&sentinel,sizeof pair));
        NEED(fm08_uefa_supercup_played_pair(2007,2007,1687,907,907,1687)==1
            &&!memcmp(&before,&changed,sizeof changed));
        NEED(fm08_uefa_supercup_select_history(&changed,2007,histories,&pair)==1
            &&pair.source_kind==FM08_SUPERCUP_NATIVE_HISTORY&&pair.champions==1687&&pair.europe==907
            &&pair.phase_season==2006&&pair.epoch==changed.phase.status.world_epoch
            &&!memcmp(&before,&changed,sizeof changed));
        memcpy(bad_history,histories,sizeof histories);bad_history[2].season=0;pair=sentinel;
        NEED(fm08_uefa_supercup_select_history(&changed,2007,bad_history,&pair)==0&&!memcmp(&pair,&sentinel,sizeof pair));
        memcpy(bad_history,histories,sizeof histories);bad_history[2].season=2008;
        NEED(fm08_uefa_supercup_select_history(&changed,2007,bad_history,&pair)==-1);
        memcpy(bad_history,histories,sizeof histories);bad_history[0].season=2006;
        NEED(fm08_uefa_supercup_select_history(&changed,2007,bad_history,&pair)==-1);
        memcpy(bad_history,histories,sizeof histories);bad_history[1].winner=1687;
        NEED(fm08_uefa_supercup_select_history(&changed,2007,bad_history,&pair)==-1);
        memcpy(bad_history,histories,sizeof histories);bad_history[0].winner=0;
        NEED(fm08_uefa_supercup_select_history(&changed,2007,bad_history,&pair)==-1);
        changed.proposal.teams[0][0].uid=868;
        NEED(fm08_uefa_supercup_select_history(&changed,2007,histories,&pair)==-1);
        changed=before;changed.annual_flags=3;
        NEED(fm08_uefa_supercup_select_history(&changed,2007,histories,&pair)==0);
        changed=before;
        NEED(fm08_uefa_supercup_select_history(&changed,2008,histories,&pair)==0);
        changed.abi=0;
        NEED(fm08_uefa_supercup_select_history(&changed,2007,histories,&pair)==-1);
    }
    printf("{\"Status\":\"PASS_OWNED_SUPERCUP_SOURCES_NOT_NATIVE_SEATING_OR_FM\",\"Checks\":%d,\"ActualClosedAndSummerFrames\":2,\"InitialSeasonFrames\":\"OWNED_MINIMAL_NOT_GAME\"}\n",checks);
    return 0;
}
