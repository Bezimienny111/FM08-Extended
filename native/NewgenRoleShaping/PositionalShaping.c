#include "PositionalShaping.h"
#include <math.h>
#include <string.h>

typedef struct {fm08_newgen_private_random get;void *ctx;uint32_t calls;int failed;} stream;
static uint32_t below(stream *r,uint64_t n)
{
    uint32_t v;
    uint64_t limit=0x100000000ULL-0x100000000ULL%n;
    if(r->failed)return 0;
    do {
        if(r->calls>=8192 || !r->get(r->ctx,&v)){r->failed=1;return 0;}
        ++r->calls;
    } while((uint64_t)v>=limit);
    return (uint32_t)((uint64_t)v%n);
}
static void shuffle(unsigned char *a,uint32_t n,stream *r)
{
    uint32_t i,j;unsigned char t;
    for(i=n;i>1;--i){j=below(r,i);t=a[i-1];a[i-1]=a[j];a[j]=t;}
}
static double score(const unsigned char raw[80],const double v[80],int ca)
{
    uint32_t j,count=0;
    /* Force each model operation to binary64, including x87 temporaries.
     * Donor ties must not depend on an extended-precision register spill. */
    volatile double total=0,numerator=0,correction=0,target=30+ca/4.0,h,q,product,sum;
    for(j=0;j<80;++j){total=total+v[j];if(v[j]>0)++count;product=v[j]*raw[j];numerator=numerator+product;}
    if(total<=0 || !count)return -1;
    product=3.75*total;h=product/count;
    for(j=0;j<80;++j){product=.2*v[j];q=product*(raw[j]-target);if(q>h){sum=q-h;correction=correction+sum;}else if(q < -h){sum=q+h;correction=correction+sum;}}
    product=3.75*correction;sum=numerator+product;product=sum/total;
    return product;
}
int fm08_newgen_propose(const unsigned char raw[80],int ca,int pa,
    const unsigned char matrix[15][80],const unsigned char positions[15],
    const unsigned char importance[80],const unsigned char *natural_positions,uint32_t natural_count,
    fm08_newgen_private_random random,void *context,unsigned char output[80],fm08_newgen_shaping_result *result)
{
    double w[80]={0},v[80]={0},before,error,next_error,trial_error,target,sum=0;
    unsigned char candidate[80],trial[80],keys[80],donors[80],used[80]={0},best[80];
    uint32_t i,j,t,b,total=0,key_count=0,donor_count=0,selected,step,best_j,tie,best_tie;
    int natural=0;
    stream rng={random,context,0,0};
    if(!raw || !matrix || !positions || !importance || !natural_positions || !random || !output || !result ||
       raw==output || ca<1 || ca>pa || pa>200 || natural_count==0 || natural_count>25)return FM08_SHAPE_INVALID;
    memset(result,0,sizeof(*result));memcpy(output,raw,80);result->status=FM08_SHAPE_INVALID;
    for(i=0;i<80;++i)if((i<25 && raw[i]>20)||(i>=25 && (raw[i]<1||raw[i]>100)))return FM08_SHAPE_INVALID;
    for(i=0;i<natural_count;++i){if(natural_positions[i]>=25)return FM08_SHAPE_INVALID;if(raw[natural_positions[i]]==20)natural=1;}
    result->status=FM08_SHAPE_UNCHANGED;if(!natural)return 0;
    for(i=0;i<15;++i){
        if(positions[i]>=25){result->status=FM08_SHAPE_INVALID;return -1;}
        t=raw[positions[i]]>10?raw[positions[i]]-10:0;total+=t;
        for(j=25;j<80;++j){
            b=matrix[i][j];if(!b){if(j==50 && (raw[50]!=100||raw[51]>=100))b=5;else if(j==51 && raw[51]!=100)b=5;}
            w[j]+=t*b;
        }
    }
    for(j=25;j<80;++j){
        volatile double plus,product;
        w[j]/=total>10?total:10;plus=w[j]+1;product=w[j]*plus;
        v[j]=w[j]>1?product/2:0;sum+=v[j];
    }
    if(sum<=0)return 0;
    before=score(raw,v,ca);result->before_q=result->after_q=before;
    for(j=25;j<80;++j)if(importance[j]!=255 && importance[j]>=60 && j!=50 && j!=51 && raw[j]>=3 && raw[j]<=90 && v[j]>0)keys[key_count++]=(unsigned char)j;
    shuffle(keys,key_count,&rng);selected=1+below(&rng,2);if(selected>key_count)selected=key_count;
    if(!selected)goto unchanged;
    memcpy(candidate,raw,80);
    for(i=0;i<selected;++i)candidate[keys[i]]+=(unsigned char)(5*(1+below(&rng,2)));
    /* 255 means excluded from the role map (hidden/personality/etc), not a key.
     * Explicitly omit it from both key and donor lists. */
    for(j=25;j<80;++j)if(importance[j]<20 && j!=50 && j!=51 && raw[j]>15 && v[j]>0)donors[donor_count++]=(unsigned char)j;
    shuffle(donors,donor_count,&rng);if(donor_count>4)donor_count=4;
    error=fabs(score(candidate,v,ca)-before);
    for(step=0;step<40 && error>.01;++step){
        next_error=1e100;best_j=80;best_tie=0;
        for(i=0;i<donor_count;++i){
            j=donors[i];if(used[j]>=10 || candidate[j]<=5)continue;
            memcpy(trial,candidate,80);--trial[j];trial_error=fabs(score(trial,v,ca)-before);tie=below(&rng,0x100000000ULL);
            if(trial_error<next_error || (trial_error==next_error && (tie<best_tie || (tie==best_tie && j<best_j)))){
                next_error=trial_error;best_tie=tie;best_j=j;memcpy(best,trial,80);
            }
        }
        if(best_j==80 || next_error>=error)break;
        memcpy(candidate,best,80);error=next_error;++used[best_j];
    }
    if(rng.failed || error>.01)goto unchanged;
    target=30+ca/4.0;result->after_q=score(candidate,v,ca);result->error=fabs(result->after_q-before);
    if(fabs(result->after_q-target)>=.49)goto unchanged;
    memcpy(output,candidate,80);result->selected_count=selected;
    for(i=0;i<donor_count;++i)if(used[donors[i]])++result->donor_count;
    result->status=FM08_SHAPE_PROPOSED;result->random_calls=rng.calls;return 1;
unchanged:
    result->after_q=before;result->error=0;result->random_calls=rng.calls;return 0;
}
