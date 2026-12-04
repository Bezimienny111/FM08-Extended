#include "Fm08UefaSuperCup.h"
#include <string.h>

typedef char supercup_seed72[(sizeof(fm08_uefa_supercup_initial_input)==72)?1:-1];
typedef char supercup_pair32[(sizeof(fm08_uefa_supercup_pair)==32)?1:-1];
fm08_uefa_supercup_initial_input fm08_uefa_supercup_initial_seed={1,
    sizeof(fm08_uefa_supercup_initial_input),0,0,{0},{{0,0,0},{0,0,0}}};

int __cdecl fm08_uefa_supercup_played_pair(int year,int history_year,int winner,int runner,int a,int b)
{
    if(year<1901||year>2200||history_year<1901||history_year>year)return -1;
    if(history_year<year)return 0;
    if(winner<=0||runner<=0||winner==runner||a<=0||b<=0||a==b)return -1;
    return ((a==winner&&b==runner)||(a==runner&&b==winner))?1:-1;
}

static int seed_valid(const fm08_uefa_supercup_initial_input *s)
{
    int i,nonzero=0;
    if(!s||s->abi!=1||s->bytes!=sizeof *s||s->count!=2||s->reserved)return 0;
    for(i=0;i<32;++i)nonzero|=s->source_sha256[i];
    if(!nonzero||s->rows[0].season>=s->rows[1].season)return 0;
    for(i=0;i<2;++i)if(s->rows[i].season<1901||s->rows[i].season>2200
        ||s->rows[i].champions<=0||s->rows[i].europe<=0
        ||s->rows[i].champions==s->rows[i].europe)return 0;
    return 1;
}
static int frame_valid(const fm08_uefa_runtime_full_snapshot *f,int year)
{
    if(!f||f->abi!=2||f->bytes!=sizeof *f||f->phase.abi!=1||f->phase.bytes!=sizeof f->phase
        ||!f->phase.status.configured||f->phase.status.world_mode!=2||f->phase.status.setup_status<1
        ||f->phase.status.last_error||!f->phase.status.world_epoch||year<1901||year>2200
        ||f->phase_season<1901||f->phase_season>2200
        ||f->annual_flags>7u||f->annual_flags==5u)return 0;
    if(f->annual.abi&&(f->annual.abi!=2||f->annual.bytes!=sizeof f->annual
        ||(f->annual.season!=f->phase_season&&f->annual.season!=f->phase_season+1)))return 0;
    return 1;
}
int __cdecl fm08_uefa_supercup_select_history(const fm08_uefa_runtime_full_snapshot *f,int year,
    const fm08_uefa_supercup_history_row h[3],fm08_uefa_supercup_pair *out)
{
    fm08_uefa_supercup_pair pair={1,sizeof pair,0,0,0,FM08_SUPERCUP_NATIVE_HISTORY,0,0};int c;
    if(!out||!h||!frame_valid(f,year))return -1;
    if(year!=f->phase_season||!(f->annual_flags&4u))return 0;
    if(h[2].season>year)return -1;
    if(h[2].season<year)return 0;
    if(f->proposal.abi!=1||f->proposal.season!=year||f->annual.abi!=2||f->annual.season!=year)return -1;
    for(c=0;c<3;++c)if(h[c].season!=year||h[c].winner<=0||h[c].runner<=0||h[c].winner==h[c].runner)return -1;
    if(h[0].winner!=f->proposal.teams[0][0].uid||h[0].winner==h[1].winner)return -1;
    pair.season=year;pair.phase_season=year-1;pair.epoch=f->phase.status.world_epoch;
    pair.champions=h[0].winner;pair.europe=h[1].winner;*out=pair;return 1;
}
int __cdecl fm08_uefa_supercup_select(const fm08_uefa_runtime_full_snapshot *f,
    const fm08_uefa_supercup_initial_input *seed,int year,fm08_uefa_supercup_pair *out)
{
    static const int uids[3]={1301394,1301396,99000001};
    fm08_uefa_supercup_pair pair={1,sizeof pair,0,0,0,0,0,0};int c,field[2],wins[3];
    if(!out||!frame_valid(f,year))return -1;
    pair.season=year;pair.phase_season=f->phase_season;pair.epoch=f->phase.status.world_epoch;
    if(year==f->phase_season+1){
        // These are the preserved sporting bytes that annual prepare leaves
        // intact until the next league phase. Native stages may already reset.
        for(c=0;c<3;++c){
            const fm08_uefa_runtime_knockout *k=&f->phase.knockout[c];
            if(f->phase.status.completed_stages[c]!=63)return 0;
            if(k->completed!=23||k->bracket.abi!=1||k->bracket.competition_uid!=uids[c]
                ||!fm08_uefa_bracket_round(&k->bracket,4,k->winners,22,field,2)
                ||k->winners[22]<=0||(k->winners[22]!=field[0]&&k->winners[22]!=field[1]))return -1;
            wins[c]=k->winners[22];
        }
        if(wins[0]==wins[1])return -1;
        pair.champions=wins[0];pair.europe=wins[1];pair.source_kind=FM08_SUPERCUP_ACTUAL_FINALS;
    }else if(year==f->phase_season&&(f->annual_flags&4u)){
        // The retained initial-holder provenance is NOT ordinary native history.
        for(c=0;c<3;++c)if(f->phase.status.completed_stages[c]||f->phase.knockout[c].completed)return 0;
        // Before the initial plan is submitted there is no authenticated holder.
        if(!f->proposal.abi)return 0;
        if(f->proposal.abi!=1||f->proposal.season!=year||!seed_valid(seed))return -1;
        for(c=0;c<2&&seed->rows[c].season!=year;++c){}
        if(c==2||seed->rows[c].champions!=f->proposal.teams[0][0].uid)return -1;
        pair.champions=seed->rows[c].champions;pair.europe=seed->rows[c].europe;
        pair.source_kind=FM08_SUPERCUP_INITIAL_SOURCE;
    }else return 0;
    *out=pair;return 1;
}
