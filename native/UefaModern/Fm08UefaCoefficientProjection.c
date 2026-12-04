#include "Fm08UefaCoefficientProjection.h"
#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>

typedef unsigned char byte;
typedef char projection_club_value32[(sizeof(fm08_uefa_projection_club_value)==32)?1:-1];
typedef char projection_club84[(sizeof(fm08_uefa_projection_club)==84)?1:-1];
typedef char projection_nation68[(sizeof(fm08_uefa_projection_nation)==68)?1:-1];
typedef char projection_receipt40[(sizeof(fm08_uefa_projection_receipt)==40)?1:-1];
typedef struct {byte *address;unsigned int bytes;int uid;byte before[24],after[24];const byte *before_source,*after_source;} target;
typedef struct {const byte *address;unsigned int bytes;byte image[512];} guard;
typedef struct {uintptr_t first,last;int writable;} interval;
typedef struct {
    fm08_uefa_projection_api api;fm08_uefa_projection_plan plan;
    fm08_uefa_projection_club *clubs;fm08_uefa_projection_nation *nations;
    target *targets;guard *guards;interval *intervals;
    int nt,ng,capacity,attempted,alias_verified,lifecycle;
    void *output_address,*progress_address;
    void *before_order[64],*after_order[64];
    byte *shadow_rows,*shadow_before;void **shadow_order,**native_order;
    fm08_uefa_projection_progress *progress;
} transaction;
static volatile LONG busy,terminal;
static const byte byte_getter[]={0x8a,0x44,0x24,4,0x84,0xc0,0x7c,0x11,0x3a,0x41,8,0x7d,0x0c,0x8b,0x49,4,0x0f,0xbe,0xc0,0x8b,4,0x81,0xc2,4,0};
static const byte nation_getter[]={0x8b,0x81,0xdc,0,0,0,0xc3};
static int writable(const void *address,unsigned int bytes)
{
    MEMORY_BASIC_INFORMATION page;uintptr_t at=(uintptr_t)address,end=at+bytes,next;DWORD protection;
    if(!at||end<=at)return 0;
    while(at<end){if(VirtualQuery((const void *)at,&page,sizeof page)!=sizeof page||page.State!=MEM_COMMIT
        ||(page.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return 0;
        protection=page.Protect&0xFF;
        if(protection!=PAGE_READWRITE&&protection!=PAGE_WRITECOPY&&protection!=PAGE_EXECUTE_READWRITE&&protection!=PAGE_EXECUTE_WRITECOPY)return 0;
        next=(uintptr_t)page.BaseAddress+page.RegionSize;if(next<=at)return 0;at=next;
    }return 1;
}
static int id(const byte *p){return *(const int *)(p+0x14);}
static int valid_float(unsigned int bits){float f;memcpy(&f,&bits,4);return _finite((double)f)&&f>=0;}
static int add_guard(transaction *t,const void *p,unsigned int n)
{
    guard *g;if(!p||!n||n>512||t->ng>=t->capacity)return 0;
    g=&t->guards[t->ng++];g->address=(const byte *)p;g->bytes=n;memcpy(g->image,p,n);return 1;
}
static int add_target(transaction *t,void *p,const void *before,const void *after,unsigned int n)
{
    target *w;if(!p||!n||n>24||t->nt>=t->capacity)return 0;
    w=&t->targets[t->nt++];w->address=(byte *)p;w->bytes=n;w->uid=t->progress->failed_uid;
    memcpy(w->before,before,n);memcpy(w->after,after,n);w->before_source=w->before;w->after_source=w->after;return 1;
}
static int order_interval(const void *a,const void *b)
{
    const interval *x=(const interval *)a,*y=(const interval *)b;
    if(x->first<y->first)return -1;if(x->first>y->first)return 1;
    return y->writable-x->writable;
}
static int no_alias(transaction *t)
{
    int i,n=0;uintptr_t any_end=0,write_end=0;interval *v;
    for(i=0;i<t->nt;++i){v=&t->intervals[n++];v->first=(uintptr_t)t->targets[i].address;v->last=v->first+t->targets[i].bytes;v->writable=1;if(v->last<=v->first)return 0;}
    v=&t->intervals[n++];v->first=(uintptr_t)t->output_address;v->last=v->first+sizeof(fm08_uefa_projection_receipt);v->writable=1;if(v->last<=v->first)return 0;
    v=&t->intervals[n++];v->first=(uintptr_t)t->progress_address;v->last=v->first+sizeof(fm08_uefa_projection_progress);v->writable=1;if(v->last<=v->first)return 0;
    for(i=0;i<t->ng;++i){v=&t->intervals[n++];v->first=(uintptr_t)t->guards[i].address;v->last=v->first+t->guards[i].bytes;v->writable=0;if(v->last<=v->first)return 0;}
    qsort(t->intervals,(size_t)n,sizeof *v,order_interval);
    for(i=0;i<n;++i){v=&t->intervals[i];if(v->writable){if(v->first<any_end)return 0;if(v->last>write_end)write_end=v->last;}
        else if(v->first<write_end)return 0;if(v->last>any_end)any_end=v->last;}
    return 1;
}
static int metadata_same(const transaction *t)
{
    int i;for(i=0;i<t->ng;++i)if(memcmp(t->guards[i].address,t->guards[i].image,t->guards[i].bytes))return 0;return 1;
}
static int values_same(const transaction *t,int after)
{
    int i;for(i=0;i<t->nt;++i)if(memcmp(t->targets[i].address,after?t->targets[i].after_source:t->targets[i].before_source,t->targets[i].bytes))return 0;return 1;
}
static int nation_index(const transaction *t,int uid)
{
    int i;for(i=0;i<t->plan.nation_count;++i)if(t->nations[i].uid==uid)return i;return -1;
}
static int valid_club_value(const fm08_uefa_projection_club_value *v)
{
    int i;if(!valid_float(v->cache_float_bits)||v->cache_native_int<0||v->reserved[0]||v->reserved[1])return 0;
    for(i=0;i<5;++i)if(v->recent_milli[i]<0)return 0;return 1;
}
static int valid_nation_value(const fm08_uefa_projection_nation_value *v)
{
    int i;if(!valid_float(v->eur_current_float_bits)||!valid_float(v->eur_previous_float_bits))return 0;
    for(i=0;i<6;++i)if(!valid_float(v->history_float_bits[i]))return 0;return 1;
}
static int build_nations(transaction *t)
{
    byte *seed=(byte *)t->api.euro_seed,**rows;int n,i,j,found,count;unsigned short capacity;
    if(*(const unsigned int *)seed!=0x0160E5E4u||*(const unsigned int *)(seed+0x54)!=0x0160E568u)return 0;
    n=*(const short *)(seed+0x5C);capacity=*(const unsigned short *)(seed+0x60);rows=*(byte ***)(seed+0x58);
    if(n!=t->plan.nation_count||capacity<n||capacity>64||!rows)return 0;
    if(!add_guard(t,seed,0x64))return 0;
    t->native_order=(void **)rows;if((!t->api.sort_shadow||t->lifecycle)&&!add_guard(t,rows,(unsigned int)n*4))return 0;
    for(i=0;i<n;++i){fm08_uefa_projection_nation *r=&t->nations[i];byte *nation,*row=0,*history;
        t->progress->failed_uid=r->uid;
        if(r->uid<=0||!valid_nation_value(&r->before)||!valid_nation_value(&r->after))return 0;
        for(j=0;j<i;++j)if(r->uid==t->nations[j].uid)return 0;
        if(t->plan.mode==UEFA_PROJECTION_INITIAL_CACHE20&&(memcmp(r->before.history_float_bits,r->after.history_float_bits,24)
            ||r->after.eur_current_float_bits!=r->after.eur_previous_float_bits))return 0;
        nation=(byte *)t->api.nation_lookup(t->api.database,0,r->uid);
        if(!nation||*(unsigned int *)nation!=0x015AA73Cu||id(nation)!=r->uid
            ||*(unsigned int *)(nation+0x1BC)!=0x015A9FB4u||nation[0x1C4]!=6)return 0;
        found=0;for(j=0;j<n;++j){if(!rows[j])return 0;if(*(byte **)rows[j]==nation){row=rows[j];++found;}}
        if(found!=1)return 0;t->before_order[i]=row;history=*(byte **)(nation+0x1C0);count=nation[0x1C4];if(!history||count!=6)return 0;
        if(t->lifecycle){unsigned int previous=*(const unsigned int *)(row+0x1C);
            if(previous!=r->after.eur_previous_float_bits&&previous!=r->after.eur_current_float_bits)return 0;
            r->after.eur_previous_float_bits=previous;}
        if(!add_guard(t,nation,0x1CC)||!add_guard(t,row,0x10)||!add_guard(t,row+0x14,8)||!add_guard(t,row+0x20,12))return 0;
        if(!add_target(t,history,r->before.history_float_bits,r->after.history_float_bits,24)
            ||!add_target(t,row+0x10,&r->before.eur_current_float_bits,&r->after.eur_current_float_bits,4)
            ||!add_target(t,row+0x1C,&r->before.eur_previous_float_bits,&r->after.eur_previous_float_bits,4))return 0;
    }
    return 1;
}
static int build_clubs(transaction *t)
{
    int i,j;for(i=0;i<t->plan.club_count;++i){fm08_uefa_projection_club *r=&t->clubs[i];
        byte *team,*club,*nation,*block,**members;int **items,count,head,association;void **vt;
        t->progress->failed_uid=r->team_uid;
        if(r->team_uid<=0||r->club_uid<=0||r->raw_nation_uid<=0||r->association_uid<=0||r->expected_head<0||r->expected_head>4
            ||!valid_club_value(&r->before)||!valid_club_value(&r->after))return 0;
        for(j=0;j<i;++j)if(r->team_uid==t->clubs[j].team_uid||r->club_uid==t->clubs[j].club_uid)return 0;
        if(t->plan.mode==UEFA_PROJECTION_INITIAL_CACHE20&&(memcmp(r->before.current_bytes,r->after.current_bytes,2)
            ||memcmp(r->before.recent_milli,r->after.recent_milli,20)))return 0;
        team=(byte *)t->api.team_lookup(t->api.database,0,r->team_uid);club=(byte *)t->api.club_lookup(t->api.database,0,r->club_uid);
        if(!team||!club||id(team)!=r->team_uid||id(club)!=r->club_uid||team[0x40]!=0||*(unsigned int *)(team+0x3C)
            ||*(byte **)(team+0x38)!=club)return 0;
        members=*(byte ***)(club+0x68);count=(signed char)club[0x6C];vt=*(void ***)(club+0x64);
        if(count<1||count>127||!members||members[0]!=team||!vt||!vt[11]||memcmp(vt[11],byte_getter,sizeof byte_getter))return 0;
        if(!add_guard(t,vt,48)||!add_guard(t,vt[11],sizeof byte_getter))return 0;
        vt=*(void ***)club;if(!vt||!vt[27]||memcmp(vt[27],nation_getter,sizeof nation_getter))return 0;
        if(!add_guard(t,vt,112)||!add_guard(t,vt[27],sizeof nation_getter))return 0;
        nation=*(byte **)(club+0xDC);if(!nation||*(unsigned int *)nation!=0x015AA73Cu||id(nation)!=r->raw_nation_uid
            ||t->api.nation_lookup(t->api.database,0,r->raw_nation_uid)!=nation)return 0;
        association=r->club_uid==0x5747C2?778:r->raw_nation_uid;
        if(r->association_uid!=association||nation_index(t,association)<0||nation_index(t,r->raw_nation_uid)<0)return 0;
        block=*(byte **)(club+0x1B4);if(!block||*(unsigned int *)(block+4)!=0x01599454u||(signed char)block[12]!=5)return 0;
        head=(signed char)block[16];items=*(int ***)(block+8);
        if(head!=r->expected_head||!items)return 0;
        if(!add_guard(t,team,0x44)||!add_guard(t,club,0x1B8)||!add_guard(t,members,(unsigned int)count*4)
            ||!add_guard(t,block+4,16)||!add_guard(t,block+26,2)||!add_guard(t,items,20))return 0;
        if(!add_target(t,block,&r->before.cache_float_bits,&r->after.cache_float_bits,4)
            ||!add_target(t,block+20,&r->before.cache_native_int,&r->after.cache_native_int,4)
            ||!add_target(t,block+24,r->before.current_bytes,r->after.current_bytes,2))return 0;
        for(j=0;j<5;++j)if(!items[(head+4-j)%5]||!add_target(t,items[(head+4-j)%5],&r->before.recent_milli[j],&r->after.recent_milli[j],4))return 0;
    }
    return 1;
}
static int prepare_order(transaction *t)
{
    int i,j,index,n=t->plan.nation_count;uintptr_t first,last,at;float previous,current;target *w;
    if(t->lifecycle){
        previous=0;for(i=0;i<n;++i){
            for(j=0;j<n&&t->native_order[i]!=t->before_order[j];++j){}if(j==n)return 0;
            for(index=0;index<i;++index)if(t->native_order[index]==t->native_order[i])return 0;
            memcpy(&current,(const byte *)t->native_order[i]+0x10,4);
            if(!_finite((double)current)||current<0||(i&&current>previous))return 0;previous=current;
        }return 1;
    }
    if(!t->api.sort_shadow)return 1;
    t->shadow_rows=(byte *)calloc((size_t)n,0x2C);t->shadow_before=(byte *)calloc((size_t)n,0x2C);
    t->shadow_order=(void **)calloc((size_t)n,sizeof *t->shadow_order);
    if(!t->shadow_rows||!t->shadow_before||!t->shadow_order)return 0;
    for(i=0;i<n;++i){memcpy(t->shadow_rows+i*0x2C+0x10,&t->nations[i].after.eur_current_float_bits,4);t->shadow_order[i]=t->shadow_rows+i*0x2C;}
    memcpy(t->shadow_before,t->shadow_rows,(size_t)n*0x2C);
    if(t->api.sort_shadow(t->api.context,t->shadow_order,n)!=1||memcmp(t->shadow_before,t->shadow_rows,(size_t)n*0x2C))return 0;
    first=(uintptr_t)t->shadow_rows;last=first+(unsigned int)n*0x2C;previous=0;
    for(i=0;i<n;++i){at=(uintptr_t)t->shadow_order[i];if(at<first||at>=last||(at-first)%0x2C)return 0;
        for(j=0;j<i;++j)if(t->shadow_order[j]==t->shadow_order[i])return 0;
        index=(int)((at-first)/0x2C);memcpy(&current,t->shadow_rows+index*0x2C+0x10,4);
        if(i&&current>previous)return 0;previous=current;t->after_order[i]=t->before_order[index];}
    if(t->nt>=t->capacity)return 0;w=&t->targets[t->nt++];w->address=(byte *)t->native_order;w->bytes=(unsigned int)n*4;
    w->uid=0;w->before_source=(const byte *)t->before_order;w->after_source=(const byte *)t->after_order;return 1;
}
static int held(transaction *t){return t->api.held(t->api.context,t->plan.epoch,t->plan.owner_token,t->plan.season)==1;}
static int write_exact(transaction *t,target *w,int rollback)
{
    const void *value=rollback?w->before_source:w->after_source;int result=0;
    __try {if(t->api.write)result=t->api.write(t->api.context,w->address,value,w->bytes,rollback);
        else {memcpy(w->address,value,w->bytes);result=1;}
        if(result!=1||memcmp(w->address,value,w->bytes))result=0;}
    __except(EXCEPTION_EXECUTE_HANDLER){result=0;}
    return result;
}
static int rollback(transaction *t)
{
    int i,ok=1;t->progress->stage=3;
    for(i=t->attempted-1;i>=0;--i)if(memcmp(t->targets[i].before_source,t->targets[i].after_source,t->targets[i].bytes)){
        ++t->progress->rollbacks;if(!write_exact(t,&t->targets[i],1))ok=0;}
    __try {if(!metadata_same(t)||!values_same(t,0))ok=0;}
    __except(EXCEPTION_EXECUTE_HANDLER){ok=0;}
    if(!ok){InterlockedExchange(&terminal,1);t->progress->terminal_hold=1;return UEFA_PROJECTION_TERMINAL_HOLD;}
    return UEFA_PROJECTION_ROLLED_BACK;
}
static int execute(transaction *t,int read_only)
{
    int i,before,after;t->progress->stage=1;
    if(!held(t)||!build_nations(t)||!build_clubs(t)||!prepare_order(t)||!no_alias(t))return 0;
    t->alias_verified=1;if(!held(t)||!metadata_same(t))return 0;
    before=values_same(t,0);after=values_same(t,1);
    if(after){if(t->lifecycle&&(!held(t)||!metadata_same(t)||!values_same(t,1)))return 0;return UEFA_PROJECTION_ALREADY_AFTER;}if(read_only||!before)return 0;
    // Validate every changed destination BEFORE the first write, not when it is reached.
    for(i=0;i<t->nt;++i)if(memcmp(t->targets[i].before_source,t->targets[i].after_source,t->targets[i].bytes)
        &&!writable(t->targets[i].address,t->targets[i].bytes))return 0;
    t->progress->stage=2;
    for(i=0;i<t->nt;++i){target *w=&t->targets[i];if(!memcmp(w->before_source,w->after_source,w->bytes))continue;
        t->attempted=i+1;t->progress->failed_uid=w->uid;++t->progress->writes;if(!write_exact(t,w,0))return rollback(t);}
    if(!held(t)||!metadata_same(t)||!values_same(t,1))return rollback(t);
    t->progress->stage=4;t->progress->failed_uid=0;return UEFA_PROJECTION_APPLIED;
}
static int project_impl(const fm08_uefa_projection_api *api,const fm08_uefa_projection_plan *plan,
    fm08_uefa_projection_receipt *output,unsigned int output_bytes,fm08_uefa_projection_progress *progress,int read_only)
{
    transaction t;int result=0;fm08_uefa_projection_receipt receipt;fm08_uefa_projection_progress local_progress;
    if(!progress)return 0;memset(&local_progress,0,sizeof local_progress);
    if(terminal)return UEFA_PROJECTION_TERMINAL_HOLD;
    if(!api||!plan||!output||output_bytes<sizeof receipt||!writable(progress,sizeof *progress)
        ||(!read_only&&!writable(output,sizeof receipt)))return 0;
    memset(&t,0,sizeof t);t.progress=&local_progress;t.output_address=output;t.progress_address=progress;t.lifecycle=read_only==2;
    if(InterlockedCompareExchange(&busy,1,0))return 0;
    __try {
        t.api=*api;t.plan=*plan;
        if(t.api.abi==1&&t.api.database&&t.api.euro_seed&&t.api.team_lookup&&t.api.club_lookup&&t.api.nation_lookup&&t.api.held
            &&t.plan.abi==1&&(t.plan.mode==1||t.plan.mode==2)&&t.plan.epoch&&t.plan.owner_token
            &&(t.plan.operation_id_low||t.plan.operation_id_high)&&t.plan.season>=1900&&t.plan.season<=2200
            &&t.plan.club_count>=1&&t.plan.club_count<=FM08_UEFA_PROJECTION_MAX_CLUBS&&t.plan.nation_count>=1&&t.plan.nation_count<=64&&t.plan.clubs&&t.plan.nations){
            t.capacity=t.plan.club_count*14+t.plan.nation_count*6+16;
            t.clubs=(fm08_uefa_projection_club *)malloc((size_t)t.plan.club_count*sizeof *t.clubs);
            t.nations=(fm08_uefa_projection_nation *)malloc((size_t)t.plan.nation_count*sizeof *t.nations);
            t.targets=(target *)calloc((size_t)t.capacity,sizeof *t.targets);t.guards=(guard *)calloc((size_t)t.capacity,sizeof *t.guards);
            t.intervals=(interval *)calloc((size_t)t.capacity*2,sizeof *t.intervals);
            if(t.clubs&&t.nations&&t.targets&&t.guards&&t.intervals){
                memcpy(t.clubs,t.plan.clubs,(size_t)t.plan.club_count*sizeof *t.clubs);memcpy(t.nations,t.plan.nations,(size_t)t.plan.nation_count*sizeof *t.nations);
                // Inputs/outputs are protected too; an aliased candidate must not mutate itself.
                int k;result=add_guard(&t,api,sizeof *api)&&add_guard(&t,plan,sizeof *plan);
                for(k=0;result&&k<t.plan.club_count;++k)result=add_guard(&t,&plan->clubs[k],sizeof *t.clubs);
                for(k=0;result&&k<t.plan.nation_count;++k)result=add_guard(&t,&plan->nations[k],sizeof *t.nations);
                if(result)result=execute(&t,read_only);
                if(result==1||result==2){memset(&receipt,0,sizeof receipt);receipt.abi=1;receipt.bytes=sizeof receipt;receipt.mode=t.plan.mode;
                    receipt.epoch=t.plan.epoch;receipt.owner_token=t.plan.owner_token;receipt.operation_id_low=t.plan.operation_id_low;receipt.operation_id_high=t.plan.operation_id_high;
                    receipt.season=t.plan.season;receipt.club_count=t.plan.club_count;receipt.nation_count=t.plan.nation_count;
                    if(read_only){if(memcmp(output,&receipt,sizeof receipt))result=0;}
                    else memcpy(output,&receipt,sizeof receipt);local_progress.stage=4;local_progress.failed_uid=0;}
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){result=t.attempted?rollback(&t):0;}
    if(t.alias_verified)memcpy(progress,&local_progress,sizeof local_progress);
    free(t.shadow_order);free(t.shadow_before);free(t.shadow_rows);
    free(t.intervals);free(t.guards);free(t.targets);free(t.nations);free(t.clubs);InterlockedExchange(&busy,0);return result;
}

int __cdecl fm08_uefa_coefficient_project(const fm08_uefa_projection_api *api,const fm08_uefa_projection_plan *plan,
    fm08_uefa_projection_receipt *output,unsigned int output_bytes,fm08_uefa_projection_progress *progress)
{return project_impl(api,plan,output,output_bytes,progress,0);}
int __cdecl fm08_uefa_coefficient_projection_after(const fm08_uefa_projection_api *api,const fm08_uefa_projection_plan *plan,
    const fm08_uefa_projection_receipt *receipt,fm08_uefa_projection_progress *progress)
{
    int result=project_impl(api,plan,(fm08_uefa_projection_receipt *)receipt,sizeof *receipt,progress,1);
    return result==UEFA_PROJECTION_ALREADY_AFTER?1:result;
}
int __cdecl fm08_uefa_coefficient_projection_after_lifecycle(const fm08_uefa_projection_api *api,const fm08_uefa_projection_plan *plan,
    const fm08_uefa_projection_receipt *receipt,fm08_uefa_projection_progress *progress)
{
    int result=project_impl(api,plan,(fm08_uefa_projection_receipt *)receipt,sizeof *receipt,progress,2);
    return result==UEFA_PROJECTION_ALREADY_AFTER?1:result;
}
int __cdecl fm08_uefa_coefficient_projection_terminal(void){return InterlockedCompareExchange(&terminal,0,0)!=0;}
