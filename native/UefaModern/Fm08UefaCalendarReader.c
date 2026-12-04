#include "Fm08UefaCalendarReader.h"
#include <windows.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned char byte;
typedef char calendar_transport_size[(sizeof(fm08_uefa_calendar_snapshot)==7936)?1:-1];
static int leap(int year){return year%4==0&&(year%100!=0||year%400==0);}
static int array(const byte *p,const void *vt,const void *const **data,int *count)
{
    int capacity;
    if(!p||*(const void *const *)p!=vt)return 0;
    *count=*(const short *)(p+8);capacity=*(const short *)(p+12);
    *data=*(const void *const *const *)(p+4);
    return *count>=0&&capacity>=*count&&(!*count||*data);
}
typedef int (*calendar_visitor)(void *,const byte *,int,int);
static int visit_calendar_years(const fm08_uefa_calendar_api *api,int season,
    fm08_uefa_load_existing_calendar_year load,void *load_context,calendar_visitor visit,void *context,int *missing_year)
{
    const byte *root=api->manager,*years[2]={NULL,NULL};const void *const *history;
    int count,i,y,day,category,j,history_count;unsigned int scanned=0;
    if(missing_year)*missing_year=0;
    if(!root||root[0x5CC]!=1||api->categories<1||api->categories>127
        ||!array(*(const byte *const *)(root+0x5E0),api->year_array_vtable,&history,&history_count)
        ||history_count>301)return -1;
    for(i=-1;i<history_count;++i){
        const byte *manager=i<0?root:history[i];int year;
        if(!manager||(i>=0&&(manager==root||manager[0x5CC]!=0)))return -1;
        year=*(const unsigned short *)(manager+0x5CA);
        if(year<season||year>season+1)continue;
        if(years[year-season])return -1;years[year-season]=manager;
    }
    for(y=0;y<2;++y){
        if(!years[y]&&load)years[y]=load(load_context,season+y);
        if(!years[y]){if(missing_year)*missing_year=season+y;return 0;}
        if(*(const unsigned short *)(years[y]+0x5CA)!=season+y
            ||(years[y]==root?years[y][0x5CC]!=1:years[y][0x5CC]!=0))return -1;
    }
    if(years[0]==years[1])return -1;
    for(y=0;y<2;++y){
        if(*(const unsigned short *)(years[y]+0x5CA)!=season+y)return -1;
        for(day=0;day<366;++day){
            const byte *const *buckets=*(const byte *const *const *)(years[y]+day*4);
            if(!buckets)return -1;
            for(category=0;category<api->categories;++category){
                const void *const *items;
                if(!array(buckets[category],api->fixture_array_vtable,&items,&count)
                    ||scanned+(unsigned int)count>1000000u)return -1;
                scanned+=(unsigned int)count;
                for(j=0;j<count;++j){int result;if(!items[j])return -1;
                    result=visit(context,items[j],season+y,day);if(result!=1)return result;
                }
            }
        }
    }
    return 1;
}
typedef struct {
    const fm08_uefa_calendar_api *api;fm08_uefa_calendar_snapshot *candidate;
    const void *(*teams)[36];int *found;
} phase_visit_context;
static int visit_phase_fixture(void *raw,const byte *fixture,int year,int day)
{
    static const int uids[3]={1301394,1301396,99000001};
    phase_visit_context *v=raw;const fm08_uefa_calendar_api *api=v->api;
    const byte *comp=*(const byte *const *)(fixture+8);const void *home,*away;
    int c,t,k,uid,hu,au,fd,fy,season=v->candidate->season;
    if(!comp)return 1;
    for(c=0;c<3&&comp!=api->competitions[c];++c){}
    if(c==3){uid=*(const int *)(comp+0x14);return uid==uids[0]||uid==uids[1]||uid==uids[2]?-1:1;}
    if(fixture[0x68]!=0||*(const unsigned short *)(fixture+0x4C)!=season)return 1;
    if((*(const void *const *)fixture!=api->fixture_vtable&&*(const void *const *)fixture!=api->past_fixture_vtable)
        ||*(const void *const *)(fixture+0x38)!=api->short_date_vtable)return -1;
    fd=*(const short *)(fixture+0x3C);fy=*(const unsigned short *)(fixture+0x3E);
    if(day>=365+leap(year)||fd!=day||fy!=year||(year==season&&day<181+leap(year))
        ||(year==season+1&&day>=181+leap(year)))return -1;
    home=*(const void *const *)(fixture+0x1C);away=*(const void *const *)(fixture+0x28);
    for(t=0;t<36&&v->teams[c][t]!=home;++t){}if(t==36)return -1;
    // Slot identities are retained in the expected record, not inferred from
    // an arbitrary TEAM pointer. The canonical pointer supplies its exact UID.
    hu=*(const int *)((const byte *)home+0x14);
    for(t=0;t<36&&v->teams[c][t]!=away;++t){}if(t==36)return -1;au=*(const int *)((const byte *)away+0x14);
    for(k=0;k<396;++k)if(v->candidate->records[k].competition_uid==uids[c]
        &&v->candidate->records[k].home_uid==hu&&v->candidate->records[k].away_uid==au)break;
    if(k==396||v->found[k])return -1;
    v->found[k]=1;v->candidate->records[k].native_date=((unsigned int)year<<16)|(unsigned int)day;
    return 1;
}
static int read_calendar(const fm08_uefa_runtime_full_snapshot *source,const fm08_uefa_calendar_api *api,
    fm08_uefa_calendar_snapshot *output)
{
    static const int uids[3]={1301394,1301396,99000001};
    fm08_uefa_calendar_snapshot candidate;const void *teams[3][36];
    const byte *root=api->manager;phase_visit_context context;
    int c,t,day,slot,match=0,i,k,found[396]={0},result;
    if(!source||source->abi!=2||source->bytes!=sizeof *source||(source->annual_flags!=3&&source->annual_flags!=7)
        ||source->phase_season<1901||source->phase_season>=2200||source->annual.season!=source->phase_season
        ||(source->annual.abi!=1&&source->annual.abi!=2)||source->annual.bytes!=sizeof source->annual
        ||source->annual.completed!=0x7FFFFu
        ||source->phase.abi!=1||source->phase.bytes!=sizeof source->phase
        ||!source->phase.status.configured||source->phase.status.world_mode!=2||source->phase.status.setup_status<1
        ||!source->phase.status.world_epoch||!root||root[0x5CC]!=1||api->categories<1||api->categories>127)return -1;
    memset(&candidate,0,sizeof candidate);candidate.abi=1;candidate.bytes=sizeof candidate;candidate.season=source->phase_season;
    for(c=0;c<3;++c){
        const byte *comp=api->competitions[c];int games=c==2?6:8;
        const complg_draw_t *plan=&source->plans[c];
        if(!comp||*(const int *)(comp+0x14)!=uids[c]||*(const unsigned short *)(comp+0xD8)!=candidate.season
            ||comp[0xE9]!=(c?22:21)||api->competition_lookup(api->database,NULL,uids[c])!=comp
            ||plan->uid!=uids[c]||plan->stage!=0||plan->teams!=36||plan->rows!=games||plan->slots!=36)return -1;
        for(t=0;t<36;++t){int uid=source->phase.slot_uids[c][t];
            if(uid<=0)return -1;
            for(i=0;i<c*36+t;++i)if(source->phase.slot_uids[i/36][i%36]==uid)return -1;
            teams[c][t]=api->team_lookup(api->database,NULL,uid);
            if(!teams[c][t]||*(const int *)((const byte *)teams[c][t]+0x14)!=uid)return -1;
        }
        for(day=0;day<games;++day){int n=0;
            for(slot=0;slot<36;++slot){
                // The raw native fixed plan is signed8-bit with64 columns.
                int other=(signed char)((const byte *)plan)[20+day*64+slot];
                int away=other<0?-other:other;
                if(away<1||away>36||away==slot+1
                    ||(signed char)((const byte *)plan)[20+day*64+away-1]!=(other>0?-(slot+1):slot+1))return -1;
                if(other>0){fm08_uefa_calendar_record *r=&candidate.records[match++];
                    r->competition_uid=uids[c];r->season=candidate.season;
                    r->home_uid=source->phase.slot_uids[c][slot];r->away_uid=source->phase.slot_uids[c][away-1];++n;
                }
            }
            if(n!=18)return -1;
        }
    }
    if(match!=396)return -1;
    context.api=api;context.candidate=&candidate;context.teams=teams;context.found=found;
    result=visit_calendar_years(api,candidate.season,NULL,NULL,visit_phase_fixture,&context,NULL);
    if(result!=1)return result;
    for(k=0;k<396;++k)if(!found[k])return 0;
    candidate.count=396;memcpy(output,&candidate,sizeof candidate);return 1;
}
int __cdecl fm08_uefa_read_phase_calendar(const fm08_uefa_runtime_full_snapshot *source,
    const fm08_uefa_calendar_api *api,fm08_uefa_calendar_snapshot *output,unsigned int bytes)
{
    int result;
    if(!api||api->abi!=1||!output||bytes!=sizeof *output||!api->fixture_array_vtable||!api->year_array_vtable
        ||!api->fixture_vtable||!api->past_fixture_vtable||!api->short_date_vtable||!api->database
        ||!api->team_lookup||!api->competition_lookup)return -1;
    __try {result=read_calendar(source,api,output);}
    __except(EXCEPTION_EXECUTE_HANDLER){result=-1;}
    return result;
}
typedef char score_archive_size[(sizeof(fm08_uefa_score_archive)==FM08_UEFA_SCORE_ARCHIVE_BYTES)?1:-1];
typedef char score_archive_record_size[(sizeof(fm08_uefa_score_archive_record)==28)?1:-1];
typedef struct {
    const fm08_uefa_runtime_full_snapshot *source;const fm08_uefa_score_archive_api *api;
    fm08_uefa_score_archive *candidate;fm08_uefa_score_archive_progress *progress;
    int seen[FM08_UEFA_SCORE_ARCHIVE_MAX];
    int phase_only,phase_cup;
} archive_context;
static int expected_add(archive_context *v,int cup,int stage,int home,int away)
{
    static const int uids[3]={1301394,1301396,99000001};
    fm08_uefa_score_archive_record *r;const void *h,*a;int i;
    if(v->candidate->count>=FM08_UEFA_SCORE_ARCHIVE_MAX){v->progress->reason=UEFA_ARCHIVE_CAPACITY;return 0;}
    if(home<=0||away<=0||home==away)return 0;
    h=v->api->calendar->team_lookup(v->api->calendar->database,NULL,home);
    a=v->api->calendar->team_lookup(v->api->calendar->database,NULL,away);
    if(!h||!a||*(const int *)((const byte *)h+0x14)!=home||*(const int *)((const byte *)a+0x14)!=away
        ||v->api->score->team_lookup(v->api->score->database,NULL,home)!=h
        ||v->api->score->team_lookup(v->api->score->database,NULL,away)!=a)return 0;
    for(i=0;i<v->candidate->count;++i){
        r=&v->candidate->records[i];
        if(r->competition_uid==uids[cup]&&r->stage==stage&&r->home_uid==home&&r->away_uid==away)return 0;
    }
    r=&v->candidate->records[v->candidate->count++];r->competition_uid=uids[cup];
    r->season=v->source->phase_season;r->stage=stage;r->home_uid=home;r->away_uid=away;
    return 1;
}
static int build_expected_archive(archive_context *v)
{
    static const int uids[3]={1301394,1301396,99000001},starts[5]={0,8,16,20,22},sizes[5]={16,16,8,4,2};
    const fm08_uefa_runtime_full_snapshot *s=v->source;int c,node,i,j,day,pairs[128],field[36];
    if(!s||s->abi!=2||s->bytes!=sizeof *s||(s->annual_flags!=3&&s->annual_flags!=7)
        ||s->phase_season<1900||s->phase_season>=2200||s->phase.abi!=1||s->phase.bytes!=sizeof s->phase
        ||!s->phase.status.configured||s->phase.status.world_mode!=2||s->phase.status.setup_status<1
        ||!s->phase.status.world_epoch||s->annual.season!=s->phase_season||s->annual.completed!=0x7FFFFu
        ||!fm08_uefa_qualifying_validate(&s->annual))return 0;
    v->candidate->abi=FM08_UEFA_SCORE_ARCHIVE_ABI;v->candidate->bytes=sizeof *v->candidate;
    v->candidate->season=s->phase_season;
    for(c=0;c<3;++c){
        const byte *comp=v->api->calendar->competitions[c];
        if(!comp||*(const unsigned int *)comp!=0x015F6D4Cu||*(const int *)(comp+0x14)!=uids[c]
            ||comp[0xE9]!=(c?22:21)||*(const unsigned short *)(comp+0xD8)!=s->phase_season
            ||v->api->calendar->competition_lookup(v->api->calendar->database,NULL,uids[c])!=comp
            ||v->api->score->competition_lookup(v->api->score->database,NULL,uids[c])!=comp
            ||s->phase.status.completed_stages[c]!=63u||s->phase.knockout[c].completed!=23
            ||s->phase.cards[c].problem||s->phase.cards[c].count!=(c==2?108:144)
            ||fm08_uefa_qualifying_field(&s->annual,19+c,field,36)!=36)return 0;
        for(i=0;i<36;++i){
            for(j=0;j<36&&field[j]!=s->phase.slot_uids[c][i];++j){}if(j==36)return 0;
            for(j=0;j<c*36+i;++j)if(s->phase.slot_uids[j/36][j%36]==s->phase.slot_uids[c][i])return 0;
        }
    }
    // Deterministic qualification node/tie/leg order, using actual resolved
    // outcomes; sparse/BYE promotions do not invent a pair or match.
    for(node=0;node<19;++node){
        fm08_uefa_qualifying_node info;
        if(!fm08_uefa_qualifying_node_info(&s->annual,node,&info))return 0;
        if(!info.teams)continue;
        if(fm08_uefa_qualifying_pair_uids(&s->annual,node,pairs,128)!=info.teams)return 0;
        for(i=0;i<info.teams;i+=2)if(!expected_add(v,info.cup,info.native_stage,pairs[i],pairs[i+1])
            ||!expected_add(v,info.cup,info.native_stage,pairs[i+1],pairs[i]))return 0;
    }
    for(c=0;c<3;++c){
        const complg_draw_t *p=&s->plans[c];int games=c==2?6:8;
        if(p->uid!=uids[c]||p->stage||p->teams!=36||p->rows!=games||p->slots!=36)return 0;
        for(day=0;day<games;++day){int count=0;
            for(i=0;i<36;++i){
                int other=(signed char)((const byte *)p)[20+day*64+i],a=other<0?-other:other;
                if(a<1||a>36||a==i+1||(signed char)((const byte *)p)[20+day*64+a-1]!=(other>0?-(i+1):i+1))return 0;
                if(other>0){++count;if(!expected_add(v,c,0,s->phase.slot_uids[c][i],s->phase.slot_uids[c][a-1]))return 0;}
            }
            if(count!=18)return 0;
        }
    }
    for(c=0;c<3;++c){
        const fm08_uefa_runtime_knockout *k=&s->phase.knockout[c];fm08_uefa_bracket expected;
        if(!fm08_uefa_bracket_build(uids[c],k->bracket.ranked_uids,36,s->phase.bracket_decisions[c],&expected)
            ||memcmp(&expected,&k->bracket,sizeof expected))return 0;
        for(i=0;i<36;++i){for(j=0;j<36&&k->bracket.ranked_uids[i]!=s->phase.slot_uids[c][j];++j){}if(j==36)return 0;}
        for(node=0;node<5;++node){
            if(!fm08_uefa_bracket_round(&expected,node,k->winners,starts[node],pairs,sizes[node]))return 0;
            for(i=0;i<sizes[node];i+=2){
                int winner=k->winners[starts[node]+i/2];
                if((winner!=pairs[i]&&winner!=pairs[i+1])||!expected_add(v,c,node+1,pairs[i],pairs[i+1])
                    ||(node!=4&&!expected_add(v,c,node+1,pairs[i+1],pairs[i])))return 0;
            }
        }
    }
    return 1;
}
static int build_expected_phase_scores(archive_context *v)
{
    static const int uids[3]={1301394,1301396,99000001};
    const fm08_uefa_runtime_full_snapshot *s=v->source;const byte *comp,*phase;
    const void *const *stages;const complg_draw_t *p;int c=v->phase_cup,field[36],i,j,day,games;
    if(c<0||c>2||!s||s->abi!=2||s->bytes!=sizeof *s||(s->annual_flags!=3&&s->annual_flags!=7)
       ||s->phase_season<1900||s->phase_season>=2200||s->phase.abi!=1||s->phase.bytes!=sizeof s->phase
       ||!s->phase.status.configured||s->phase.status.world_mode!=2||s->phase.status.setup_status<1
       ||!s->phase.status.world_epoch||s->annual.season!=s->phase_season||s->annual.completed!=0x7FFFFu
       ||!fm08_uefa_qualifying_validate(&s->annual)||!(s->phase.status.completed_stages[c]&1u)
       ||s->phase.cards[c].problem||s->phase.cards[c].count!=(c==2?108:144))return 0;
    comp=v->api->calendar->competitions[c];
    if(!comp||*(const unsigned int *)comp!=0x015F6D4Cu||*(const int *)(comp+0x14)!=uids[c]
       ||comp[0xE9]!=(c?22:21)||*(const unsigned short *)(comp+0xD8)!=s->phase_season
       ||v->api->calendar->competition_lookup(v->api->calendar->database,NULL,uids[c])!=comp
       ||v->api->score->competition_lookup(v->api->score->database,NULL,uids[c])!=comp
       ||!comp[0xD4]||!(stages=*(const void *const *const *)(comp+0xD0))||!(phase=stages[0])
       ||*(const unsigned int *)phase!=0x015FF21Cu||phase[0x18]||phase[0x20]!=1||phase[0x38]!=36
       ||*(const void *const *)(phase+0x30)!=comp||fm08_uefa_qualifying_field(&s->annual,19+c,field,36)!=36)return 0;
    for(i=0;i<36;++i){
        for(j=0;j<36&&field[j]!=s->phase.slot_uids[c][i];++j){}if(j==36)return 0;
        for(j=0;j<i;++j)if(s->phase.slot_uids[c][j]==s->phase.slot_uids[c][i])return 0;
    }
    v->candidate->abi=FM08_UEFA_SCORE_ARCHIVE_ABI;v->candidate->bytes=sizeof *v->candidate;v->candidate->season=s->phase_season;
    games=c==2?6:8;p=&s->plans[c];
    if(p->uid!=uids[c]||p->stage||p->teams!=36||p->rows!=games||p->slots!=36)return 0;
    for(day=0;day<games;++day){int count=0;
        for(i=0;i<36;++i){
            int other=(signed char)((const byte *)p)[20+day*64+i],a=other<0?-other:other;
            if(a<1||a>36||a==i+1||(signed char)((const byte *)p)[20+day*64+a-1]!=(other>0?-(i+1):i+1))return 0;
            if(other>0){++count;if(!expected_add(v,c,0,s->phase.slot_uids[c][i],s->phase.slot_uids[c][a-1]))return 0;}
        }if(count!=18)return 0;
    }return v->candidate->count==games*18;
}
static int visit_archive_fixture(void *raw,const byte *fixture,int year,int day)
{
    static const int uids[3]={1301394,1301396,99000001};
    archive_context *v=raw;const fm08_uefa_calendar_api *api=v->api->calendar;
    const byte *comp=*(const byte *const *)(fixture+8),*home,*away;
    fm08_uefa_match_score score;fm08_uefa_score_archive_record *r;int c,i,hu,au,stage,result,season=v->candidate->season;
    if(!comp)return 1;
    if(v->phase_only){
        if(comp!=api->competitions[v->phase_cup])return *(const int *)(comp+0x14)==uids[v->phase_cup]?-1:1;
        if(fixture[0x68]!=0)return 1;
    }
    for(c=0;c<3&&comp!=api->competitions[c];++c){}
    if(c==3){int uid=*(const int *)(comp+0x14);return uid==uids[0]||uid==uids[1]||uid==uids[2]?-1:1;}
    if(*(const unsigned short *)(fixture+0x4C)!=season)return 1;
    if(*(const short *)(fixture+0x3C)!=day||*(const unsigned short *)(fixture+0x3E)!=year)return -1;
    home=*(const byte *const *)(fixture+0x1C);away=*(const byte *const *)(fixture+0x28);
    if(!home||!away)return -1;hu=*(const int *)(home+0x14);au=*(const int *)(away+0x14);stage=fixture[0x68];
    for(i=0;i<v->candidate->count;++i){r=&v->candidate->records[i];
        if(r->competition_uid==uids[c]&&r->stage==stage&&r->home_uid==hu&&r->away_uid==au)break;
    }
    if(i==v->candidate->count||v->seen[i])return -1;
    v->seen[i]=1;
    result=fm08_uefa_read_archived_fixture_score(fixture,comp,season,stage,hu,au,v->api->score,&score);
    if(result<0)return -1;
    if(!result){v->progress->reason=UEFA_ARCHIVE_PENDING_SCORE;v->progress->missing_year=year;
        if(v->progress->missing_index<0)v->progress->missing_index=i;return 1;}
    r=&v->candidate->records[i];r->native_date=score.native_date;
    r->packed_goals=(unsigned int)score.home_goals|((unsigned int)score.away_goals<<8);++v->progress->found;
    return 1;
}
static int read_score_scope(const fm08_uefa_runtime_full_snapshot *source,int phase_cup,
    const fm08_uefa_score_archive_api *api,fm08_uefa_score_archive *output,unsigned int bytes,
    fm08_uefa_score_archive_progress *progress)
{
    archive_context *v;fm08_uefa_score_archive *candidate;int result=-1,i,missing_year=0;
    if(!progress)return -1;
    memset(progress,0,sizeof *progress);progress->reason=UEFA_ARCHIVE_INVALID;progress->missing_index=-1;
    if(!api||!api->calendar||!api->score||!output||bytes!=sizeof *output||api->calendar->abi!=1||api->score->abi!=1
        ||!api->calendar->database||api->score->database!=api->calendar->database
        ||!api->calendar->team_lookup||!api->calendar->competition_lookup||!api->score->team_lookup||!api->score->competition_lookup
        ||!api->calendar->fixture_array_vtable||!api->calendar->year_array_vtable)return -1;
    v=calloc(1,sizeof *v);candidate=calloc(1,sizeof *candidate);
    if(!v||!candidate){free(v);free(candidate);return -1;}
    v->source=source;v->api=api;v->candidate=candidate;v->progress=progress;v->phase_only=phase_cup>=0;v->phase_cup=phase_cup;
    __try {
        if(v->phase_only?build_expected_phase_scores(v):build_expected_archive(v)){
            progress->expected=candidate->count;progress->reason=0;
            result=visit_calendar_years(api->calendar,candidate->season,api->load_existing_year,api->load_context,
                visit_archive_fixture,v,&missing_year);
            if(!result&&missing_year){progress->reason=UEFA_ARCHIVE_MISSING_YEAR;progress->missing_year=missing_year;}
            if(result==1&&progress->found!=candidate->count){result=0;
                if(!progress->reason)progress->reason=UEFA_ARCHIVE_MISSING_FIXTURE;
                if(progress->missing_index<0)for(i=0;i<candidate->count;++i)if(!v->seen[i]){progress->missing_index=i;break;}
            }
            if(result==1){memcpy(output,candidate,sizeof *output);progress->missing_index=-1;progress->missing_year=0;}
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){result=-1;}
    if(result<0&&progress->reason!=UEFA_ARCHIVE_CAPACITY)progress->reason=UEFA_ARCHIVE_INVALID;
    free(candidate);free(v);return result;
}
int __cdecl fm08_uefa_read_score_archive(const fm08_uefa_runtime_full_snapshot *source,
    const fm08_uefa_score_archive_api *api,fm08_uefa_score_archive *output,unsigned int bytes,
    fm08_uefa_score_archive_progress *progress)
{return read_score_scope(source,-1,api,output,bytes,progress);}
int __cdecl fm08_uefa_read_phase_scores(const fm08_uefa_runtime_full_snapshot *source,int cup,
    const fm08_uefa_score_archive_api *api,fm08_uefa_score_archive *output,unsigned int bytes,
    fm08_uefa_score_archive_progress *progress)
{return cup>=0&&cup<3?read_score_scope(source,cup,api,output,bytes,progress):-1;}
