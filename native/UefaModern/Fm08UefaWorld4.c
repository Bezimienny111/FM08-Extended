#include "Fm08UefaWorld4.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef char world4_full_offset[offsetof(fm08_uefa_world4_snapshot,full)==32?1:-1];
typedef char world4_finance_offset[offsetof(fm08_uefa_world4_snapshot,finance)==64404?1:-1];
typedef char world4_bytes[sizeof(fm08_uefa_world4_snapshot)==UEFA_WORLD4_BYTES?1:-1];

static int initial_same(const fm08_uefa_qualifying_state *q,const fm08_uefa_finance2_year *y)
{
    fm08_uefa_qualifying_node descriptor;int node,i,k,count=0;
    for(node=0;node<22;++node){
        if(!fm08_uefa_qualifying_node_info(q,node,&descriptor))return 0;
        for(i=0;i<descriptor.direct;++i){int uid=q->direct[node][i],found=0;
            for(k=0;k<(int)y->initial_count;++k)if(y->awards[k].team_uid==uid)found=1;
            if(!found)return 0;++count;
        }
    }return count==(int)y->initial_count;
}
int __cdecl fm08_uefa_world4_contents_validate(const fm08_uefa_runtime_full_snapshot *full,
    const fm08_uefa_finance2_state *finance,unsigned int epoch)
{
    const fm08_uefa_finance2_year *year;int c,i;
    if(!full||!finance||!epoch||!fm08_uefa_full_envelope_validate(full,epoch)
        ||!fm08_uefa_finance2_valid(finance,sizeof *finance)||finance->event_count>full->retired_events)return 0;
    if(!finance->year_count)return (full->annual_flags&5u)==4u;
    if((full->annual_flags&5u)==4u)return 0;
    year=&finance->years[finance->year_count-1];
    if(year->season!=full->phase_season)return 0;
    for(c=0;c<3;++c){
        if((year->frozen_groups&(1u<<(7+c)))&&!(full->phase.status.completed_stages[c]&1u))return 0;
        for(i=0;i<36;++i)if(year->awards[512+c*36+i].team_uid!=full->phase.slot_uids[c][i])return 0;
    }
    if(full->annual.abi&&full->annual.season==full->phase_season){
        if(!initial_same(&full->annual,year))return 0;
        if((year->frozen_groups&1u)&&full->annual.completed!=0x7FFFFu)return 0;
    }
    return 1;
}
int __cdecl fm08_uefa_world4_validate(const fm08_uefa_world4_snapshot *p,unsigned int epoch)
{
    return p&&epoch&&p->abi==4&&p->bytes==sizeof *p&&p->epoch==epoch&&p->flags==2&&!p->reserved
        &&p->phase_season==p->full.phase_season&&p->whole_event_sequence==p->full.event_sequence
        &&p->finance_event_count==p->finance.event_count
        &&fm08_uefa_world4_contents_validate(&p->full,&p->finance,epoch);
}
int __cdecl fm08_uefa_world4_wrap(const fm08_uefa_runtime_full_snapshot *full,
    const fm08_uefa_finance2_state *finance,unsigned int epoch,fm08_uefa_world4_snapshot *output,unsigned int capacity)
{
    if(!full||!finance||!output||capacity!=sizeof *output)return 0;
    // Validate inputs before touching output; no full-size temporary transport.
    if(!fm08_uefa_world4_contents_validate(full,finance,epoch))return 0;
    memset(output,0,32);output->abi=4;output->bytes=sizeof *output;
    output->epoch=epoch;output->whole_event_sequence=full->event_sequence;
    output->phase_season=full->phase_season;output->finance_event_count=finance->event_count;output->flags=2;
    memmove(&output->full,full,sizeof *full);memmove(&output->finance,finance,sizeof *finance);return 1;
}
