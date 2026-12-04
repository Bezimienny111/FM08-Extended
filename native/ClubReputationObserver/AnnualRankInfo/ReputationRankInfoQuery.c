#include "ReputationRankInfoQuery.h"
#include <windows.h>
#include <string.h>

typedef unsigned char byte;
typedef char require_x86[sizeof(void *)==4?1:-1];
static int selected(int uid){return uid==1301394||uid==1301396||uid==99000001;}
static int valid(const fm08_reputation_rankinfo_query_api *a,const byte *comp,
    const fm08_reputation_rankinfo_lease *s,int uid,int year)
{
    static const short fixed[7]={1,1,2,4,8,8,12};const byte *current=s->current;int i,current_year;
    if(!s->lease||!s->epoch||!s->token||!current||s->competition_uid!=uid||s->season!=year
        ||year<1900||year>2200||memcmp(s->counts,fixed,sizeof fixed))return 0;
    for(i=7;i<11;++i)if(s->counts[i]<0||s->counts[i]>128)return 0;
    if(*(const void *const *)comp!=a->competition_vtable
        ||*(const void *const *)current!=a->competition_vtable
        ||*(const int *)(current+0x14)!=uid||*(const int *)(comp+0x14)!=uid
        ||*(const unsigned short *)(comp+0xD8)!=year)return 0;
    current_year=*(const unsigned short *)(current+0xD8);
    if(current_year<1900||current_year>2200)return 0;
    if(comp!=current&&(comp!=s->archive||year>=current_year))return 0;
    return comp[0xE9]==(uid==1301394?21:22)
        &&current[0xE9]==(uid==1301394?21:22)&&a->check(a->context,s)==1;
}
int __cdecl fm08_reputation_rankinfo_query(const fm08_reputation_rankinfo_query_api *a,
    const void *receiver,int index,void *output,signed char *maximum)
{
    const byte *comp=receiver;fm08_reputation_rankinfo_lease scope={0};
    byte row[16];signed char max=-1;unsigned char result;DWORD previous=GetLastError(),native_error=previous;
    int called=0,completed=0;
    int uid,year,mode,decision=-1,row_index=(signed char)(byte)index;
    if(!a||a->abi!=2||!a->competition_vtable||!a->acquire||!a->check||!a->release||!a->original||!comp)return -1;
    /* D73AE0 and its BYTE array both use a signed low byte. Native callers
     * leave the upper 24 bits uninitialized; forward the raw argument intact.
     * A cached max-only request ignores the index altogether. */
    if((!output&&!maximum)||(output&&(row_index<0||row_index>=11)))return 0;
    __try{
        mode=a->acquire(a->context,comp,&scope);
        uid=scope.competition_uid;year=scope.season;
        if(mode==0)decision=scope.lease?-1:0;
        else if(mode==1&&selected(uid)&&valid(a,comp,&scope,uid,year)){
            memset(row,0xA7,sizeof row);
            /* Keep exactly the caller's nullable argument pattern; D73AE0
             * returns success in AL, not a fully initialized EAX boolean. */
            SetLastError(previous);called=1;
            result=a->original(comp,NULL,index,output?row:NULL,maximum?&max:NULL);native_error=GetLastError();completed=1;
            if(result&&(!maximum||max==11)&&valid(a,comp,&scope,uid,year)){
                if(output)memcpy(row,&scope.counts[row_index],sizeof(short));
                if(output)memcpy(output,row,sizeof row);
                if(maximum)*maximum=max;
                decision=1;
            }
        }
    }__finally{
        DWORD error=called?(completed?native_error:GetLastError()):previous;
        if(scope.lease)a->release(a->context,scope.lease);
        SetLastError(error);
    }
    return decision;
}
