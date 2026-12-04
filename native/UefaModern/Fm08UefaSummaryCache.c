#include "Fm08UefaSummaryCache.h"
#include <string.h>
fm08_uefa_summary_publication_state fm08_uefa_summary_publication={1,sizeof(fm08_uefa_summary_publication_state)};
static SRWLOCK lock=SRWLOCK_INIT;
/* Fixed lifetime buffers cap memory at16MiB, independent of UI opens/years.
 * Cached bytes are immutable while queried under lock; no game calls in lock. */
static unsigned char owned[FM08_UEFA_SUMMARY_MAX_BYTES];
static fm08_uefa_summary_view view;
static fm08_uefa_rules_view rules;
static unsigned int cached_generation,cached_epoch,cached_token,cached_language;
static int same(unsigned int generation,unsigned int epoch,unsigned int token)
{
    const fm08_uefa_summary_publication_state *s=&fm08_uefa_summary_publication;
    MemoryBarrier();return generation&&!(generation&1)&&s->abi==1&&s->bytes==sizeof *s
        &&(unsigned int)s->generation==generation&&s->epoch==epoch&&s->token==token
        &&s->payload_bytes>=32&&s->payload_bytes<=FM08_UEFA_SUMMARY_MAX_BYTES&&s->polish<=1&&!s->reserved;
}
int __cdecl fm08_uefa_summary_cache_check(const fm08_uefa_summary_prepared *p)
{return p&&same(p->generation,p->epoch,p->token);}
int __cdecl fm08_uefa_summary_cache_generation_check(unsigned int epoch,unsigned int token,unsigned int serial)
{return same(serial,epoch,token);}
static int refresh(unsigned int serial,unsigned int epoch,unsigned int token)
{
    unsigned int bytes,i;const unsigned int *bundle=(const unsigned int *)owned;
    if(!same(serial,epoch,token))return 0;
    if(cached_generation==serial&&cached_epoch==epoch&&cached_token==token)return 1;
    cached_generation=0;memset(&view,0,sizeof view);memset(&rules,0,sizeof rules);
    bytes=fm08_uefa_summary_publication.payload_bytes;
    if(bytes<32||bytes>sizeof owned)return 0;
    memcpy(owned,fm08_uefa_summary_publication.payload,bytes);MemoryBarrier();
    if(!same(serial,epoch,token)||bytes!=fm08_uefa_summary_publication.payload_bytes)return 0;
    if(bundle[0]==FM08_UEFA_DISPLAY_BUNDLE_MAGIC){
        if(bundle[1]!=2||bundle[2]!=bytes||bundle[3]<32||bundle[4]<32||bundle[5]||bundle[6]||bundle[7]
            ||32u+(unsigned __int64)bundle[3]+bundle[4]!=bytes
            ||!fm08_uefa_summary_open(owned+32,bundle[3],&view)
            ||!fm08_uefa_rules_open(owned+32+bundle[3],bundle[4],&rules)
            ||rules.header->seasons!=view.header->seasons||rules.header->countries!=view.header->countries)return 0;
        for(i=0;i<rules.header->countries;++i)
            if(rules.rows[i].season!=view.countries[i].season||rules.rows[i].nation!=view.countries[i].nation)return 0;
    }else if(!fm08_uefa_summary_open(owned,bytes,&view))return 0;
    cached_epoch=epoch;cached_token=token;cached_language=fm08_uefa_summary_publication.polish;cached_generation=serial;
    return same(serial,epoch,token);
}
int __cdecl fm08_uefa_summary_cache_prepare(int season,int nation,unsigned int epoch,unsigned int token,fm08_uefa_summary_prepared *out)
{
    fm08_uefa_summary_prepared p={0};const fm08_uefa_summary_entry *e;const fm08_uefa_summary_notice *n;
    unsigned int serial=(unsigned int)fm08_uefa_summary_publication.generation;int result=-1,count;
    if(!out||!epoch||!token||!same(serial,epoch,token))return -1;
    AcquireSRWLockExclusive(&lock);
    __try{
        if(!refresh(serial,epoch,token))__leave;
        if(!same(serial,epoch,token))__leave;
        if(season<view.seasons[0]){result=0;__leave;}
        /* Outside the53 frozen UEFA associations leaves the native panel alone. */
        if(!fm08_uefa_summary_country_at(&view,view.seasons[0],nation,&p.country)){result=0;__leave;}
        if(!fm08_uefa_summary_country_at(&view,season,nation,&p.country))__leave;
        count=fm08_uefa_summary_entries_at(&view,season,nation,&e);
        if(count<0||count>FM08_UEFA_SUMMARY_ENTRIES)__leave;
        p.entry_count=count;if(count)memcpy(p.entries,e,count*sizeof *e);
        count=fm08_uefa_summary_notices_at(&view,season,nation,&n);
        if(count<0||count>FM08_UEFA_SUMMARY_NOTICES)__leave;
        p.notice_count=count;if(count)memcpy(p.notices,n,count*sizeof *n);
        p.polish=cached_language;p.epoch=epoch;p.token=token;p.generation=serial;
        if(!same(serial,epoch,token))__leave;
        *out=p;result=1;
    }__finally{ReleaseSRWLockExclusive(&lock);}
    return result;
}
int __cdecl fm08_uefa_rules_cache_prepare(int season,int nation,unsigned int epoch,unsigned int token,fm08_uefa_rules_prepared *out)
{
    fm08_uefa_rules_prepared p={0};unsigned int serial=(unsigned int)fm08_uefa_summary_publication.generation;int result=-1;
    if(!out||!epoch||!token||!same(serial,epoch,token))return -1;
    AcquireSRWLockExclusive(&lock);
    __try{
        if(!refresh(serial,epoch,token))__leave;
        if(!rules.header){result=0;__leave;} /* old display channel has no new Rules */
        if(!fm08_uefa_rules_find(&rules,season,nation,&p.row))__leave;
        p.epoch=epoch;p.token=token;p.generation=serial;p.polish=cached_language;
        if(!same(serial,epoch,token))__leave;*out=p;result=1;
    }__finally{ReleaseSRWLockExclusive(&lock);}
    return result;
}
