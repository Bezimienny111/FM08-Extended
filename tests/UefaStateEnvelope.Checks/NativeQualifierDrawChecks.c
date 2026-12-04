#include "Fm08UefaQualifierDraw.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <limits.h>
static int checks;
#define CHECK(test,name) do{if(!(test)){printf("FAIL %s\n",name);return 1;}++checks;}while(0)
typedef struct { unsigned int state;int calls,bad,identity_first; } rng_state;
static int next(void *context,int bound)
{
    rng_state *r=context;int call=r->calls++;
    if(r->bad)return bound;
    if(r->identity_first)return call==0?bound-1:0;
    r->state=r->state*1664525u+1013904223u;return (int)((r->state>>8)%(unsigned int)bound);
}
static fm08_uefa_qualifier_side side(int order,int nation)
{
    fm08_uefa_qualifier_side s;
    memset(&s,0,sizeof s);s.token=1000+order;s.representative_uid=s.token;
    s.coefficient_milli=200000-order*1000;s.coefficient_order=order;s.nation_count=1;s.nations[0]=nation;return s;
}
static int valid(const fm08_uefa_qualifier_side *s,int count,const fm08_uefa_qualifier_draw_result *r,int assoc)
{
    int i,j,k,x[2],seen[128]={0};
    for(i=0;i<count/2;++i){
        for(k=0;k<2;++k){
            for(j=0;j<count&&s[j].token!=r->pairs[i*2+k];++j){}
            if(j==count||seen[j]++)return 0;x[k]=j;
        }
        if((s[x[0]].coefficient_order<=count/2)==(s[x[1]].coefficient_order<=count/2))return 0;
        if(assoc)for(j=0;j<s[x[0]].nation_count;++j)for(k=0;k<s[x[1]].nation_count;++k)
            if(s[x[0]].nations[j]==s[x[1]].nations[k])return 0;
    }
    for(i=count;i<128;++i)if(r->pairs[i])return 0;
    for(i=0;i<r->extra_count;++i){
        if(r->extra_ties[i]<0||r->extra_ties[i]>=count/2)return 0;
        for(j=0;j<i;++j)if(r->extra_ties[i]==r->extra_ties[j])return 0;
    }
    for(i=r->extra_count;i<16;++i)if(r->extra_ties[i])return 0;
    return 1;
}
static int game_rng_checks(const char *path)
{
    static const unsigned int addresses[3]={0x00F56630u,0x00F569B0u,0x0112FD70u},sizes[3]={0x220u,0x50u,0x60u};
    static const int bounds[]={1,2,3,16,31,64,128,1000,1000000,INT_MAX/2};
    typedef void (__fastcall *seed_core)(void *,void *,unsigned int);
    FILE *source=fopen(path,"rb");unsigned int header[4],record[2],i,j;DWORD old;int expected[1300],result,remaining;
    unsigned char *object=(unsigned char *)0x01B212B8;void *code,*arithmetic,*state;
    CHECK(source&&fread(header,sizeof header,1,source)==1&&header[0]==0x524E4746u&&header[1]==1&&header[2]==3&&!header[3],
        "owned RNG fixture is derived only from the hash-verified FM08 code slices");
    // Windows reservations use64KiB allocation granularity, not page size.
    code=VirtualAlloc((void *)0x00F50000,0x10000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    arithmetic=VirtualAlloc((void *)0x01120000,0x10000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    state=VirtualAlloc((void *)0x01B20000,0x10000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    if(code!=(void *)0x00F50000||arithmetic!=(void *)0x01120000||state!=(void *)0x01B20000){
        MEMORY_BASIC_INFORMATION region;unsigned int targets[3]={0x00F50000,0x01120000,0x01B20000};char module[MAX_PATH];
        printf("OWNED_RNG_MAP code=%p arithmetic=%p state=%p exe=%p error=%lu\n",code,arithmetic,state,GetModuleHandleW(NULL),GetLastError());
        for(i=0;i<3;++i)if(VirtualQuery((void *)targets[i],&region,sizeof region)){
            module[0]=0;GetModuleFileNameA((HMODULE)region.AllocationBase,module,sizeof module);
            printf("OWNED_REGION target=%08X allocation=%p type=%08lX state=%08lX module=%s\n",targets[i],region.AllocationBase,region.Type,region.State,module);
        }
    }
    CHECK(code==(void *)0x00F50000&&arithmetic==(void *)0x01120000&&state==(void *)0x01B20000,
        "RNG executes only on newly owned isolated pages at original relative-call addresses");
    for(i=0;i<3;++i){
        CHECK(fread(record,sizeof record,1,source)==1&&record[0]==addresses[i]&&record[1]==sizes[i]
            &&fread((void *)record[0],record[1],1,source)==1,"owned RNG test admits only bounded expected code regions");
    }
    CHECK(fgetc(source)==EOF&&fclose(source)==0,"RNG fixture cannot append an unrequested code region");
    CHECK(VirtualProtect(code,0x10000,PAGE_EXECUTE_READ,&old)&&VirtualProtect(arithmetic,0x10000,PAGE_EXECUTE_READ,&old)
        &&FlushInstructionCache(GetCurrentProcess(),code,0x10000)&&FlushInstructionCache(GetCurrentProcess(),arithmetic,0x10000),
        "source-code copies become read-only executable inside the test process only");
    *(unsigned int *)object=0x0166CAC0u;*(unsigned int *)(object+4)=0x0166CAB4u;
    ((seed_core)0x00F569B0)(object+8,NULL,5489u);
    CHECK(fm08_uefa_game_rng_binding_valid(),"actual GLOBAL_RANDOM constructor identity and seeded MT index match guarded binding");
    remaining=*(int *)(object+0x9C8);
    *(unsigned int *)object=0x0166CAA8u;*(unsigned int *)(object+4)=0x0166CA9Cu;
    CHECK(fm08_uefa_game_rng(object,31)==-1&&*(int *)(object+0x9C8)==remaining,
        "base RANDOM intermediate is not accepted as the completed game-global RNG and consumes no sample");
    *(unsigned int *)object=0x0166CAC0u;*(unsigned int *)(object+4)=0x0166CA9Cu;
    CHECK(!fm08_uefa_game_rng_binding_valid(),"mixed GLOBAL_RANDOM and base secondary identities refuse");
    *(unsigned int *)(object+4)=0x0166CAB4u;object[0x9D0]=1;*(unsigned int *)(object+0x9D4)=0x0166C9DCu;
    CHECK(fm08_uefa_game_rng_binding_valid(),"runtime-observed locked GLOBAL_RANDOM shape passes read-only identity validation");
    *(unsigned int *)(object+0x9D4)=0;
    CHECK(fm08_uefa_game_rng(object,31)==-1&&*(int *)(object+0x9C8)==remaining,
        "invalid native mutex identity refuses before any RNG sample or virtual lock call");
    object[0x9D0]=2;
    CHECK(!fm08_uefa_game_rng_binding_valid(),"invalid GLOBAL_RANDOM locking flag refuses");
    object[0x9D0]=0;*(unsigned int *)(object+0x9D4)=0;
    for(i=0;i<1300;++i){
        result=fm08_uefa_game_rng(object,bounds[i%10]);expected[i]=result;
        CHECK(result>=0&&result<bounds[i%10],"actual shipped RNG core returns bounded integers across repeated MT state regeneration");
    }
    ((seed_core)0x00F569B0)(object+8,NULL,5489u);
    for(i=0;i<1300;++i)CHECK(fm08_uefa_game_rng(object,bounds[i%10])==expected[i],
        "x86 wrapper preserves native RNG calling convention and reproducible seeded state through multiple refill cycles");
    remaining=*(int *)(object+0x9C8);
    CHECK(fm08_uefa_game_rng(object,0)==-1&&fm08_uefa_game_rng(object,-1)==-1
        &&fm08_uefa_game_rng(object,INT_MAX)==-1&&fm08_uefa_game_rng(NULL,2)==-1
        &&*(int *)(object+0x9C8)==remaining,"invalid native bound/context cannot consume a live RNG state entry");
    *(int *)(object+0x9C8)=625;
    CHECK(fm08_uefa_game_rng(object,2)==-1&&*(int *)(object+0x9C8)==625,
        "invalid native RNG cursor is rejected before entering the copied engine code");
    *(int *)(object+0x9C8)=remaining;
    for(j=0;j<3;++j){
        *(unsigned int *)object=j;
        CHECK(fm08_uefa_game_rng(object,2)==-1&&*(int *)(object+0x9C8)==remaining,
            "unrecognized native RANDOM identity cannot consume state or call foreign vtables");
    }
    *(unsigned int *)object=0x0166CAC0u;
    return 0;
}
int main(int argc,char **argv)
{
    fm08_uefa_qualifier_side sides[128],a,b,winner,loser,merged,prior;
    fm08_uefa_qualifier_draw_result out,again,untouched;
    rng_state rng,repeat;int i,n,node;
    a=side(2,771);b=side(1,796);
    CHECK(fm08_uefa_qualifier_side_merge(-11,&a,&b,0,&winner)&&winner.representative_uid==b.representative_uid
        &&winner.coefficient_milli==b.coefficient_milli&&winner.token==-11&&winner.nation_count==2,
        "undecided winner carries the higher-ranked source and both possible associations");
    CHECK(fm08_uefa_qualifier_side_merge(-12,&a,&b,1,&loser)&&loser.representative_uid==a.representative_uid
        &&loser.coefficient_order==a.coefficient_order&&loser.nation_count==2,
        "undecided loser uses lower-ranked source without dropping the other possible association");
    a=side(3,795);
    CHECK(fm08_uefa_qualifier_side_merge(-13,&winner,&a,0,&merged)&&merged.nation_count==3
        &&merged.representative_uid==b.representative_uid,"nested forecast retains every leaf association and highest representative");
    a=side(3,771);
    CHECK(fm08_uefa_qualifier_side_merge(-14,&winner,&a,1,&merged)&&merged.nation_count==2,
        "forecast association union does not duplicate an existing country");
    a=side(1,1);a.nation_count=16;for(i=0;i<16;++i)a.nations[i]=i+1;b=side(2,17);prior=merged;
    CHECK(!fm08_uefa_qualifier_side_merge(-15,&a,&b,0,&merged)&&!memcmp(&merged,&prior,sizeof prior),
        "association set overflow refuses without publishing a partial placeholder");
    for(n=2;n<=128;n+=2){
        for(i=0;i<n;++i)sides[i]=side(i+1,500+i%8);
        for(node=0;node<19;++node){
            int extra=node==0?(n/2<2?n/2:2):0;
            rng.state=12345u+(unsigned int)n;rng.calls=rng.bad=rng.identity_first=0;repeat=rng;
            CHECK(fm08_uefa_qualifier_draw(node,sides,n,extra,0,next,&rng,&out)
                &&valid(sides,n,&out,node>=7)&&!out.association_fallback&&out.extra_count==extra,
                "every supported even field produces only seeded-unseeded pairs and legal known/forecast country constraints");
            CHECK(fm08_uefa_qualifier_draw(node,sides,n,extra,0,next,&repeat,&again)&&!memcmp(&out,&again,sizeof out)
                &&rng.state==repeat.state&&rng.calls==repeat.calls,
                "same frozen input and supplied RNG state reproduce pair ordering home coins and CL extra ties");
        }
    }
    for(i=0;i<4;++i)sides[i]=side(i+1,i==0?1:i==1||i==3?2:3);
    rng.state=1;rng.calls=rng.bad=0;rng.identity_first=1;
    CHECK(fm08_uefa_qualifier_draw(7,sides,4,0,0,next,&rng,&out)&&out.steps>=3
        &&((out.pairs[0]==1001&&out.pairs[1]==1004)||(out.pairs[0]==1004&&out.pairs[1]==1001))
        &&valid(sides,4,&out,1),"backtracking repairs a locally compatible pairing that would block the remaining seeded club");
    for(i=0;i<4;++i)sides[i]=side(i+1,1);
    memset(&out,0x6A,sizeof out);untouched=out;rng.calls=rng.bad=rng.identity_first=0;rng.state=123;
    CHECK(!fm08_uefa_qualifier_draw(7,sides,4,0,0,next,&rng,&out)&&!memcmp(&out,&untouched,sizeof out),
        "strict association policy refuses an impossible field instead of silently removing the restriction");
    rng.calls=0;
    CHECK(fm08_uefa_qualifier_draw(7,sides,4,0,1,next,&rng,&out)&&out.association_fallback
        &&valid(sides,4,&out,0),"explicit OpenFM fallback policy records country-rule relaxation when it is required");
    rng.calls=0;
    CHECK(fm08_uefa_qualifier_draw(0,sides,4,0,0,next,&rng,&out)&&!out.association_fallback,
        "CL path follows pinned source policy rather than applying EL-specific country fallback");
    for(i=0;i<4;++i)sides[i]=side(i+1,i+1);
    // A representative of country1 also admits country3 in its unresolved tie.
    sides[0].token=-99;sides[0].nation_count=2;sides[0].nations[1]=3;
    rng.calls=0;rng.identity_first=1;
    CHECK(fm08_uefa_qualifier_draw(7,sides,4,0,0,next,&rng,&out)&&valid(sides,4,&out,1)
        &&((out.pairs[0]==-99&&out.pairs[1]==1004)||(out.pairs[0]==1004&&out.pairs[1]==-99)),
        "an unresolved source cannot be paired against any of its possible nations, including a lower-ranked leaf");
    for(i=0;i<4;++i)sides[i]=side(i+1,i+1);
    // Coefficients tie but frozen D.8 order is deliberately not UID order.
    sides[0].coefficient_milli=sides[1].coefficient_milli;
    sides[0].token=9000;sides[1].token=100;
    rng.calls=0;rng.identity_first=1;
    CHECK(fm08_uefa_qualifier_draw(7,sides,4,0,0,next,&rng,&out)&&out.pairs[0]==9000,
        "coefficient ties use the caller's frozen UEFA history/rank order without a fresh UID tiebreak");
    for(i=0;i<4;++i)sides[i]=side(i+1,i+1);
    memset(&out,0x6A,sizeof out);untouched=out;sides[3].token=0;rng.calls=0;
    CHECK(!fm08_uefa_qualifier_draw(7,sides,4,0,0,next,&rng,&out)&&!rng.calls&&!memcmp(&out,&untouched,sizeof out),
        "invalid final input refuses before any RNG draw or partial output");
    sides[3]=side(4,4);sides[3].nations[1]=99;
    CHECK(!fm08_uefa_qualifier_draw(7,sides,4,0,0,next,&rng,&out)&&!rng.calls,
        "unused placeholder metadata cannot carry unvalidated association data");
    sides[3]=side(4,4);
    CHECK(!fm08_uefa_qualifier_draw(7,sides,4,1,0,next,&rng,&out)&&!rng.calls,
        "only CL Q1 may request the exceptional rebalancing tie draw");
    sides[3].coefficient_order=sides[0].coefficient_order;
    CHECK(!fm08_uefa_qualifier_draw(7,sides,4,0,0,next,&rng,&out)&&!rng.calls,
        "distinct club representatives require an unambiguous frozen coefficient order");
    sides[3]=side(4,4);rng.bad=1;
    CHECK(!fm08_uefa_qualifier_draw(7,sides,4,0,0,next,&rng,&out)&&!memcmp(&out,&untouched,sizeof out),
        "out-of-range supplied RNG refuses without publishing pairs or extra ties");
    CHECK(argc==2,"native RNG source fixture is required for the binding check");
    if(game_rng_checks(argv[1]))return 1;
    printf("PASS %d native seeded qualifier draw checks; actual x86 kernel and shipped RNG code copy, no live FM\n",checks);return 0;
}
