/* Project-owned exact country-pattern search for a fixed, already validated
 * 36-slot phase plan. No game addresses or RNG implementation. Patterns encode
 * all same-country and per-opponent-country constraints before exact cover.
 * Resource exhaustion is a refusal, never a proof of sporting infeasibility.
 */
#define FM08_PATTERN_POOL 262144
#define FM08_PATTERN_BUILD_LIMIT 2000000
typedef unsigned __int64 fm08_mask;
typedef struct {
    const complg_draw_t *d;
    const compdraw_team_t *t;
    fm08_mask adjacency[36], pool[FM08_PATTERN_POOL], solution[36];
    unsigned char cost[FM08_PATTERN_POOL];
    int nation[36], need[36][6], begin[36], count[36], rotation[36];
    int min_cost[36], allow_internal;
    int nations, total, build_trials, trials, refused;
} fm08_pattern_search;
static fm08_pattern_search fm08_patterns;

static int fm08_pattern_more_than_two(fm08_mask bits)
{
    bits &= bits - 1;
    bits &= bits - 1;
    return bits != 0;
}

static void fm08_pattern_build(fm08_pattern_search *s,int nation,int pot,int next,int left,fm08_mask mask)
{
    int x,y,end;
    if(s->refused)return;
    if(!left){
        if(++pot==s->d->pots){
            int edges=0;
            if(s->allow_internal)for(y=0;y<36;++y){
                fm08_mask neighbours=s->adjacency[y]&mask;
                if(!((mask>>y)&1)){
                    if(fm08_pattern_more_than_two(neighbours))return;
                }else while(neighbours){++edges;neighbours&=neighbours-1;}
            }
            edges/=2;
            if(s->total==FM08_PATTERN_POOL){s->refused=1;return;}
            s->cost[s->total]=(unsigned char)edges;
            if(edges<s->min_cost[nation])s->min_cost[nation]=edges;
            s->pool[s->total++]=mask;
            return;
        }
        fm08_pattern_build(s,nation,pot,pot*s->d->block,s->need[nation][pot],mask);
        return;
    }
    end=(pot+1)*s->d->block;
    for(x=next;x<=end-left&&!s->refused;++x){
        fm08_mask candidate;
        if(++s->build_trials>FM08_PATTERN_BUILD_LIMIT){s->refused=1;return;}
        if(!s->allow_internal&&(s->adjacency[x]&mask))continue;
        candidate=mask|((fm08_mask)1<<x);
        for(y=0;y<36;++y)
            if(fm08_pattern_more_than_two(s->adjacency[y]&candidate)
                &&(!s->allow_internal||(!((candidate>>y)&1)
                    &&(y<=x||!s->need[nation][y/s->d->block]))))break;
        if(y==36)fm08_pattern_build(s,nation,pot,x+1,left-1,candidate);
    }
}

static int fm08_pattern_cover(fm08_pattern_search *s,fm08_mask remaining,fm08_mask occupied,int budget)
{
    int n,i,x,best=-1,best_slot=-1,least=INT_MAX,support[36]={0},lower=0;
    if(!remaining)return occupied==(((fm08_mask)1<<36)-1);
    for(n=0;n<s->nations;++n)if((remaining>>n)&1)lower+=s->min_cost[n];
    if(lower>budget)return 0;
    for(n=0;n<s->nations;++n)if((remaining>>n)&1){
        int available=0;
        for(i=0;i<s->count[n];++i){
            fm08_mask candidate=s->pool[s->begin[n]+i];
            if((candidate&occupied)||s->cost[s->begin[n]+i]>budget-lower+s->min_cost[n])continue;
            ++available;
            for(x=0;x<36;++x)support[x]+=(int)((candidate>>x)&1);
        }
        if(!available)return 0;
        if(available<least){least=available;best=n;}
    }
    /* Algorithm X: country columns AND unoccupied slot columns must each be
     * covered exactly once. A zero-support slot is an immediate dead end. */
    for(x=0;x<36;++x)if(!((occupied>>x)&1)){
        if(!support[x])return 0;
        if(support[x]<least){least=support[x];best_slot=x;}
    }
    for(n=0;n<s->nations;++n)if((remaining>>n)&1){
        if(best_slot<0&&n!=best)continue;
        for(i=0;i<s->count[n];++i){
            int at=s->begin[n]+(s->rotation[n]+i)%s->count[n];
            fm08_mask candidate=s->pool[at];
            if((candidate&occupied)||(best_slot>=0&&!((candidate>>best_slot)&1))
                ||s->cost[at]>budget-lower+s->min_cost[n])continue;
            if(++s->trials>COMPDRAW_STEP_BUDGET){s->refused=2;return 0;}
            s->solution[n]=candidate;
            if(fm08_pattern_cover(s,remaining^((fm08_mask)1<<n),occupied|candidate,budget-s->cost[at]))return 1;
            if(s->refused)return 0;
        }
    }
    return 0;
}

static int fm08_pattern_draw_mode(const complg_draw_t *d,const compdraw_team_t *t,int holder_uid,
    compdraw_rnd_t rnd,void *ctx,int *slot,int *steps,complg_log_t log,int minimal,int *pairs,int *minimum)
{
    fm08_pattern_search *s=&fm08_patterns;
    complg_draw_t effective=*d;
    int sorted[36],ord[6][9],candidate[36],i,j,k,n,p,hold=d->holder?holder_uid:0,budget=0,actual=0,found=0;
    unsigned hash=2166136261u;
    if(pairs)*pairs=0;if(minimum)*minimum=0;
    if(minimal)effective.own=d->rows;
    memset(s,0,sizeof *s);s->d=&effective;s->t=t;s->allow_internal=minimal;
    for(n=0;n<36;++n)s->min_cost[n]=INT_MAX;
    for(i=0;i<36;++i){
        for(j=0;j<i;++j)if(t[i].uid==t[j].uid)return 0;
        for(k=i;k>0&&seeds_before(t,i,sorted[k-1],hold);--k)sorted[k]=sorted[k-1];
        sorted[k]=i;
        for(j=0;j<d->rows;++j)s->adjacency[i]|=(fm08_mask)1<<plan_o(d,j,i);
    }
    if(!minimal&&!counts_ok(d,t,sorted,0,log))return 0;
    for(i=0;i<36;++i){
        int at=sorted[i];
        for(n=0;n<s->nations&&s->nation[n]!=t[at].nation;++n){}
        if(n==s->nations)s->nation[s->nations++]=t[at].nation;
        ++s->need[n][i/d->block];
    }
    for(n=0;n<s->nations;++n){
        int size=0;
        for(p=0;p<d->pots;++p)size+=s->need[n][p];
        if(!minimal&&size*d->rows>(36-size)*d->other){
            log("draw %d stage %d refused: country %d exceeds total opponent-country capacity",d->uid,d->stage,s->nation[n]);
            return 0;
        }
        s->begin[n]=s->total;
        fm08_pattern_build(s,n,0,0,s->need[n][0],0);
        s->count[n]=s->total-s->begin[n];
        if(s->refused||!s->count[n]){
            log("draw %d stage %d refused: country-pattern preparation country %d, resource %d, trials %d, patterns %d",
                d->uid,d->stage,s->nation[n],s->refused,s->build_trials,s->count[n]);
            return 0;
        }
        budget+=s->min_cost[n];
    }
    /* Same Fisher-Yates callback bounds/count as reference. The shuffle also
     * rotates the finite deterministic pattern lists; no extra RNG or retries. */
    for(p=0;p<d->pots;++p){
        memcpy(ord[p],sorted+p*d->block,(size_t)d->block*sizeof(int));
        for(k=d->block-1;k>0;--k){
            int v=rnd(ctx,k+1),tmp;
            if(v<0||v>k){log("draw %d stage %d refused: country-pattern RNG out of range",d->uid,d->stage);return 0;}
            tmp=ord[p][k];ord[p][k]=ord[p][v];ord[p][v]=tmp;
        }
        for(k=0;k<d->block;++k)hash=(hash^(unsigned)t[ord[p][k]].uid)*16777619u;
    }
    for(n=0;n<s->nations;++n){
        hash=(hash^(unsigned)s->nation[n])*16777619u;
        s->rotation[n]=(int)(hash%(unsigned)s->count[n]);
    }
    /* Sum of independent country-pattern minima is a proven lower bound.
     * Exhaust each smaller exact-cover budget before increasing it. A resource
     * refusal NEVER authorises a larger budget or claims minimality. RNG is
     * sampled once above; increasing a search budget does not reroll anything. */
    for(;;){
        if(fm08_pattern_cover(s,((fm08_mask)1<<s->nations)-1,0,budget)){found=1;break;}
        if(!minimal||s->refused||budget>=18*d->rows)break;
        ++budget;
    }
    if(s->refused||!found){
        if(steps)*steps=s->trials>COMPDRAW_STEP_BUDGET?COMPDRAW_STEP_BUDGET:s->trials;
        log("draw %d stage %d refused: country-pattern cover resource %d, trials %d, preparation %d",
            d->uid,d->stage,s->refused,s->trials,s->build_trials);
        return 0;
    }
    for(i=0;i<36;++i)candidate[i]=-1;
    for(p=0;p<d->pots;++p)for(k=0;k<d->block;++k){
        int at=ord[p][k];
        for(n=0;n<s->nations&&s->nation[n]!=t[at].nation;++n){}
        if(n==s->nations)return 0;
        for(i=p*d->block;i<(p+1)*d->block;++i)
            if(candidate[i]<0&&((s->solution[n]>>i)&1))break;
        if(i==(p+1)*d->block)return 0;
        candidate[i]=at;
    }
    if(!compdraw_verify(&effective,t,36,holder_uid,candidate,log))return 0;
    for(i=0;i<36;++i)for(j=0;j<d->rows;++j)
        if(plan_o(d,j,i)>i&&t[candidate[i]].nation==t[candidate[plan_o(d,j,i)]].nation)++actual;
    if(actual!=budget)return 0;
    memcpy(slot,candidate,sizeof candidate);
    if(steps)*steps=s->trials;
    if(pairs)*pairs=actual;if(minimum)*minimum=budget;
    if(actual)log("draw %d stage %d EXCEPTION minimal same-association pairs=%d; all lower budgets disproved, entrants/pots unchanged",
        d->uid,d->stage,actual);
    log("draw %d stage %d country-pattern verified: preparation %d, patterns %d, cover trials %d",
        d->uid,d->stage,s->build_trials,s->total,s->trials);
    return 1;
}

static int fm08_pattern_draw(const complg_draw_t *d,const compdraw_team_t *t,int holder_uid,
    compdraw_rnd_t rnd,void *ctx,int *slot,int *steps,complg_log_t log)
{return fm08_pattern_draw_mode(d,t,holder_uid,rnd,ctx,slot,steps,log,0,NULL,NULL);}

/* SOURCE/OWNED kernel only until explicitly wired, versioned and persisted by
 * the private owner and managed save validator. Existing runtime stays strict. */
int fm08_uefa_pattern_draw_minimal(const complg_draw_t *d,const compdraw_team_t *t,int n,int holder_uid,
    compdraw_rnd_t rnd,void *ctx,int *slot,int *steps,complg_log_t log,int *pairs,int *minimum)
{
    if(!d||!t||!rnd||!slot||!log||!pairs||!minimum||n!=36||d->slots!=36||d->groups!=1
        ||d->own!=0||d->other!=2||d->pots<1||d->pots>6||d->block>9||!compdraw_check(d,log))return 0;
    return fm08_pattern_draw_mode(d,t,holder_uid,rnd,ctx,slot,steps,log,1,pairs,minimum);
}

int compdraw_run(const complg_draw_t *d,const compdraw_team_t *t,int n,int holder_uid,
    compdraw_rnd_t rnd,void *ctx,int *slot,int *steps,complg_log_t log)
{
    if(steps)*steps=0;
    if(!d||!t||!rnd||!slot||!log||!compdraw_check(d,log))return 0;
    /* Dispatch is before RNG. Never fall back after any attempted pattern draw. */
    if(n!=36||d->slots!=36||d->groups!=1||d->own!=0||d->other!=2
        ||d->pots<1||d->pots>6||d->block>9)
        return fm08_uefa_reference_search(d,t,n,holder_uid,rnd,ctx,slot,steps,log);
    return fm08_pattern_draw(d,t,holder_uid,rnd,ctx,slot,steps,log);
}
