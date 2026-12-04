#include "Fm08UefaClubInfo.h"
#include <windows.h>

int __cdecl fm08_uefa_club_info_project(const fm08_uefa_qualifying_state *s,
    const fm08_uefa_qualifier_metadata *m,int team,int nation,int *cup_uid)
{
    static const int cups[3]={1301394,1301396,99000001};
    fm08_uefa_qualifying_node node;int i,n,cup=-1,known=0,field[128],count;
    if(!cup_uid||team<=0||nation<=0||!fm08_uefa_qualifier_metadata_valid(s,m))return -1;
    for(i=0;i<m->count;++i){
        if(m->clubs[i].nation==nation)known=1;
        if(m->clubs[i].uid==team&&m->clubs[i].nation!=nation)return -1;
    }
    if(!known)return 0; /* another continent / unclassified: stock request */
    for(n=0;n<22;++n){
        if(!fm08_uefa_qualifying_node_info(s,n,&node))return -1;
        for(i=0;i<node.direct;++i)if(s->direct[n][i]==team){
            if(cup>=0)return -1;
            cup=node.cup;
        }
    }
    /* Only ACTUALLY resolved, drawn lower-cup fields count. Forecast tokens
     * are not people. A club never moves upwards during this season; keeping
     * its last cup after elimination describes participation, not qualification. */
    if(cup>=0)for(n=7;n<19;++n){
        if(!(s->drawn&(1u<<n)))continue;
        if(!fm08_uefa_qualifying_node_info(s,n,&node))return -1;
        count=fm08_uefa_qualifying_pair_uids(s,n,field,128);
        if(count==-2)continue;
        if(count<0||count!=node.teams)return -1;
        for(i=0;i<count;++i)if(field[i]==team&&node.cup>cup)cup=node.cup;
    }
    *cup_uid=cup<0?0:cups[cup];return 1;
}

static fm08_uefa_club_info_api api;
static int configured;
volatile long fm08_uefa_club_info_events[8];
static void event(int n){InterlockedIncrement(&fm08_uefa_club_info_events[n]);}
int __cdecl fm08_uefa_club_info_configure(const fm08_uefa_club_info_api *a)
{
    if(configured||!a||a->abi!=1||!a->mode||!a->team||!a->prepare||!a->check
        ||!a->competition||!a->original)return 0;
    api=*a;configured=1;return 1;
}
const void *__fastcall fm08_uefa_club_info_current(void *context,void *unused)
{
    fm08_uefa_club_info_value value={0};const void *team,*comp;int mode,result;(void)unused;
    event(0);if(!configured){event(4);return NULL;}
    mode=api.mode(api.context);
    if(mode==0){event(1);return api.original(context,NULL);}
    if(mode!=1){event(4);return NULL;}
    team=api.team(api.context,context);
    if(!team){event(1);return api.original(context,NULL);}
    result=api.prepare(api.context,team,&value);
    if(result==0){event(1);return api.original(context,NULL);}
    if(result!=1||value.team<=0||value.nation<=0||value.season<1901||value.season>2200
        ||!value.epoch||!value.token||api.check(api.context,&value)!=1){event(4);return NULL;}
    if(!value.cup_uid){event(3);return NULL;}
    if(value.cup_uid!=1301394&&value.cup_uid!=1301396&&value.cup_uid!=99000001){event(4);return NULL;}
    comp=api.competition(api.context,value.cup_uid,value.season);
    if(!comp||api.check(api.context,&value)!=1){event(4);return NULL;}
    event(2);return comp;
}
