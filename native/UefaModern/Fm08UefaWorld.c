#include "Fm08UefaWorld.h"
#include <stddef.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef char world_uint4[sizeof(unsigned int)==4?1:-1];
typedef char world_int4[sizeof(int)==4?1:-1];
typedef char world_full2[sizeof(fm08_uefa_runtime_full_snapshot)==64372?1:-1];
typedef char world_finance1[sizeof(fm08_uefa_finance_state)==1000540?1:-1];
typedef char world_full_offset[offsetof(fm08_uefa_world_snapshot,full)==32?1:-1];
typedef char world_finance_offset[offsetof(fm08_uefa_world_snapshot,finance)==64404?1:-1];
typedef char world_bytes[sizeof(fm08_uefa_world_snapshot)==UEFA_WORLD_BYTES?1:-1];

static int zero_bytes(const void *input,size_t count)
{
    const unsigned char *p=input;size_t i;
    for(i=0;i<count;++i)if(p[i])return 0;
    return 1;
}
static int phase_envelope(const fm08_uefa_runtime_snapshot *p,unsigned int epoch)
{
    unsigned int events=0;int c,i,j,k;
    if(p->abi!=1||p->bytes!=sizeof *p||p->status.world_epoch!=epoch
        ||p->status.world_mode!=2||p->status.configured!=1||p->status.setup_status<1)return 0;
    for(c=0;c<3;++c){
        unsigned int mask=p->status.completed_stages[c];
        if(mask>63u||(mask&&(mask&(mask+1u)))||p->bracket_decisions[c]>4095u
            ||p->cards[c].problem||p->cards[c].count<0||p->cards[c].count>(c==2?108:144)
            ||p->knockout[c].completed<0||p->knockout[c].completed>23)return 0;
        events+=(unsigned int)p->cards[c].count;
        for(i=0;i<6;++i)if(mask&(1u<<i))++events;
        if(!mask&&!zero_bytes(&p->knockout[c],sizeof p->knockout[c]))return 0;
        if(!p->cards[c].count&&!zero_bytes(&p->cards[c],sizeof p->cards[c]))return 0;
        for(i=0;i<36;++i){
            const fm08_uefa_rank_row *r=&p->phase_seed[c][i];int found=0;
            if(p->slot_uids[c][i]<=0||r->coefficient_milli<0||r->coefficient_tie_order<1
                ||r->coefficient_tie_order>36)return 0;
            for(j=0;j<c*36+i;++j)if(p->slot_uids[j/36][j%36]==p->slot_uids[c][i])return 0;
            for(j=0;j<36;++j)if(p->slot_uids[c][j]==r->uid)found=1;
            if(!found)return 0;
            for(k=0;k<i;++k)if(p->phase_seed[c][k].uid==r->uid
                ||p->phase_seed[c][k].coefficient_tie_order==r->coefficient_tie_order)return 0;
        }
    }
    return events==p->status.event_sequence;
}
static int full_envelope(const fm08_uefa_runtime_full_snapshot *p,unsigned int epoch)
{
    unsigned __int64 events;int c,i;
    if(p->abi!=2||p->bytes!=sizeof *p||p->phase_season<1900||p->phase_season>2200
        ||(p->annual_flags!=0&&p->annual_flags!=2&&p->annual_flags!=3&&p->annual_flags!=4&&p->annual_flags!=6&&p->annual_flags!=7)
        ||!phase_envelope(&p->phase,epoch))return 0;
    if((p->annual_flags&5u)==4u&&(p->retired_events||p->phase.status.event_sequence
        ||!zero_bytes(p->phase.status.completed_stages,sizeof p->phase.status.completed_stages)
        ||!zero_bytes(p->phase.knockout,sizeof p->phase.knockout)||!zero_bytes(p->phase.cards,sizeof p->phase.cards)))return 0;
    events=(unsigned __int64)p->retired_events+p->phase.status.event_sequence;
    if(p->annual.abi){
        if(!fm08_uefa_qualifying_validate(&p->annual)
            ||p->annual.season!=p->phase_season+((p->annual_flags&5u)?0:1))return 0;
        events+=1u+fm08_uefa_qualifying_revision(&p->annual)
            +((p->annual_flags&2u)?1u:0u)+((p->annual_flags&1u)?1u:0u);
        if(!(p->annual_flags&5u))for(c=0;c<3;++c)
            if(p->phase.status.completed_stages[c]!=63u||p->phase.knockout[c].completed!=23)return 0;
    }else if((p->annual_flags&&p->annual_flags!=4)||!zero_bytes(&p->annual,sizeof p->annual))return 0;
    if(!(p->annual_flags&2u)){
        if((p->annual_flags&4u)&&p->annual.abi){
            fm08_uefa_phase_reseed minimal;fm08_uefa_qualifying_node node;int found=0;
            memset(&minimal,0,sizeof minimal);minimal.abi=1;minimal.season=p->annual.season;
            minimal.teams[0][0].uid=p->proposal.teams[0][0].uid;
            if(minimal.teams[0][0].uid<=0||!fm08_uefa_qualifying_node_info(&p->annual,19,&node))return 0;
            for(i=0;i<node.direct;++i)if(p->annual.direct[19][i]==minimal.teams[0][0].uid)found=1;
            if(!found||memcmp(&minimal,&p->proposal,sizeof minimal)||!zero_bytes(p->plans,sizeof p->plans))return 0;
        }else if(!zero_bytes(&p->proposal,sizeof p->proposal)||!zero_bytes(p->plans,sizeof p->plans))return 0;
    }else if(p->annual.completed!=0x7FFFFu||p->proposal.abi!=1
        ||p->proposal.season!=p->annual.season)return 0;
    if(p->annual_flags==6||p->annual_flags==7){
        static const int uids[3]={1301394,1301396,99000001};
        fm08_uefa_qualifying_node node;int found=0,field[36],j,k;
        if(!fm08_uefa_qualifying_node_info(&p->annual,19,&node))return 0;
        for(i=0;i<node.direct;++i)if(p->annual.direct[19][i]==p->proposal.teams[0][0].uid)found=1;
        if(!found)return 0;
        for(c=0;c<3;++c){
            if(p->plans[c].uid!=uids[c]||p->plans[c].stage||p->plans[c].rows!=(c==2?6:8)
                ||p->plans[c].slots!=36||p->proposal.bracket_decisions[c]>4095u
                ||fm08_uefa_qualifying_field(&p->annual,19+c,field,36)!=36)return 0;
            for(i=0;i<36;++i){
                const fm08_uefa_phase_seed_team *t=&p->proposal.teams[c][i];
                if(t->uid<=0||t->nation<=0||t->coefficient_milli<0||t->tie_order<1||t->tie_order>36)return 0;
                for(j=0;j<36&&field[j]!=t->uid;++j){}
                if(j==36)return 0;
                for(k=0;k<i;++k)if(p->proposal.teams[c][k].uid==t->uid||p->proposal.teams[c][k].tie_order==t->tie_order)return 0;
            }
        }
    }
    return events<=UINT_MAX&&p->event_sequence==(unsigned int)events;
}
int __cdecl fm08_uefa_full_envelope_validate(const fm08_uefa_runtime_full_snapshot *p,unsigned int epoch)
{return p&&epoch&&full_envelope(p,epoch);}
int __cdecl fm08_uefa_world_validate(const fm08_uefa_world_snapshot *p,unsigned int epoch)
{
    unsigned int y;int c,i;
    if(!p||!epoch||p->abi!=UEFA_WORLD_ABI||p->bytes!=sizeof *p||p->epoch!=epoch
        ||p->flags!=UEFA_WORLD_FINANCIAL_MODE||p->reserved||p->phase_season!=p->full.phase_season
        ||p->whole_event_sequence!=p->full.event_sequence||!full_envelope(&p->full,epoch)
        ||!fm08_uefa_finance_state_valid(&p->finance)
        ||p->finance_event_count!=p->finance.event_count
        ||p->finance_event_count>p->full.retired_events)return 0;
    if(!p->finance.year_count){
        if((p->full.annual_flags&5u)==4u)return 1; // pending earned field: no finance year/credits yet
        if(p->full.retired_events||p->whole_event_sequence||p->full.annual_flags
            ||!zero_bytes(&p->full.annual,sizeof p->full.annual))return 0;
        for(c=0;c<3;++c)if(p->full.phase.status.completed_stages[c]
            ||!zero_bytes(&p->full.phase.knockout[c],sizeof p->full.phase.knockout[c])
            ||!zero_bytes(&p->full.phase.cards[c],sizeof p->full.phase.cards[c]))return 0;
        return 1;
    }
    for(y=0;y<p->finance.year_count;++y)if(p->finance.years[y].season>p->phase_season)return 0;
    if(p->finance.years[p->finance.year_count-1].season!=p->phase_season)return 0;
    for(c=0;c<3;++c)for(i=0;i<36;++i)
        if(p->finance.years[p->finance.year_count-1].book.teams[c*36+i].team_uid
            !=p->full.phase.slot_uids[c][i])return 0;
    return 1;
}
int __cdecl fm08_uefa_world_wrap(const fm08_uefa_runtime_full_snapshot *full,
    const fm08_uefa_finance_state *finance,unsigned int epoch,int bootstrap,
    fm08_uefa_world_snapshot *output,unsigned int capacity)
{
    fm08_uefa_world_snapshot *candidate;int result=0;
    if(!full||!finance||!output||capacity!=sizeof *output||(bootstrap!=0&&bootstrap!=1)
        ||(!finance->year_count&&!bootstrap&&(full->annual_flags&5u)!=4u))return 0;
    candidate=malloc(sizeof *candidate);if(!candidate)return 0;
    memset(candidate,0,32);candidate->abi=UEFA_WORLD_ABI;candidate->bytes=sizeof *candidate;
    candidate->epoch=epoch;candidate->whole_event_sequence=full->event_sequence;
    candidate->phase_season=full->phase_season;candidate->finance_event_count=finance->event_count;
    candidate->flags=UEFA_WORLD_FINANCIAL_MODE;
    memcpy(&candidate->full,full,sizeof *full);memcpy(&candidate->finance,finance,sizeof *finance);
    if(fm08_uefa_world_validate(candidate,epoch)){memcpy(output,candidate,sizeof *output);result=1;}
    free(candidate);return result;
}
