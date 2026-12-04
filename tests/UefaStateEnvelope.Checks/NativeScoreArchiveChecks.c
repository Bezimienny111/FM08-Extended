#include "Fm08UefaCalendarReader.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char byte;
typedef struct {const void *vt;const void **data;short count,pad,capacity,pad2;} array16;
static byte managers[2][0x5E4],comps[4][0x240],teams[512][0x30],fixtures[1804][0x100],stage_objects[3][13][0x70];
static const void *stages[3][13],*day_arrays[2][366][3],*item_arrays[2][366][3][64],*history_items[2];
static array16 buckets[2][366][3],history;
static int array_vt,year_vt,database,checks,number,qual_count,lp_count,ko_count,team_count,setup_bad;
static int fixture_y[1804],fixture_d[1804],fixture_c[1804],loader_calls,loader_bad;
static fm08_uefa_runtime_full_snapshot source,original;
static fm08_uefa_calendar_api calendar;
static fm08_uefa_score_api score_api;
static fm08_uefa_score_archive_api api;
static fm08_uefa_score_archive golden,output,before;
static fm08_uefa_score_archive_progress progress;
#define CHECK(v,label) do {++checks;if(!(v)){printf("FAIL %s line%d\n",label,__LINE__);return 1;}}while(0)
static byte *team(int uid)
{
    int i;for(i=0;i<team_count;++i)if(*(int *)(teams[i]+0x14)==uid)return teams[i];
    if(uid<=0||team_count>=512){setup_bad=1;return NULL;}
    *(int *)(teams[team_count]+0x14)=uid;return teams[team_count++];
}
static void *__fastcall lookup_team(void *db,void *unused,int uid)
{
    int i;(void)unused;if(db!=&database)return NULL;
    for(i=0;i<team_count;++i)if(*(int *)(teams[i]+0x14)==uid)return teams[i];return NULL;
}
static void *__fastcall lookup_comp(void *db,void *unused,int uid)
{
    int i;(void)unused;if(db!=&database)return NULL;
    for(i=0;i<3;++i)if(*(int *)(comps[i]+0x14)==uid)return comps[i];return NULL;
}
static const void *__fastcall score_team(void *db,void *unused,int uid){return lookup_team(db,unused,uid);}
static const void *__fastcall score_comp(void *db,void *unused,int uid){return lookup_comp(db,unused,uid);}
static void bucket_append(int i,int y,int d,int c)
{
    array16 *a=&buckets[y][d][c];
    if(a->count>=64){setup_bad=1;return;}a->data[a->count++]=fixtures[i];fixture_y[i]=y;fixture_d[i]=d;fixture_c[i]=c;
}
static void make_match(int cup,int stage,int home_uid,int away_uid,int y,int d)
{
    static const int uids[3]={1301394,1301396,99000001};
    byte *f;fm08_uefa_score_archive_record *r;int h=2,a=1,hr=1,ar=10;
    if(number>=1800){setup_bad=1;return;}f=fixtures[number];r=&golden.records[number];
    *(unsigned int *)f=0x0152CC74;*(void **)(f+8)=comps[cup];*(void **)(f+0x1C)=team(home_uid);*(void **)(f+0x28)=team(away_uid);
    *(unsigned int *)(f+0x38)=0x0121A5BC;*(short *)(f+0x3C)=(short)d;
    *(short *)(f+0x3E)=(short)(source.phase_season+y);*(short *)(f+0x4C)=(short)source.phase_season;f[0x68]=(byte)stage;
    memset(f+0x88,0xFF,12);
    if(number%5==1){h=a=0;hr=3;ar=10;f[0x8B]=5;f[0x91]=4;} // actual drawn goals, penalty result excluded
    else if(number%5==2){h=3;a=2;hr=2;ar=10;f[0x8A]=(byte)h;f[0x90]=(byte)a;}
    else if(number%5==3){h=a=2;hr=ar=9;}
    else if(number%5==4){h=1;a=2;hr=10;ar=1;}
    f[0x88]=(byte)(number%5==2?1:h);f[0x8E]=(byte)(number%5==2?1:a);f[0x8D]=(byte)hr;f[0x93]=(byte)ar;
    r->competition_uid=uids[cup];r->season=source.phase_season;r->stage=stage;r->home_uid=home_uid;r->away_uid=away_uid;
    r->native_date=((unsigned int)(source.phase_season+y)<<16)|(unsigned int)d;r->packed_goals=(unsigned int)h|((unsigned int)a<<8);
    bucket_append(number++,y,d,cup);
}
static void setup(void)
{
    static const int uids[3]={1301394,1301396,99000001},starts[5]={0,8,16,20,22},sizes[5]={16,16,8,4,2};
    int y,d,c,node,i,pairs[128];
    source=original;number=qual_count=lp_count=ko_count=team_count=setup_bad=loader_calls=loader_bad=0;
    memset(managers,0,sizeof managers);memset(comps,0,sizeof comps);memset(teams,0,sizeof teams);memset(fixtures,0,sizeof fixtures);
    memset(buckets,0,sizeof buckets);memset(&golden,0,sizeof golden);memset(&calendar,0,sizeof calendar);memset(&api,0,sizeof api);
    for(y=0;y<2;++y){
        *(short *)(managers[y]+0x5CA)=(short)(source.phase_season+y);managers[y][0x5CC]=(byte)(y==0);
        for(d=0;d<366;++d){*(const void **)(managers[y]+d*4)=day_arrays[y][d];
            for(c=0;c<3;++c){day_arrays[y][d][c]=&buckets[y][d][c];buckets[y][d][c].vt=&array_vt;
                buckets[y][d][c].data=item_arrays[y][d][c];buckets[y][d][c].capacity=64;}
        }
    }
    history.vt=&year_vt;history.data=history_items;history.count=1;history.capacity=2;history_items[0]=managers[1];
    *(void **)(managers[0]+0x5E0)=&history;
    calendar.abi=1;calendar.manager=managers[0];calendar.categories=3;calendar.fixture_array_vtable=&array_vt;calendar.year_array_vtable=&year_vt;
    calendar.fixture_vtable=(void *)0x0152CFD0;calendar.past_fixture_vtable=(void *)0x0152CC74;calendar.short_date_vtable=(void *)0x0121A5BC;
    calendar.database=&database;calendar.team_lookup=lookup_team;calendar.competition_lookup=lookup_comp;
    score_api.abi=1;score_api.database=&database;score_api.team_lookup=score_team;score_api.competition_lookup=score_comp;
    api.calendar=&calendar;api.score=&score_api;
    for(c=0;c<3;++c){
        calendar.competitions[c]=comps[c];*(unsigned int *)comps[c]=0x015F6D4C;*(int *)(comps[c]+0x14)=uids[c];
        comps[c][0xE9]=(byte)(c?22:21);*(short *)(comps[c]+0xD8)=(short)source.phase_season;
        *(const void ***)(comps[c]+0xD0)=stages[c];comps[c][0xD4]=13;
        for(i=0;i<13;++i){stages[c][i]=stage_objects[c][i];memset(stage_objects[c][i],0,sizeof stage_objects[c][i]);
            *(unsigned int *)stage_objects[c][i]=i?0x015F6914:0x015FF21C;stage_objects[c][i][0x18]=(byte)i;
            *(void **)(stage_objects[c][i]+0x30)=comps[c];}
    }
    for(node=0;node<19;++node){
        fm08_uefa_qualifying_node info;
        if(!fm08_uefa_qualifying_node_info(&source.annual,node,&info)){setup_bad=1;return;}
        if(!info.teams)continue;
        if(fm08_uefa_qualifying_pair_uids(&source.annual,node,pairs,128)!=info.teams){setup_bad=1;return;}
        for(i=0;i<info.teams;i+=2){make_match(info.cup,info.native_stage,pairs[i],pairs[i+1],0,185+node*3);
            make_match(info.cup,info.native_stage,pairs[i+1],pairs[i],0,186+node*3);}
    }
    qual_count=number;
    for(c=0;c<3;++c)for(d=0;d<(c==2?6:8);++d)for(i=0;i<36;++i){
        int v=(signed char)((const byte *)&source.plans[c])[20+d*64+i];if(v<=0)continue;
        make_match(c,0,source.phase.slot_uids[c][i],source.phase.slot_uids[c][v-1],d>=4?1:0,d>=4?10+(d-4)*10:250+d*21);
    }
    lp_count=number-qual_count;
    for(c=0;c<3;++c)for(node=0;node<5;++node){
        if(!fm08_uefa_bracket_round(&source.phase.knockout[c].bracket,node,source.phase.knockout[c].winners,starts[node],pairs,sizes[node])){setup_bad=1;return;}
        for(i=0;i<sizes[node];i+=2){make_match(c,node+1,pairs[i],pairs[i+1],1,45+node*23);
            if(node!=4)make_match(c,node+1,pairs[i+1],pairs[i],1,52+node*23);}
    }
    ko_count=number-qual_count-lp_count;golden.abi=1;golden.bytes=sizeof golden;golden.season=source.phase_season;golden.count=number;
}
static unsigned int memory_hash(void)
{
    const byte *parts[7]={(const byte *)managers,(const byte *)comps,(const byte *)teams,(const byte *)fixtures,
        (const byte *)buckets,(const byte *)item_arrays,(const byte *)&source};
    const unsigned int sizes[7]={sizeof managers,sizeof comps,sizeof teams,sizeof fixtures,sizeof buckets,sizeof item_arrays,sizeof source};
    unsigned int h=2166136261u,i,j;for(i=0;i<7;++i)for(j=0;j<sizes[i];++j)h=(h^parts[i][j])*16777619u;return h;
}
static int refuses(int expected,int reason)
{
    unsigned int h=memory_hash();int result;memset(&output,0xA5,sizeof output);memcpy(&before,&output,sizeof before);
    result=fm08_uefa_read_score_archive(&source,&api,&output,sizeof output,&progress);
    if(result!=expected||progress.reason!=reason||memcmp(&output,&before,sizeof output)||memory_hash()!=h){
        printf("REFUSAL got%d reason%d expected%d/%d found%d/%d\n",result,progress.reason,expected,reason,progress.found,progress.expected);return 0;}
    return 1;
}
static const void *__cdecl trusted_loader(void *context,int year)
{
    ++loader_calls;if(context!=&api||loader_bad)return managers[0];
    return year==source.phase_season+1?managers[1]:year==source.phase_season?managers[0]:NULL;
}
static void move_fixture(int index,int y,int d)
{
    array16 *a=&buckets[fixture_y[index]][fixture_d[index]][fixture_c[index]];int j;
    for(j=0;j<a->count&&a->data[j]!=fixtures[index];++j){}if(j==a->count){setup_bad=1;return;}
    for(;j<a->count-1;++j)a->data[j]=a->data[j+1];--a->count;
    *(short *)(fixtures[index]+0x3C)=(short)d;*(short *)(fixtures[index]+0x3E)=(short)(source.phase_season+y);
    bucket_append(index,y,d,fixture_c[index]);golden.records[index].native_date=((unsigned int)(source.phase_season+y)<<16)|(unsigned int)d;
}
static void *load_code(const char *path)
{
    FILE *f=fopen(path,"rb");long n;void *p;SIZE_T read;
    if(!f)return NULL;if(fseek(f,0,SEEK_END)||(n=ftell(f))<=0||n>256){fclose(f);return NULL;}
    rewind(f);p=VirtualAlloc(NULL,(SIZE_T)n,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    read=p?fread(p,1,(size_t)n,f):0;fclose(f);if(read!=(SIZE_T)n||!FlushInstructionCache(GetCurrentProcess(),p,(SIZE_T)n))return NULL;return p;
}
typedef const byte *(__fastcall *native_record)(const void *,void *,char);
typedef char (__fastcall *native_goals)(const void *,void *,char,char,char);
static int phase_scope_checks(void)
{
    int c,k,i,result,start,expected;unsigned int hash;
    for(c=0;c<3;++c){
        setup();CHECK(!setup_bad,"phase-score owned fixtures prepared");
        for(k=0;k<3;++k){source.phase.status.completed_stages[k]=(unsigned int)(k==c);
            source.phase.knockout[k].completed=0;stage_objects[k][0][0x20]=(byte)(k==c);stage_objects[k][0][0x38]=36;}
        expected=c==2?108:144;start=qual_count+c*144;hash=memory_hash();
        CHECK(fm08_uefa_read_phase_scores(&source,c,&api,&output,sizeof output,&progress)==1
            &&progress.found==expected&&progress.expected==expected&&output.count==expected&&!progress.reason
            &&memory_hash()==hash,"one phase reads exact144/108 before ALL finals; no source mutation");
        for(i=0;i<expected;++i)CHECK(!memcmp(&output.records[i],&golden.records[start+i],sizeof output.records[i]),
            "phase scores retain exact native orientation/dates/ET-without-penalties");
        CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"partial season cannot use full-season archive channel");
        memset(&output,0xA5,sizeof output);before=output;source.phase.status.completed_stages[c]=0;
        CHECK(fm08_uefa_read_phase_scores(&source,c,&api,&output,sizeof output,&progress)==-1
            &&!memcmp(&output,&before,sizeof output),"unfinished phase refuses without partial output");
        source.phase.status.completed_stages[c]=1;stage_objects[c][0][0x20]=0;
        CHECK(fm08_uefa_read_phase_scores(&source,c,&api,&output,sizeof output,&progress)==-1
            &&!memcmp(&output,&before,sizeof output),"native phase object must also be completed");
        stage_objects[c][0][0x20]=1;bucket_append(start,fixture_y[start],fixture_d[start],fixture_c[start]);
        result=fm08_uefa_read_phase_scores(&source,c,&api,&output,sizeof output,&progress);
        CHECK(result==-1&&!memcmp(&output,&before,sizeof output),"duplicate completed phase fixture refuses scoped packet");
    }
    return 0;
}
int main(int argc,char **argv)
{
    FILE *f;int i,result;unsigned int h;native_record record;native_goals goals;fm08_uefa_match_score single,copy;
    CHECK(argc==5,"usage closedFull recordGetter scoreGetter outputPacket");
    f=fopen(argv[1],"rb");CHECK(f&&fread(&original,1,sizeof original,f)==sizeof original&&fgetc(f)==EOF&&fclose(f)==0,"read actual retained closed C32 Full");
    record=(native_record)load_code(argv[2]);goals=(native_goals)load_code(argv[3]);CHECK(record&&goals,"load original pure getter bodies into owned executable pages");
    setup();CHECK(!setup_bad&&qual_count==428&&lp_count==396&&ko_count==135&&number==959,"actual retained C32 season expects428qual+396LP+135KO matches");
    h=memory_hash();CHECK(fm08_uefa_read_score_archive(&source,&api,&output,sizeof output,&progress)==1
        &&progress.found==959&&progress.expected==959&&!progress.reason&&memory_hash()==h,"complete two-year native fixture traversal reads all959 without mutation");
    CHECK(!memcmp(&output,&golden,sizeof output),"output is expected deterministic oriented order with exact own dates and packed goals");
    for(i=0;i<number;++i){
        int cup=fixture_c[i],stage=fixtures[i][0x68];
        CHECK(record(fixtures[i],NULL,0)==fixtures[i]+0x88&&record(fixtures[i],NULL,1)==fixtures[i]+0x8E,"original getter independently selects exact owned score records");
        CHECK((unsigned int)(unsigned char)goals(fixtures[i],NULL,0,1,0)==(output.records[i].packed_goals&255u)
            &&(unsigned int)(unsigned char)goals(fixtures[i],NULL,1,1,0)==((output.records[i].packed_goals>>8)&255u),
            "every qualifier/LP/KO archived score matches original pinned getter, ET preferred and penalties excluded");
        CHECK(fm08_uefa_read_archived_fixture_score(fixtures[i],comps[cup],source.phase_season,stage,
            golden.records[i].home_uid,golden.records[i].away_uid,&score_api,&single)==1
            &&single.home_goals==(int)(output.records[i].packed_goals&255u),"direct fixture API succeeds without any fake MATCH_STATS");
    }
    move_fixture(qual_count,0,253);CHECK(fm08_uefa_read_score_archive(&source,&api,&output,sizeof output,&progress)==1
        &&output.records[qual_count].native_date==golden.records[qual_count].native_date,"individual postponed match keeps actual date without round-date equality");
    f=fopen(argv[4],"wbx");CHECK(f&&fwrite(&output,1,sizeof output,f)==sizeof output&&fclose(f)==0,"retain actual owned959-score packet50416");
    setup();history.count=0;CHECK(refuses(0,UEFA_ARCHIVE_MISSING_YEAR)&&progress.missing_year==2009&&!loader_calls,"missing year remains pending with exact year and no implicit file load");
    api.load_existing_year=trusted_loader;api.load_context=&api;
    CHECK(fm08_uefa_read_score_archive(&source,&api,&output,sizeof output,&progress)==1&&loader_calls==1,"explicit trusted callback can supply a retained existing missing year without automatic native loader");
    setup();history.count=0;api.load_existing_year=trusted_loader;api.load_context=&api;loader_bad=1;
    CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"loader returning wrong/stale year refuses untouched output");
    setup();calendar.manager=managers[1];managers[1][0x5CC]=1;managers[0][0x5CC]=0;*(void **)(managers[1]+0x5E0)=&history;history.count=0;
    CHECK(refuses(0,UEFA_ARCHIVE_MISSING_YEAR)&&progress.missing_year==2008,"next-year root reports missing OLD calendar year, not zero old scores");
    setup();buckets[fixture_y[0]][fixture_d[0]][fixture_c[0]].count--;
    CHECK(refuses(0,UEFA_ARCHIVE_MISSING_FIXTURE)&&progress.expected==959&&progress.found==958,"missing qualifier leg cannot silently truncate complete packet");
    setup();*(unsigned int *)fixtures[0]=0x0152CFD0;CHECK(refuses(0,UEFA_ARCHIVE_PENDING_SCORE),"current fixture cannot become a fake zero result");
    setup();fixtures[0][0x8D]=fixtures[0][0x93]=0;CHECK(refuses(0,UEFA_ARCHIVE_PENDING_SCORE),"unplayed archived score remains pending");
    setup();bucket_append(0,fixture_y[0],fixture_d[0],fixture_c[0]);CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"duplicate fixture key in calendar refuses");
    setup();fixtures[0][0x6E]=1;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"administrative result is unsupported, never fake win/zero");
    setup();fixtures[0][0x8D]=4;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"unknown native outcome refuses whole packet");
    setup();fixtures[0][0x8A]=1;fixtures[0][0x90]=0xFF;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"inconsistent ET pair refuses");
    setup();++*(short *)(fixtures[0]+0x3C);CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"stale bucket/date identity refuses");
    setup();*(int *)((byte *)*(void **)(fixtures[0]+0x1C)+0x14)=900001;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"stale actual TEAM UID refuses");
    setup();*(void **)(fixtures[0]+8)=comps[3];*(int *)(comps[3]+0x14)=1301394;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"foreign COMP with same UEFA UID refuses");
    setup();fixtures[0][0x68]=5;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"unexpected current-season oriented stage key refuses");
    setup();*(void **)(fixtures[0]+0x28)=*(void **)(fixtures[0]+0x1C);CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"self-side refuses");
    setup();source.phase.status.completed_stages[2]=31;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"missing third final cannot authorize closure collection");
    setup();source.phase.cards[2].problem=1;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"invalid completed native sporting frame cannot authorize score archive");
    setup();source.annual.completed^=1;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"incomplete qualification cannot authorize exact full-season coverage");
    setup();source.plans[0].plan[0]=0;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"corrupt LP orientation matrix refuses before scanning");
    setup();source.phase.knockout[2].winners[22]=900001;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"corrupt actual KO final chain refuses before scanning");
    setup();source.annual_flags=4;CHECK(refuses(-1,UEFA_ARCHIVE_INVALID),"initial pending qualifier frame is not a closed-season source");
    setup();source.annual_flags=7;CHECK(fm08_uefa_read_score_archive(&source,&api,&output,sizeof output,&progress)==1,"explicit active provenance7 uses same complete archive contract");
    setup();memset(&single,0xA5,sizeof single);copy=single;
    CHECK(fm08_uefa_read_archived_fixture_score((void *)1,comps[0],2008,6,1001,1002,&score_api,&single)==-1
        &&!memcmp(&single,&copy,sizeof single),"direct archive SEH refusal leaves output unchanged");
    memset(&output,0xA5,sizeof output);memcpy(&before,&output,sizeof before);
    result=fm08_uefa_read_score_archive(&source,&api,&output,sizeof output-1,&progress);
    CHECK(result==-1&&!memcmp(&output,&before,sizeof output),"short archive output capacity refuses no partial write");
    CHECK(!phase_scope_checks(),"completed phase scopes and full-year guard regression");
    printf("PASS %d score archive checks; actual C32 expectations with OWNED959 archived match objects plus144/144/108 early phase scopes; no FM\n",checks);return 0;
}
