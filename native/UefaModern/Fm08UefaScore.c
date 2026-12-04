#include "Fm08UefaScore.h"
#include <windows.h>
#include <string.h>
typedef unsigned char byte;
typedef char score_value_size[(sizeof(fm08_uefa_match_score)==56)?1:-1];
static int leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
static int winner_code(int c){return c==1||c==2||c==3||c==7;}
static int read_fixture(const byte *fixture,const byte *comp,int season,int stage,int hu,int au,
    const fm08_uefa_score_api *api,fm08_uefa_match_score *out)
{
    const byte *home,*away,*round,*native_stage;
    const void *const *stages;
    unsigned int vt;
    fm08_uefa_match_score value;
    int uid,day,year,h,a,he,ae,hr,ar;
    if(!fixture||!comp||season<1900||season>2200||stage<0||stage>126||hu<=0||au<=0||hu==au)return -1;
    uid=*(const int *)(comp+0x14);
    if((uid!=1301394&&uid!=1301396&&uid!=99000001)||*(const unsigned int *)comp!=0x015F6D4Cu
        ||comp[0xE9]!=(uid==1301394?21:22)||*(const unsigned short *)(comp+0xD8)!=season
        ||api->competition_lookup(api->database,0,uid)!=comp)return -1;
    stages=*(const void *const *const *)(comp+0xD0);
    if(!stages||stage>=comp[0xD4]||!(native_stage=stages[stage])||native_stage[0x18]!=stage
        ||*(const void *const *)(native_stage+0x30)!=comp
        ||*(const unsigned int *)native_stage!=(stage==0?0x015FF21Cu:0x015F6914u))return -1;
    if(*(const void *const *)(fixture+8)!=comp||fixture[0x68]!=stage
        ||*(const unsigned short *)(fixture+0x4C)!=season)return -1;
    vt=*(const unsigned int *)fixture;
    if(vt!=0x0152CC74u&&vt!=0x0152CFD0u)return -1;
    home=*(const byte *const *)(fixture+0x1C);away=*(const byte *const *)(fixture+0x28);
    if(!home||!away||home==away||*(const int *)(home+0x14)!=hu||*(const int *)(away+0x14)!=au
        ||api->team_lookup(api->database,0,hu)!=home||api->team_lookup(api->database,0,au)!=away)return -1;
    if(*(const unsigned int *)(fixture+0x38)!=0x0121A5BCu)return -1;
    day=*(const short *)(fixture+0x3C);year=*(const unsigned short *)(fixture+0x3E);
    if((year!=season&&year!=season+1)||day<0||day>=365+leap(year)
        ||(year==season&&day<181+leap(year))||(year==season+1&&day>=181+leap(year)))return -1;
    // Slot+10 is current433B70=false / archivedEF3730=true. Current has no
    // result records (slot+C788F70=NULL), even if its base score bytes are0.
    if(vt==0x0152CFD0u)return 0;
    hr=fixture[0x8D];ar=fixture[0x93];
    if(hr==0&&ar==0)return 0; // AFC500 initializes BOTH outcomes to pending0.
    if(!((hr==9&&ar==9)||(winner_code(hr)&&ar==10)||(hr==10&&winner_code(ar))))return -1;
    // E09870 can rewrite base goals for administrative results. They need a
    // separate policy; do not turn them into an ordinary played match here.
    if(fixture[0x6E]&3u)return -1;
    h=(signed char)fixture[0x88];a=(signed char)fixture[0x8E];
    he=(signed char)fixture[0x8A];ae=(signed char)fixture[0x90];
    if(h<0||a<0||he < -1||ae < -1||(he==-1)!=(ae==-1))return -1;
    if(he>=0){if(he<h||ae<a)return -1;h=he;a=ae;}
    memset(&value,0,sizeof value);value.abi=1;value.bytes=sizeof value;
    value.competition_uid=uid;value.season=season;value.stage=stage;
    value.home_uid=hu;value.away_uid=au;value.home_goals=h;value.away_goals=a;
    value.native_date=((unsigned int)year<<16)|(unsigned int)day;
    value.home_result=hr;value.away_result=ar;
    round=*(const byte *const *)(fixture+0x5C);
    if(round){value.round_name_uid=*(const int *)(round+0x14);if(value.round_name_uid<=0)return -1;value.round_name_known=1;}
    memcpy(out,&value,sizeof value);return 1;
}
int __cdecl fm08_uefa_read_match_score(const void *stats,const void *comp,int season,int stage,int hu,int au,
    const fm08_uefa_score_api *api,fm08_uefa_match_score *output)
{
    int result;
    if(!api||api->abi!=1||!api->database||!api->team_lookup||!api->competition_lookup||!output)return -1;
    __try {
        const byte *input=stats;
        if(!input||(*(const unsigned int *)input!=0x01238B84u&&*(const unsigned int *)input!=0x01586E5Cu))result=-1;
        else result=read_fixture(*(const byte *const *)(input+8),comp,season,stage,hu,au,api,output);
    }
    __except(EXCEPTION_EXECUTE_HANDLER){result=-1;}
    return result;
}
int __cdecl fm08_uefa_read_archived_fixture_score(const void *fixture,const void *comp,int season,int stage,int hu,int au,
    const fm08_uefa_score_api *api,fm08_uefa_match_score *output)
{
    int result;
    if(!api||api->abi!=1||!api->database||!api->team_lookup||!api->competition_lookup||!output)return -1;
    __try {result=read_fixture(fixture,comp,season,stage,hu,au,api,output);}
    __except(EXCEPTION_EXECUTE_HANDLER){result=-1;}
    return result;
}
