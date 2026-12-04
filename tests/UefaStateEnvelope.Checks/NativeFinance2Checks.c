#include "Fm08UefaFinance2.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);return 1;}}while(0)
typedef struct {
    fm08_uefa_finance2_state *state;
    int attempts,credits,fail_at,nested,wrong,income_tv,income_other;
    int cup_credits[3];
} mock_context;

static int __cdecl credit2(void *p,const fm08_uefa_award2 *row,int income)
{
    mock_context *c=p;int n=-1,result,cup=row->competition_uid==1301394?0:row->competition_uid==1301396?1:2;
    ++c->attempts;if(c->attempts==c->fail_at)return 0;
    if(row->paid||row->amount_base<=0||income!=(row->kind==UEFA_AWARD_TV?8:3)){c->wrong=1;return 0;}
    if(c->nested){c->nested=0;
        result=fm08_uefa_finance2_apply(c->state,sizeof *c->state,2007,row->kind,
            row->kind==UEFA_AWARD_QUALIFICATION?-1:cup,credit2,c,&n);
        if(result||n){c->wrong=1;return 0;}
    }
    ++c->credits;++c->cup_credits[cup];
    if(income==8)++c->income_tv;else ++c->income_other;
    return 1;
}
static int make_quotes(const fm08_uefa_finance2_year *y,int kind,int cup,fm08_uefa_award2 *q)
{
    int count=kind==4?(int)y->initial_count:36,first=kind==4?0:512+(kind-1)*108+cup*36,i;
    for(i=0;i<count;++i){q[i]=y->awards[first+i];q[i].paid=0;
        if(kind==4){q[i].competition_uid=99000001;q[i].stage_index=i<108?0:12;
            q[i].reason=i<108?UEFA_AWARD_KNOWN_NOT_DUE:UEFA_AWARD_DUE;
            q[i].amount_eur=i<108?0:175000;q[i].amount_base=i<108?0:120000;
        }else {q[i].reason=UEFA_AWARD_DUE;q[i].amount_eur=1000000+i;q[i].amount_base=700000+i;}
    }return count;
}
static int write_state(const char *path,const fm08_uefa_finance2_state *s)
{
    FILE *f=fopen(path,"wb");int ok;if(!f)return 0;
    ok=fwrite(s,1,sizeof *s,f)==sizeof *s;if(fclose(f))ok=0;return ok;
}
int main(int argc,char **argv)
{
    fm08_uefa_finance2_state *s=calloc(1,sizeof *s),*copy=malloc(sizeof *copy),*loaded=malloc(sizeof *loaded);
    fm08_uefa_award2 q[234];unsigned char policy[32],facts[32],changed[32];
    int initial[234],phase[108],i,kind,cup,n,count;unsigned int events;FILE *f;mock_context ctx;
    CHECK(argc==3&&s&&copy&&loaded);memset(policy,17,32);memset(facts,34,32);memset(changed,35,32);
    for(i=0;i<234;++i)initial[i]=i+1;for(i=0;i<108;++i)phase[i]=i+1;
    CHECK(!fm08_uefa_finance2_init(s,1000540));CHECK(!s->abi);
    CHECK(fm08_uefa_finance2_init(s,sizeof *s));CHECK(fm08_uefa_finance2_valid(s,sizeof *s));
    CHECK(fm08_uefa_finance2_begin(s,sizeof *s,2007,policy,initial,234,phase,&n)&&n==1);
    CHECK(fm08_uefa_finance2_begin(s,sizeof *s,2007,policy,initial,234,phase,&n)&&n==0);
    memcpy(copy,s,sizeof *s);CHECK(!fm08_uefa_finance2_init(s,sizeof *s));CHECK(!memcmp(copy,s,sizeof *s));
    CHECK(!fm08_uefa_finance2_begin(s,sizeof *s,2008,policy,initial,233,phase,&n));CHECK(!memcmp(copy,s,sizeof *s));
    count=make_quotes(&s->years[0],UEFA_AWARD_ENTRY,0,q);
    CHECK(fm08_uefa_finance2_freeze(s,sizeof *s,2007,1,0,facts,q,count,&n)&&n==1);
    memset(&ctx,0,sizeof ctx);ctx.state=s;ctx.fail_at=3;
    CHECK(!fm08_uefa_finance2_apply(s,sizeof *s,2007,1,0,credit2,&ctx,&n)&&n==2&&ctx.credits==2);
    CHECK(fm08_uefa_finance2_valid(s,sizeof *s));
    memcpy(copy,s,sizeof *s);++q[0].amount_base;
    CHECK(!fm08_uefa_finance2_freeze(s,sizeof *s,2007,1,0,facts,q,count,&n)&&n==0);CHECK(!memcmp(copy,s,sizeof *s));
    --q[0].amount_base;CHECK(!fm08_uefa_finance2_freeze(s,sizeof *s,2007,1,0,changed,q,count,&n));CHECK(!memcmp(copy,s,sizeof *s));
    CHECK(fm08_uefa_finance2_freeze(s,sizeof *s,2007,1,0,facts,q,count,&n)&&n==0);
    ctx.fail_at=0;CHECK(fm08_uefa_finance2_apply(s,sizeof *s,2007,1,0,credit2,&ctx,&n)&&n==34);
    CHECK(fm08_uefa_finance2_apply(s,sizeof *s,2007,1,0,credit2,&ctx,&n)&&n==0&&ctx.credits==36);
    count=make_quotes(&s->years[0],4,-1,q);q[0].amount_base=1;memcpy(copy,s,sizeof *s);
    CHECK(!fm08_uefa_finance2_freeze(s,sizeof *s,2007,4,-1,facts,q,count,&n));CHECK(!memcmp(copy,s,sizeof *s));
    q[0].amount_base=0;CHECK(fm08_uefa_finance2_freeze(s,sizeof *s,2007,4,-1,facts,q,count,&n)&&n==1);
    CHECK(fm08_uefa_finance2_apply(s,sizeof *s,2007,4,-1,credit2,&ctx,&n)&&n==126);
    for(kind=1;kind<=3;++kind)for(cup=0;cup<3;++cup){
        count=make_quotes(&s->years[0],kind,cup,q);
        CHECK(fm08_uefa_finance2_freeze(s,sizeof *s,2007,kind,cup,facts,q,count,&n));
        if(kind==2&&cup==2)ctx.nested=1;
        CHECK(fm08_uefa_finance2_apply(s,sizeof *s,2007,kind,cup,credit2,&ctx,&n));
        CHECK(n==((kind==1&&cup==0)?0:36));
    }
    CHECK(!ctx.wrong&&ctx.credits==450&&ctx.income_tv==108&&ctx.income_other==342);
    CHECK(ctx.cup_credits[0]==108&&ctx.cup_credits[1]==108&&ctx.cup_credits[2]==234);
    CHECK(s->event_count==461&&s->years[0].frozen_groups==1023&&fm08_uefa_finance2_valid(s,sizeof *s));
    CHECK(write_state(argv[1],s));f=fopen(argv[1],"rb");CHECK(f!=0);
    CHECK(fread(loaded,1,sizeof *loaded,f)==sizeof *loaded);CHECK(fclose(f)==0);
    CHECK(!memcmp(s,loaded,sizeof *s)&&fm08_uefa_finance2_valid(loaded,sizeof *loaded));
    ctx.state=loaded;CHECK(fm08_uefa_finance2_apply(loaded,sizeof *loaded,2007,2,2,credit2,&ctx,&n)&&n==0&&ctx.credits==450);
    memcpy(copy,loaded,sizeof *loaded);CHECK(fm08_uefa_finance2_begin(loaded,sizeof *loaded,2008,changed,initial,233,phase,&n)&&n==1);
    CHECK(!memcmp(&copy->years[0],&loaded->years[0],sizeof copy->years[0]));
    CHECK(fm08_uefa_finance2_transition(copy,loaded,sizeof *loaded,&events)&&events==1);
    CHECK(!fm08_uefa_finance2_apply(loaded,sizeof *loaded,2007,2,2,credit2,&ctx,&n));
    CHECK(write_state(argv[2],loaded));CHECK(fm08_uefa_finance2_valid(loaded,sizeof *loaded));
    ++loaded->years[0].awards[512].amount_base;CHECK(fm08_uefa_finance2_valid(loaded,sizeof *loaded));
    CHECK(!fm08_uefa_finance2_transition(copy,loaded,sizeof *loaded,&events)&&events==0);
    // A changed frozen price is structurally still a self-contained frame;
    // continuity requires comparing prior retained state/facts, not just a
    // standalone validator. Restore the original row for the next check.
    free(loaded);free(copy);free(s);
    printf("{\"Status\":\"PASS_OWNED_X86_POLICY2_NOT_FM\",\"Bytes\":%u,\"YearBytes\":%u,\"InitialCounts\":[234,233],\"MockCredits\":450,\"TVRecipients\":108}\n",
        (unsigned int)sizeof(fm08_uefa_finance2_state),(unsigned int)sizeof(fm08_uefa_finance2_year));
    return 0;
}
