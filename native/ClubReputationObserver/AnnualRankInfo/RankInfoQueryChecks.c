#include "ReputationRankInfoQuery.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "RankInfoCacheFixture.h"
#include "HistoricalCountsFixture.h"

static unsigned checks,failures,gets,acquires,grants,releases,originals,active;
static unsigned char hosts[2][0x208],rows[2][11][16];
static UINT_PTR host_vtable[1],list_vtable[12];
static unsigned epoch=4,token=17;static unsigned __int64 serial;
static int cup,mode=1,bad,check_calls;
typedef unsigned char (__fastcall *query_fn)(const void *,void *,int,void *,signed char *);
typedef void (__fastcall *writer_fn)(void *,void *,unsigned,unsigned,unsigned,unsigned,unsigned);
static query_fn query;static writer_fn writer;
static void check(int v){++checks;if(!v)++failures;}
static void *__fastcall get_row(void *self,void *unused,unsigned index)
{
    (void)unused;++gets;index=(unsigned)(signed char)(unsigned char)index;
    if(index>=11)return NULL;
    if(self==hosts[0]+0x1F4)return rows[0][index];
    if(self==hosts[1]+0x1F4)return rows[1][index];
    check(0);return NULL;
}
static void *code(const unsigned char *raw,unsigned bytes,const unsigned char *tail,unsigned tail_bytes)
{
    unsigned char *p;DWORD previous;
    p=VirtualAlloc(NULL,bytes+tail_bytes,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if(!p)exit(3);memcpy(p,raw,bytes);memcpy(p+bytes,tail,tail_bytes);
    check(VirtualProtect(p,bytes+tail_bytes,PAGE_EXECUTE_READ,&previous)!=0);
    check(FlushInstructionCache(GetCurrentProcess(),p,bytes+tail_bytes)!=0);return p;
}
static int uid(void){static const int uids[3]={1301394,1301396,99000001};return uids[cup];}
static void reset(void)
{
    unsigned y,l;check(!active);mode=1;bad=0;check_calls=0;epoch=4;token=17;
    memset(hosts,0,sizeof hosts);memset(list_vtable,0,sizeof list_vtable);list_vtable[0x2C/4]=(UINT_PTR)get_row;
    for(y=0;y<2;++y){
        *(const void **)hosts[y]=host_vtable;*(int *)(hosts[y]+0x14)=uid();
        *(unsigned short *)(hosts[y]+0xD8)=(unsigned short)(2007+y);hosts[y][0xE9]=(unsigned char)(cup==0?21:22);
        *(const void **)(hosts[y]+0x1F4)=list_vtable;hosts[y][0x1FC]=11;hosts[y][0x204]=11;
        for(l=0;l<11;++l){memset(rows[y][l],0xA7,16);
            /* Both native caches deliberately retain the 2007 XML counts. */
            writer(rows[y][l],NULL,(unsigned)historical_counts[0][cup][l],0x12340000+l,l?2:1,0,0xABC00000+l);}
    }
}
static int __cdecl acquire(void *context,const void *receiver,fm08_reputation_rankinfo_lease *s)
{
    int requested_uid=*(const int *)((const unsigned char *)receiver+0x14);
    int year=*(const unsigned short *)((const unsigned char *)receiver+0xD8);
    (void)context;++acquires;if(requested_uid!=1301394&&requested_uid!=1301396&&requested_uid!=99000001)return 0;
    if(mode==0||mode==-1)return mode;
    check(!active);active=1;++grants;s->lease=++serial;s->epoch=epoch;s->token=token;s->current=hosts[1];s->archive=hosts[0];
    s->competition_uid=requested_uid;s->season=year;
    if(year<2007||year>2008)return -1;
    memcpy(s->counts,historical_counts[year-2007][cup],sizeof s->counts);
    switch(bad){
        case 1:s->epoch=0;break;case 2:s->token=0;break;case 3:s->competition_uid++;break;
        case 4:s->season++;break;case 5:s->current=NULL;break;case 6:*(void **)hosts[1]=NULL;break;
        case 7:s->archive=NULL;break;case 8:s->counts[0]=2;break;
        case 9:s->counts[7]=-1;break;case 10:s->counts[10]=129;break;
        case 11:RaiseException(0xE1234567,0,0,NULL);break;
        case 18:return -1;
        case 19:return 0;
        case 20:hosts[0][0xE9]=20;break;
        case 21:*(unsigned short *)(hosts[1]+0xD8)=2007;break;
        default:break;
    }
    return 1;
}
static int __cdecl held(void *context,const fm08_reputation_rankinfo_lease *s)
{
    (void)context;++check_calls;
    if(bad==12&&check_calls==1)return 0;
    if(bad==13&&check_calls==2)return 0;
    if(bad==17)RaiseException(0xE1234567,0,0,NULL);
    if(bad==24&&check_calls==2)RaiseException(0xE1234567,0,0,NULL);
    return active&&s->lease==serial&&s->epoch==epoch&&s->token==token;
}
static void __cdecl release(void *context,unsigned __int64 lease)
{(void)context;check(active&&lease==serial);active=0;++releases;}
static unsigned char __fastcall original(const void *self,void *unused,int index,void *out,signed char *maximum)
{
    (void)unused;++originals;
    if(bad==14)epoch++;
    if(bad==22)token++;
    if(bad==15)return 0;
    if(bad==16)RaiseException(0xE1234567,0,0,NULL);
    {unsigned char result=query(self,NULL,index,out,maximum);
     if(bad==23&&maximum)*maximum=10;return result;}
}
static int run(const fm08_reputation_rankinfo_query_api *a,const void *self,int index,void *out,signed char *maximum,int *raised)
{
    int result=-99;*raised=0;
    __try{result=fm08_reputation_rankinfo_query(a,self,index,out,maximum);}
    __except(GetExceptionCode()==0xE1234567?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){*raised=1;}
    return result;
}
int main(void)
{
    static const unsigned char miss_tail[]={0x30,0xC0,0x5E,0x5F,0x5D,0x5B,0x83,0xC4,0x20,0xC2,0x0C,0};
    fm08_reputation_rankinfo_query_api api={2,NULL,host_vtable,acquire,held,release,original};
    unsigned y,l,before,old_release,old_original,changed=0,passed_rows=0;unsigned char out[16],expected[16],cache[16];
    signed char maximum;int decision,raised,i;unsigned negative_cases=0;unsigned char foreign[0x208];
    query=(query_fn)code(query_raw,sizeof query_raw,miss_tail,sizeof miss_tail);
    writer=(writer_fn)code(writer_raw,sizeof writer_raw,miss_tail,0);
    for(cup=0;cup<3;++cup){reset();for(y=0;y<2;++y)for(l=0;l<11;++l){
        memcpy(cache,rows[y][l],16);memcpy(expected,cache,16);memcpy(expected,&historical_counts[y][cup][l],2);
        memset(out,0x5B,16);maximum=-7;before=gets;old_release=releases;check_calls=0;
        decision=run(&api,hosts[y],(int)l,out,&maximum,&raised);
        check(decision==1&&!raised&&maximum==11&&!memcmp(out,expected,16));
        check(!memcmp(rows[y][l],cache,16)&&gets==before+2&&releases==old_release+1&&!active&&check_calls==2);
        if(memcmp(expected,cache,2))++changed;++passed_rows;
        /* Nullable max pattern must remain nullable at the actual original. */
        memset(out,0x5B,16);check_calls=0;
        check(run(&api,hosts[y],(int)l,out,NULL,&raised)==1&&!raised&&!memcmp(out,expected,16));
    }}
    check(passed_rows==66&&changed==5);
    cup=0;reset();maximum=-7;before=gets;
    check(run(&api,hosts[1],-1,NULL,&maximum,&raised)==1&&!raised&&maximum==11&&gets==before&&!active);
    for(i=0;i<5;++i){static const int indices[5]={-1,11,128,267,384};
        reset();memset(out,0x5B,16);memset(expected,0x5B,16);maximum=-7;before=acquires;old_original=originals;
        check(run(&api,hosts[1],indices[i],out,&maximum,&raised)==0&&!raised);
        check(acquires==before&&originals==old_original&&!memcmp(out,expected,16)&&maximum==-7&&!active);++negative_cases;
    }
    reset();mode=0;before=originals;old_release=releases;maximum=-7;
    check(run(&api,hosts[1],9,out,&maximum,&raised)==0&&!raised&&originals==before&&releases==old_release);
    /* A caller performs exactly its unchanged native fallback on decision0. */
    check(original(hosts[1],NULL,9,out,&maximum)==1&&originals==before+1);
    check(!memcmp(out,rows[1][9],16)&&maximum==11);++negative_cases;
    reset();*(int *)(hosts[1]+0x14)=77;before=acquires;
    check(run(&api,hosts[1],9,out,&maximum,&raised)==0&&!raised&&acquires==before+1);++negative_cases;
    reset();memcpy(foreign,hosts[0],sizeof foreign);before=originals;old_release=releases;
    check(run(&api,foreign,9,out,&maximum,&raised)==-1&&!raised&&originals==before&&releases==old_release+1&&!active);++negative_cases;
    for(i=1;i<=24;++i){
        reset();bad=i;memset(out,0x5B,16);memset(expected,0x5B,16);maximum=-7;
        old_release=releases;old_original=originals;
        decision=run(&api,hosts[0],9,out,&maximum,&raised);
        check((i==11||i==16||i==17||i==24)?raised:!raised&&decision==-1);
        check(!active&&releases==old_release+1&&!memcmp(out,expected,16)&&maximum==-7);
        check(originals==old_original+((i>=13&&i<=16)||i>=22?1:0));++negative_cases;
    }
    reset();mode=-1;old_release=releases;old_original=originals;
    check(run(&api,hosts[1],9,out,&maximum,&raised)==-1&&!raised&&originals==old_original&&releases==old_release&&!active);++negative_cases;
    /* Native object addresses are reused under a fresh held owner generation. */
    for(i=0;i<64;++i){reset();epoch=(unsigned)i+10;token=(unsigned)i+20;maximum=-7;
        check(run(&api,hosts[1],9,out,&maximum,&raised)==1&&!raised&&!active);
        check(*(short *)out==historical_counts[1][0][9]);}
    check(grants==releases&&!active);
    printf("{\"Status\":\"%s\",\"Checks\":%u,\"Rows\":%u,\"ChangedCounts\":%u,\"NegativeCases\":%u,\"AcquireCalls\":%u,\"HeldLeases\":%u,\"LeaseReleases\":%u,\"OriginalCalls\":%u,\"Failures\":%u}\n",
        failures?"FAIL":"PASS_OWNED_ORIGINAL_X86_GETTER_HISTORICAL_COUNT_PROJECTION_NOT_INSTALLED",checks,passed_rows,changed,negative_cases,acquires,grants,releases,originals,failures);
    VirtualFree((void *)query,0,MEM_RELEASE);VirtualFree((void *)writer,0,MEM_RELEASE);return failures?1:0;
}
