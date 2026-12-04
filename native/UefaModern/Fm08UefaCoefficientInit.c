#include "Fm08UefaCoefficientInit.h"
#include <windows.h>
#include <float.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char byte;
typedef char coefficient_row_bytes[(sizeof(fm08_uefa_coefficient_receipt_row)==48)?1:-1];
typedef char coefficient_receipt_bytes[(sizeof(fm08_uefa_coefficient_receipt)==FM08_UEFA_COEFFICIENT_RECEIPT_BYTES)?1:-1];
typedef struct {
    fm08_uefa_coefficient_request request;
    const byte *team,*club,*nation,*block;
    fm08_uefa_coefficient_receipt_row before;
} candidate;
static volatile LONG init_busy;
static const byte byte_getter[]={0x8a,0x44,0x24,4,0x84,0xc0,0x7c,0x11,0x3a,0x41,8,0x7d,0x0c,0x8b,0x49,4,0x0f,0xbe,0xc0,0x8b,4,0x81,0xc2,4,0};
static const byte nation_getter[]={0x8b,0x81,0xdc,0,0,0,0xc3};
static int uid(const byte *p){return *(const int *)(p+0x14);}
static int finite_nonnegative(float value){return _finite((double)value)&&value>=0;}
static int read_block(const byte *block,fm08_uefa_coefficient_receipt_row *row)
{
    const int *const *data;int count,head,i;float points;
    if(!block||*(const unsigned int *)(block+4)!=0x01599454u)return 0;
    count=(signed char)block[12];head=(signed char)block[16];
    if(count<0||count>5||head<0||head>=5)return 0;
    memcpy(&points,block,4);if(!finite_nonnegative(points)||*(const int *)(block+20)<0)return 0;
    memcpy(&row->native_float_bits,block,4);row->coefficient_milli=*(const int *)(block+20);row->history_count=count;
    memset(row->recent_milli,0,sizeof row->recent_milli);data=*(const int *const *const *)(block+8);
    if(count&&!data)return 0;
    for(i=0;i<count;++i){const int *item=data[(head+count-1-i)%5];if(!item||*item<0)return 0;row->recent_milli[i]=*item;}
    return 1;
}
static int preflight(const fm08_uefa_coefficient_api *api,candidate *row)
{
    const byte *team,*club,*nation,*association_nation,*list,*getter;const byte *const *members;void *const *vtable;
    const float *history;int association,count,i;
    if(row->request.uid<=0||row->request.nation<=0
        ||(row->request.missing_at_allocation!=0&&row->request.missing_at_allocation!=1))return 0;
    team=(const byte *)api->team_lookup(api->database,0,row->request.uid);
    if(!team||uid(team)!=row->request.uid||team[0x40]!=0||*(const unsigned int *)(team+0x3C)!=0)return 0;
    club=*(const byte *const *)(team+0x38);if(!club||uid(club)<=0)return 0;
    list=club+0x64;count=(signed char)list[8];members=*(const byte *const *const *)(list+4);
    if(count<1||count>127||!members||members[0]!=team)return 0;
    vtable=*(void *const *const *)list;if(!vtable||!vtable[11]||memcmp(vtable[11],byte_getter,sizeof byte_getter))return 0;
    vtable=*(void *const *const *)club;if(!vtable||!vtable[27])return 0;
    getter=(const byte *)vtable[27];if(memcmp(getter,nation_getter,sizeof nation_getter))return 0;
    // C600B0 calls raw virtual+6C, NOT the Vaduz-special C5E980 wrapper.
    nation=*(const byte *const *)(club+0xDC);
    if(!nation||*(const unsigned int *)nation!=0x015AA73Cu||uid(nation)<=0
        ||api->nation_lookup(api->database,0,uid(nation))!=nation)return 0;
    association=uid(club)==0x5747C2?778:uid(nation);
    if(association!=row->request.nation)return 0;
    association_nation=(const byte *)api->nation_lookup(api->database,0,association);
    if(!association_nation||*(const unsigned int *)association_nation!=0x015AA73Cu||uid(association_nation)!=association)return 0;
    if(*(const unsigned int *)(nation+0x1BC)!=0x015A9FB4u)return 0;
    count=nation[0x1C4];history=*(const float *const *)(nation+0x1C0);
    if(count<5||count>32||!history)return 0;
    // D1F3C0(flag0) consumes indices0..4. Check representability before ANY
    // create, but leave conversion/x87 rounding and actual values to native.
    for(i=0;i<5;++i)if(!finite_nonnegative(history[i])||(double)history[i]*0.33*1000.0>INT_MAX-1.0)return 0;
    row->team=team;row->club=club;row->nation=nation;row->block=*(const byte *const *)(club+0x1B4);
    row->before.uid=row->request.uid;row->before.nation=association;row->before.constructor_nation=uid(nation);
    if(row->request.missing_at_allocation)row->before.flags|=UEFA_COEF_MISSING_AT_ALLOCATION;
    if(!row->block){if(!row->request.missing_at_allocation)return 0;row->before.flags|=UEFA_COEF_MISSING_BEFORE_ATTEMPT;}
    else {
        if(!read_block(row->block,&row->before))return 0;
        if(row->request.missing_at_allocation&&row->before.history_count!=5)return 0;
    }
    return 1;
}
static int initialize(const fm08_uefa_coefficient_api *api,int season,candidate *rows,int count,
    fm08_uefa_coefficient_receipt *receipt,fm08_uefa_coefficient_progress *progress)
{
    int i,j;const byte *block,*stored;
    progress->stage=UEFA_COEF_PREFLIGHT;
    if(!api->binding_valid())return 0;
    for(i=0;i<count;++i){progress->failed_uid=rows[i].request.uid;if(!preflight(api,&rows[i]))return 0;
        for(j=0;j<i;++j)if(rows[i].request.uid==rows[j].request.uid||rows[i].team==rows[j].team||rows[i].club==rows[j].club)return 0;}
    receipt->abi=1;receipt->bytes=sizeof *receipt;receipt->season=season;receipt->count=count;
    progress->stage=UEFA_COEF_CREATE;
    for(i=0;i<count;++i){progress->failed_uid=rows[i].request.uid;block=*(const byte *const *)(rows[i].club+0x1B4);
        if(block!=rows[i].block)return -1;
        if(!block){++progress->create_calls;block=(const byte *)api->coefficient_getter((void *)rows[i].club,0,1,0);
            stored=*(const byte *const *)(rows[i].club+0x1B4);
            if(stored)++progress->created_count;
            if(block&&block==stored){
                rows[i].before.flags|=UEFA_COEF_CREATED_THIS_ATTEMPT;
                {fm08_uefa_coefficient_receipt_row probe;memset(&probe,0,sizeof probe);if(!read_block(block,&probe)||probe.history_count!=5)return -1;}
            }else return -1;}
        rows[i].block=block;
    }
    // Freeze only after every selected block exists. Revalidate all identities
    // and source blocks after callbacks; never publish a partial/old receipt.
    progress->stage=UEFA_COEF_FREEZE;
    for(i=0;i<count;++i){candidate current;fm08_uefa_coefficient_receipt_row value=rows[i].before;
        progress->failed_uid=rows[i].request.uid;memset(&current,0,sizeof current);current.request=rows[i].request;
        if(!preflight(api,&current)||current.team!=rows[i].team||current.club!=rows[i].club||current.nation!=rows[i].nation
            ||current.block!=rows[i].block||!read_block(current.block,&value))return -1;
        if((value.flags&UEFA_COEF_MISSING_BEFORE_ATTEMPT)&&value.history_count!=5)return -1;
        if(!(value.flags&UEFA_COEF_MISSING_BEFORE_ATTEMPT)&&memcmp(&current.before,&rows[i].before,sizeof value))return -1;
        receipt->rows[i]=value;
    }
    progress->stage=UEFA_COEF_DONE;progress->failed_uid=0;return 1;
}
int __cdecl fm08_uefa_coefficient_init_selected(const fm08_uefa_coefficient_api *api,int season,
    const fm08_uefa_coefficient_request *selected,int count,fm08_uefa_coefficient_receipt *output,
    unsigned int capacity,fm08_uefa_coefficient_progress *progress)
{
    candidate *rows;fm08_uefa_coefficient_receipt *receipt;int i,result=0;
    if(!progress)return 0;memset(progress,0,sizeof *progress);
    if(!api||api->abi!=1||!api->database||!api->team_lookup||!api->nation_lookup||!api->coefficient_getter||!api->binding_valid
        ||!selected||!output||count<1||count>FM08_UEFA_COEFFICIENT_MAX_CLUBS||capacity<sizeof *output||season<1900||season>2200)return 0;
    if(InterlockedCompareExchange(&init_busy,1,0))return 0;
    rows=(candidate *)calloc((size_t)count,sizeof *rows);receipt=(fm08_uefa_coefficient_receipt *)calloc(1,sizeof *receipt);
    if(rows&&receipt){
        __try {for(i=0;i<count;++i)rows[i].request=selected[i];result=initialize(api,season,rows,count,receipt,progress);
            if(result==1)memcpy(output,receipt,sizeof *receipt);}
        __except(EXCEPTION_EXECUTE_HANDLER){result=progress->stage>=UEFA_COEF_CREATE?-1:0;}
    }
    free(receipt);free(rows);InterlockedExchange(&init_busy,0);return result;
}
int __cdecl fm08_uefa_coefficient_binding_valid(void)
{
    int valid=0;
    static const byte entry[]={0x64,0xa1,0,0,0,0,0x6a,0xff,0x68,0x3b,0x96,0x1b,1,0x50};
    static const byte ctor[]={0x55,0x8b,0xec,0x83,0xe4,0xf8,0x6a,0xff,0x68,0x4b,7,0x1c,1};
    static const byte call[]={0xe8,0xb3,0xf2,0x0b,0};
    static const byte ret[]={0xc2,8,0};
    static const byte forward[]={0x8b,0x44,0x24,0x1c,0x8b,0x16,0x50,0x8b,0xce,0xff,0x52,0x6c,0x50,0x8b,0xcf};
    static const byte float_getter[]={0x8a,0x44,0x24,4,0x3a,0x41,8,0x73,0x0c,0x8b,0x49,4,0x0f,0xb6,0xc0,0xd9,4,0x81,0xc2,4,0};
    __try {valid=!memcmp((const void *)0x00C600B0,entry,sizeof entry)&&!memcmp((const void *)0x00D1F3C0,ctor,sizeof ctor)
        &&!memcmp((const void *)0x00C60108,call,sizeof call)&&!memcmp((const void *)0x00C60144,ret,sizeof ret)
        &&!memcmp((const void *)0x00C600F9,forward,sizeof forward)
        &&!memcmp(*(const void *const *)0x015A9FE0,float_getter,sizeof float_getter)
        &&*(const double *)0x01303BC0==0.33&&*(const float *)0x01598E00==1000.0f
        &&*(const double *)0x01510C80==0.001&&*(const unsigned int *)0x01599480==0x00C69760u;}
    __except(EXCEPTION_EXECUTE_HANDLER){valid=0;}
    return valid;
}
