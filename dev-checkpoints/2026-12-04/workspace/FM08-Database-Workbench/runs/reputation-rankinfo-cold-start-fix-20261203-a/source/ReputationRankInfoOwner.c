#include "ReputationRankInfoOwner.h"
#include "ReputationRankInfoCounts.h"
#include <windows.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef struct {int season;short counts[3][11];} count_year;
typedef struct {
    unsigned __int64 cookie,publication;unsigned int thread,year,cup;
} lease_entry;
struct fm08_reputation_rankinfo_owner {
    SRWLOCK lock;
    unsigned int phase,epoch,token,pending_epoch,pending_annual,pending_thread,highest_epoch,years,live;
    unsigned __int64 publication;
    count_year book[FM08_REP_RANK_YEARS];
    lease_entry leases[FM08_REP_RANK_LEASES];
};
/* Unique across all owner instances and generations,including reused storage. */
__declspec(align(8)) static volatile LONGLONG lease_serial;
static unsigned __int64 next_cookie(unsigned slot)
{
    LONGLONG old;
    do{old=InterlockedCompareExchange64(&lease_serial,0,0);
        if(old<0||(unsigned __int64)old>=(ULLONG_MAX>>9))return 0;
    }while(InterlockedCompareExchange64(&lease_serial,old+1,old)!=old);
    return ((unsigned __int64)(old+1)<<9)|(slot+1);
}
static int cup_of(int uid)
{return uid==1301394?0:uid==1301396?1:uid==99000001?2:-1;}
static int close_status(const fm08_reputation_rankinfo_owner *o)
{
    unsigned i,thread=GetCurrentThreadId();
    for(i=0;i<FM08_REP_RANK_LEASES;++i)if(o->leases[i].cookie&&o->leases[i].thread==thread)return FM08_REP_RANK_REENTRANT;
    return o->live?FM08_REP_RANK_DRAINING:FM08_REP_RANK_READY;
}
fm08_reputation_rankinfo_owner *__cdecl fm08_reputation_rankinfo_owner_create(void)
{
    fm08_reputation_rankinfo_owner *o=calloc(1,sizeof *o);
    if(o)InitializeSRWLock(&o->lock);return o;
}
int __cdecl fm08_reputation_rankinfo_owner_destroy(fm08_reputation_rankinfo_owner *o)
{
    int ok;if(!o)return -1;AcquireSRWLockExclusive(&o->lock);
    ok=o->phase!=1&&o->phase!=4&&!o->live;ReleaseSRWLockExclusive(&o->lock);
    if(!ok)return -1;free(o);return 1;
}
int __cdecl fm08_reputation_rankinfo_owner_begin_world(fm08_reputation_rankinfo_owner *o,unsigned int epoch)
{
    int result=-1;if(!o||!epoch)return -1;AcquireSRWLockExclusive(&o->lock);
    if(o->phase==4||o->phase==5||(o->phase==2&&(o->pending_thread!=GetCurrentThreadId()||o->pending_annual==2)))goto done;
    if(epoch<o->highest_epoch||(epoch==o->highest_epoch&&!(o->phase==2&&!o->pending_annual&&o->pending_epoch==epoch)))goto done;
    o->highest_epoch=epoch;o->pending_epoch=epoch;o->pending_annual=0;o->pending_thread=GetCurrentThreadId();o->phase=2;
    result=close_status(o);
done:ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_begin_annual(fm08_reputation_rankinfo_owner *o,unsigned int epoch,unsigned int token)
{
    int result=-1;if(!o||!epoch||!token)return -1;AcquireSRWLockExclusive(&o->lock);
    if(epoch!=o->epoch||token!=o->token||!(o->phase==1||(o->phase==2&&o->pending_annual==1&&o->pending_epoch==epoch
        &&o->pending_thread==GetCurrentThreadId())))goto done;
    o->phase=2;o->pending_epoch=epoch;o->pending_annual=1;o->pending_thread=GetCurrentThreadId();result=close_status(o);
done:ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_finish_classic(fm08_reputation_rankinfo_owner *o,unsigned int epoch)
{
    int result=-1;if(!o||!epoch)return -1;AcquireSRWLockExclusive(&o->lock);
    if(o->phase==2&&!o->pending_annual&&o->pending_epoch==epoch&&!o->live&&o->pending_thread==GetCurrentThreadId()){
        o->epoch=epoch;o->token=o->years=o->pending_epoch=o->pending_annual=o->pending_thread=0;o->phase=3;result=1;
    }
    ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_resume_annual(fm08_reputation_rankinfo_owner *o,unsigned int epoch,unsigned int token)
{
    int result=-1;if(!o||!epoch||!token)return -1;AcquireSRWLockExclusive(&o->lock);
    if(o->phase==2&&o->pending_annual==1&&o->pending_epoch==epoch&&o->epoch==epoch&&o->token==token&&!o->live
        &&o->pending_thread==GetCurrentThreadId()){
        o->pending_epoch=o->pending_annual=o->pending_thread=0;o->phase=1;result=1;
    }
    ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_begin_archive(fm08_reputation_rankinfo_owner *o,unsigned int epoch,unsigned int token)
{
    int result=-1;if(!o||!epoch||!token)return -1;AcquireSRWLockExclusive(&o->lock);
    if(epoch!=o->epoch||token!=o->token||!(o->phase==1||(o->phase==2&&o->pending_annual==2&&o->pending_epoch==epoch
        &&o->pending_thread==GetCurrentThreadId())))goto done;
    o->phase=2;o->pending_epoch=epoch;o->pending_annual=2;o->pending_thread=GetCurrentThreadId();result=close_status(o);
done:ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_finish_archive(fm08_reputation_rankinfo_owner *o,unsigned int epoch,unsigned int token)
{
    int result=-1;if(!o||!epoch||!token)return -1;AcquireSRWLockExclusive(&o->lock);
    if((o->phase==2||o->phase==4)&&o->pending_annual==2&&o->pending_epoch==epoch&&o->epoch==epoch&&o->token==token&&!o->live
        &&o->pending_thread==GetCurrentThreadId()){
        o->pending_epoch=o->pending_annual=o->pending_thread=0;o->phase=1;result=1;
    }
    ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_start_archive(fm08_reputation_rankinfo_owner *o,unsigned int epoch,unsigned int token)
{
    int result=-1;if(!o||!epoch||!token)return -1;AcquireSRWLockExclusive(&o->lock);
    if(o->phase==2&&o->pending_annual==2&&o->pending_epoch==epoch&&o->epoch==epoch&&o->token==token&&!o->live
        &&o->pending_thread==GetCurrentThreadId()){o->phase=4;result=1;}
    ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_retire_archive(fm08_reputation_rankinfo_owner *o,unsigned int epoch,unsigned int token)
{
    int result=-1;if(!o||!epoch||!token)return -1;AcquireSRWLockExclusive(&o->lock);
    if(o->phase==4&&o->pending_annual==2&&o->pending_epoch==epoch&&o->epoch==epoch&&o->token==token&&!o->live
        &&o->pending_thread==GetCurrentThreadId()){
        o->token=o->years=o->pending_epoch=o->pending_annual=o->pending_thread=0;o->phase=3;result=1;
    }
    ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_mutation_ready(fm08_reputation_rankinfo_owner *o,unsigned int epoch,unsigned int token,unsigned int kind)
{
    int result=-1;if(!o||!epoch||kind>1)return -1;AcquireSRWLockShared(&o->lock);
    if(o->phase==2&&o->pending_annual==kind&&o->pending_epoch==epoch&&!o->live&&o->pending_thread==GetCurrentThreadId()
        &&(!kind||(token&&token==o->token)))result=1;
    ReleaseSRWLockShared(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_abort_archive(fm08_reputation_rankinfo_owner *o,unsigned int epoch,unsigned int token)
{
    int result=-1;if(!o||!epoch||!token)return -1;AcquireSRWLockExclusive(&o->lock);
    if(o->phase==4&&o->pending_annual==2&&o->pending_epoch==epoch&&o->epoch==epoch&&o->token==token
        &&o->pending_thread==GetCurrentThreadId()){o->phase=5;result=1;}
    ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_publish(fm08_reputation_rankinfo_owner *o,unsigned int epoch,unsigned int token,
    const fm08_uefa_qualifying_state *graphs,unsigned int bytes,unsigned int count)
{
    count_year *candidate;unsigned i;int result=-1;
    if(!o||!epoch||!token||!graphs||!count||count>FM08_REP_RANK_YEARS||bytes!=count*sizeof *graphs)return -1;
    candidate=calloc(count,sizeof *candidate);if(!candidate)return -1;
    /* No owner/runtime lock or original native callback during validation. */
    for(i=0;i<count;++i){
        candidate[i].season=graphs[i].season;
        if((i&&candidate[i-1].season>=candidate[i].season)
            ||!fm08_reputation_rankinfo_counts(&graphs[i],sizeof graphs[i],candidate[i].counts))goto cleanup;
    }
    AcquireSRWLockExclusive(&o->lock);
    if(o->phase!=2||o->pending_annual>1||o->pending_epoch!=epoch||o->live||o->publication==ULLONG_MAX
        ||o->pending_thread!=GetCurrentThreadId())goto done;
    if(o->pending_annual){
        if(epoch!=o->epoch||token!=o->token||count<o->years||count>o->years+1
            ||memcmp(candidate,o->book,o->years*sizeof *candidate)
            ||(count>o->years&&candidate[count-1].season!=o->book[o->years-1].season+1))goto done;
    }
    memcpy(o->book,candidate,count*sizeof *candidate);o->years=count;o->epoch=epoch;o->token=token;
    ++o->publication;o->pending_epoch=o->pending_annual=o->pending_thread=0;o->phase=1;result=1;
done:ReleaseSRWLockExclusive(&o->lock);
cleanup:free(candidate);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_acquire(fm08_reputation_rankinfo_owner *o,int uid,int year,fm08_reputation_rankinfo_lease *out)
{
    fm08_reputation_rankinfo_lease value={0};lease_entry *l;unsigned lo=0,hi,mid,slot;int cup=cup_of(uid),result=-1;
    if(!o||!out||cup<0||year<1900||year>2200)return -1;AcquireSRWLockExclusive(&o->lock);
    if(o->phase!=1||!o->epoch||!o->token)goto done;
    hi=o->years;while(lo<hi){mid=lo+(hi-lo)/2;if(o->book[mid].season<year)lo=mid+1;else hi=mid;}
    if(lo==o->years||o->book[lo].season!=year)goto done;
    for(slot=0;slot<FM08_REP_RANK_LEASES&&o->leases[slot].cookie;++slot){}
    if(slot==FM08_REP_RANK_LEASES)goto done;
    l=&o->leases[slot];l->cookie=next_cookie(slot);if(!l->cookie)goto done;l->publication=o->publication;
    l->thread=GetCurrentThreadId();l->year=lo;l->cup=(unsigned)cup;++o->live;
    value.epoch=o->epoch;value.token=o->token;value.lease=l->cookie;value.competition_uid=uid;value.season=year;
    memcpy(value.counts,o->book[lo].counts[cup],sizeof value.counts);*out=value;result=1;
done:ReleaseSRWLockExclusive(&o->lock);return result;
}
static lease_entry *find(fm08_reputation_rankinfo_owner *o,unsigned __int64 cookie)
{
    unsigned slot=(unsigned)(cookie&511u);
    if(!cookie||!slot||slot>FM08_REP_RANK_LEASES)return NULL;
    return o->leases[slot-1].cookie==cookie&&o->leases[slot-1].thread==GetCurrentThreadId()?&o->leases[slot-1]:NULL;
}
static int enter_read(fm08_reputation_rankinfo_owner *o,fm08_reputation_rankinfo_lease *out,int writer)
{
    fm08_reputation_rankinfo_lease value={0};lease_entry *l;unsigned slot;int result=-1;
    if(!o||!out)return -1;AcquireSRWLockExclusive(&o->lock);
    if(!o->epoch||!o->token||(writer?!(o->phase==4&&o->pending_annual==2&&o->pending_thread==GetCurrentThreadId()):o->phase!=1))goto done;
    for(slot=0;slot<FM08_REP_RANK_LEASES&&o->leases[slot].cookie;++slot){}
    if(slot==FM08_REP_RANK_LEASES)goto done;
    l=&o->leases[slot];l->cookie=next_cookie(slot);if(!l->cookie)goto done;
    l->publication=o->publication;l->thread=GetCurrentThreadId();l->year=l->cup=UINT_MAX;++o->live;
    value.epoch=o->epoch;value.token=o->token;value.lease=l->cookie;*out=value;result=1;
done:ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_enter(fm08_reputation_rankinfo_owner *o,fm08_reputation_rankinfo_lease *out)
{return enter_read(o,out,0);}
int __cdecl fm08_reputation_rankinfo_owner_enter_writer(fm08_reputation_rankinfo_owner *o,fm08_reputation_rankinfo_lease *out)
{return enter_read(o,out,1);}
static int enter_unpublished(fm08_reputation_rankinfo_owner *o,fm08_reputation_rankinfo_lease *out,int fresh)
{
    fm08_reputation_rankinfo_lease s={0};lease_entry *l;unsigned slot;int result=-1;
    if(!o||!out)return -1;AcquireSRWLockExclusive(&o->lock);
    if(fresh&&(o->phase||o->epoch||o->token||o->pending_epoch||o->pending_annual||o->pending_thread
        ||o->highest_epoch||o->years||o->publication))goto done;
    if(o->phase==1||o->phase==2||o->phase==4){result=0;goto done;}
    if((o->phase!=0&&o->phase!=3)||o->years||o->token)goto done;
    for(slot=0;slot<FM08_REP_RANK_LEASES&&o->leases[slot].cookie;++slot){}
    if(slot==FM08_REP_RANK_LEASES)goto done;
    l=&o->leases[slot];l->cookie=next_cookie(slot);if(!l->cookie)goto done;
    l->publication=o->publication;l->thread=GetCurrentThreadId();l->year=UINT_MAX;l->cup=UINT_MAX-1;++o->live;
    s.epoch=o->epoch;s.lease=l->cookie;*out=s;result=1;
done:ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_enter_unpublished(fm08_reputation_rankinfo_owner *o,fm08_reputation_rankinfo_lease *out)
{return enter_unpublished(o,out,0);}
int __cdecl fm08_reputation_rankinfo_owner_enter_fresh(fm08_reputation_rankinfo_owner *o,fm08_reputation_rankinfo_lease *out)
{return enter_unpublished(o,out,1);}
int __cdecl fm08_reputation_rankinfo_owner_check_unpublished(fm08_reputation_rankinfo_owner *o,const fm08_reputation_rankinfo_lease *s)
{
    lease_entry *l;int result=-1;if(!o||!s)return -1;AcquireSRWLockShared(&o->lock);l=find(o,s->lease);
    if(l&&(o->phase==0||o->phase==3||(o->phase==2&&!o->pending_annual))&&!o->years&&!o->token&&!s->token
        &&s->epoch==o->epoch&&l->publication==o->publication&&l->year==UINT_MAX&&l->cup==UINT_MAX-1)result=1;
    ReleaseSRWLockShared(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_check_read(fm08_reputation_rankinfo_owner *o,const fm08_reputation_rankinfo_lease *s)
{
    lease_entry *l;int result=-1;if(!o||!s)return -1;AcquireSRWLockShared(&o->lock);l=find(o,s->lease);
    if(l&&o->epoch&&o->token&&(o->phase==1||o->phase==2||o->phase==4)&&l->publication==o->publication&&s->epoch==o->epoch&&s->token==o->token)result=1;
    ReleaseSRWLockShared(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_select(fm08_reputation_rankinfo_owner *o,int uid,int year,fm08_reputation_rankinfo_lease *s)
{
    lease_entry *l;unsigned lo=0,hi,mid;int cup=cup_of(uid),result=-1;
    if(!o||!s||cup<0||year<1900||year>2200)return -1;AcquireSRWLockExclusive(&o->lock);l=find(o,s->lease);
    if(!l||(o->phase!=1&&o->phase!=2&&o->phase!=4)||l->publication!=o->publication||s->epoch!=o->epoch||s->token!=o->token
        ||l->year!=UINT_MAX||l->cup!=UINT_MAX)goto done;
    hi=o->years;while(lo<hi){mid=lo+(hi-lo)/2;if(o->book[mid].season<year)lo=mid+1;else hi=mid;}
    if(lo==o->years||o->book[lo].season!=year)goto done;
    l->year=lo;l->cup=(unsigned)cup;s->competition_uid=uid;s->season=year;
    memcpy(s->counts,o->book[lo].counts[cup],sizeof s->counts);result=1;
done:ReleaseSRWLockExclusive(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_check(fm08_reputation_rankinfo_owner *o,const fm08_reputation_rankinfo_lease *scope)
{
    lease_entry *l;int result=-1,cup;if(!o||!scope)return -1;cup=cup_of(scope->competition_uid);
    AcquireSRWLockShared(&o->lock);l=find(o,scope->lease);
    if(l&&(o->phase==1||o->phase==2||o->phase==4)&&scope->epoch==o->epoch&&scope->token==o->token
        &&l->publication==o->publication&&cup==(int)l->cup&&l->year<o->years&&scope->season==o->book[l->year].season
        &&!memcmp(scope->counts,o->book[l->year].counts[l->cup],sizeof scope->counts))result=1;
    ReleaseSRWLockShared(&o->lock);return result;
}
int __cdecl fm08_reputation_rankinfo_owner_release(fm08_reputation_rankinfo_owner *o,unsigned __int64 cookie)
{
    lease_entry *l;int result=-1;if(!o)return -1;AcquireSRWLockExclusive(&o->lock);l=find(o,cookie);
    if(l&&o->live){memset(l,0,sizeof *l);--o->live;result=1;}
    ReleaseSRWLockExclusive(&o->lock);return result;
}
