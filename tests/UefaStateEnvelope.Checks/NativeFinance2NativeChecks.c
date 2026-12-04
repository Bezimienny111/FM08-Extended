#include "Fm08UefaFinance2Native.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char byte;
typedef struct {int kind,cup,count;byte hash[32];fm08_uefa_award2 raw[512],quoted[512];} group;
static byte comps[3][256],stages[3][13][96],teams[512][80],clubs[512][300],finances[512][8];
static void *stage_arrays[3][13];static int initial[512],phase[108],n,season,checks,pays,tv,conversions;
static int block_after,target,inside_paid;static unsigned int epoch=7;
static fm08_uefa_finance2_state *ledger;static fm08_uefa_awards2_native_batch *current_batch;
static int comp_uids[3]={1301394,1301396,99000001};
#define NEED(c) do {if(!(c)){fprintf(stderr,"check failed at line %d\n",__LINE__);exit(1);}++checks;}while(0)
static void ptr(void *p,int at,const void *v){*(const void **)((byte *)p+at)=v;}
static void integer(void *p,int at,int v){*(int *)((byte *)p+at)=v;}
static int slot(int uid){int i;for(i=0;i<n;++i)if(initial[i]==uid)return i;return -1;}
static void *__fastcall team_lookup(void *db,void *unused,int uid)
{int i=slot(uid);(void)unused;if(db!=(void *)0x1234||i<0)return 0;return teams[i];}
static void *__fastcall club_lookup(void *team,void *unused)
{int i;(void)unused;for(i=0;i<n;++i)if(team==teams[i])return clubs[i];return 0;}
static void *__cdecl resolve_comp(void *ctx,int uid)
{int c;if(ctx!=&epoch)return 0;for(c=0;c<3;++c)if(comp_uids[c]==uid)return comps[c];return 0;}
static __int64 __cdecl convert_cash(int low,int high,int from,int to)
{NEED(low>0&&high==0&&from==7&&to==0);++conversions;return (__int64)low*2;}
static void __fastcall pay_cash(void *comp,void *unused,void *team,int amount,int income,void *stage)
{
    int i,j,found=0;(void)unused;
    NEED(comp&&stage&&team&&amount>0&&(income==3||income==8));
    for(i=0;i<(int)ledger->years[0].initial_count+324;++i){
        int index=i<(int)ledger->years[0].initial_count?i:i-(int)ledger->years[0].initial_count+512;
        const fm08_uefa_award2 *r=&ledger->years[0].awards[index];
        if(r->team_uid==*(int *)((byte *)team+0x14)&&r->amount_base==amount&&r->kind==(income==8?2:inside_paid)
            &&r->competition_uid==*(int *)((byte *)comp+0x14)&&r->stage_index==((byte *)stage)[0x18]){
            NEED(r->paid==0);found=1;break;
        }
    }NEED(found);++pays;if(income==8)++tv;
    if(current_batch)NEED(!fm08_uefa_awards2_release_native(current_batch)); // cannot free an in-flight payment batch
    if(block_after&&pays==block_after){j=slot(target);NEED(j>=0);teams[j][0x40]=1;}
}
static void setup(fm08_uefa_finance_api *api)
{
    int c,s,i;memset(api,0,sizeof *api);api->abi=1;api->database=(void *)0x1234;
    api->team=team_lookup;api->club=club_lookup;api->convert=convert_cash;api->pay=pay_cash;
    api->comp_vtable=(void *)0x11110000;api->league_vtable=(void *)0x11110004;api->cup_vtable=(void *)0x11110008;
    api->finance_vtable=(void *)0x015994B4;
    for(c=0;c<3;++c){ptr(comps[c],0,api->comp_vtable);integer(comps[c],0x14,comp_uids[c]);
        ptr(comps[c],0xD0,stage_arrays[c]);comps[c][0xD4]=13;*(unsigned short *)(comps[c]+0xD8)=(unsigned short)season;comps[c][0xE9]=(byte)(c?22:21);
        for(s=0;s<13;++s){stage_arrays[c][s]=stages[c][s];ptr(stages[c][s],0,s?api->cup_vtable:api->league_vtable);
            stages[c][s][0x18]=(byte)s;stages[c][s][0x20]=(byte)(s==5?0:1);stages[c][s][0x38]=36;ptr(stages[c][s],0x30,comps[c]);}
    }
    for(i=0;i<n;++i){integer(teams[i],0x14,initial[i]);ptr(clubs[i],0x11C,finances[i]);ptr(finances[i],0,api->finance_vtable);}
    if(n)ptr(finances[0],0,(void *)0x0159865C); // legitimate pinned base-finance layout
}
static void write_packet(const char *path)
{FILE *file=fopen(path,"rb");if(file){fclose(file);NEED(0);}file=fopen(path,"wb");NEED(file!=0);NEED(fwrite(ledger,1,sizeof *ledger,file)==sizeof *ledger);NEED(!fclose(file));}
int main(int argc,char **argv)
{
    FILE *file;char magic[8];byte policy[32];int count,g,i,events,due=0,quoted_due=0,initial_conversions;
    unsigned int fx;group *groups;fm08_uefa_finance_api api;fm08_uefa_award2 *guard,*untouched;
    NEED(argc==4);file=fopen(argv[1],"rb");NEED(file!=0);
    NEED(fread(magic,1,8,file)==8&&!memcmp(magic,"UEFA2Q01",8));
    NEED(fread(&season,4,1,file)==1&&fread(&n,4,1,file)==1&&n>=108&&n<=512);
    NEED(fread(initial,4,n,file)==(size_t)n&&fread(phase,4,108,file)==108&&fread(policy,1,32,file)==32);
    NEED(fread(&count,4,1,file)==1&&count==10);groups=calloc(10,sizeof *groups);NEED(groups!=0);
    for(g=0;g<10;++g){group *r=&groups[g];
        NEED(fread(&r->kind,4,1,file)==1&&fread(&r->cup,4,1,file)==1&&fread(&r->count,4,1,file)==1);
        NEED(r->count==(g?36:n)&&r->kind==(g?1+(g-1)/3:4)&&r->cup==(g?(g-1)%3:-1));
        NEED(fread(r->hash,1,32,file)==32&&fread(r->raw,sizeof *r->raw,r->count,file)==(size_t)r->count);
        for(i=0;i<r->count;++i)if(r->raw[i].reason==1)++due;
    }NEED(fgetc(file)==EOF&&!fclose(file));setup(&api);
    ledger=calloc(1,sizeof *ledger);guard=malloc(512*sizeof *guard);untouched=malloc(512*sizeof *untouched);NEED(ledger&&guard&&untouched);
    NEED(fm08_uefa_finance2_init(ledger,sizeof *ledger));
    NEED(fm08_uefa_finance2_begin(ledger,sizeof *ledger,season,policy,initial,n,phase,&events)&&events==1);
    // A later invalid root causes zero conversions and leaves the WHOLE output
    // unchanged: preflight cannot partially quote or pay the preceding clubs.
    memset(guard,0x55,512*sizeof *guard);memcpy(untouched,guard,512*sizeof *guard);
    i=slot(groups[1].raw[35].team_uid);NEED(i>=0);teams[i][0x40]=1;
    NEED(!fm08_uefa_awards2_quote_native(&api,resolve_comp,&epoch,season,1,0,groups[1].raw,36,guard,512));
    NEED(!conversions&&!pays&&!memcmp(guard,untouched,512*sizeof *guard));teams[i][0x40]=0;
    for(g=0;g<10;++g){group *r=&groups[g];
        NEED(fm08_uefa_awards2_quote_native(&api,resolve_comp,&epoch,season,r->kind,r->cup,r->raw,r->count,r->quoted,512));
        for(i=0;i<r->count;++i){NEED(r->quoted[i].amount_base==r->raw[i].amount_eur*2);if(r->quoted[i].reason==1)++quoted_due;}
        NEED(fm08_uefa_finance2_freeze(ledger,sizeof *ledger,season,r->kind,r->cup,r->hash,r->quoted,r->count,&events)&&events==1);
    }NEED(conversions==due&&quoted_due==due&&!pays);initial_conversions=conversions;
    // TV ranks/base quotes can freeze before the final; settlement retains the
    // old end-of-final timing. No cash before that boundary in any of3cups.
    for(g=4;g<=6;++g)NEED(!fm08_uefa_awards2_prepare_native(&api,resolve_comp,&epoch,season,2,g-4,groups[g].quoted,36,&current_batch)&&!current_batch);
    for(g=0;g<3;++g)stages[g][5][0x20]=1;
    for(g=0;g<10;++g){group *r=&groups[g];
        NEED(fm08_uefa_awards2_prepare_native(&api,resolve_comp,&epoch,season,r->kind,r->cup,r->quoted,r->count,&current_batch));
        inside_paid=r->kind;
        if(g==1){block_after=pays+2;target=r->quoted[2].team_uid;
            NEED(!fm08_uefa_finance2_apply(ledger,sizeof *ledger,season,r->kind,r->cup,fm08_uefa_awards2_credit_native,current_batch,&events)&&events==2);
            NEED(fm08_uefa_finance2_valid(ledger,sizeof *ledger));write_packet(argv[2]);
            block_after=0;teams[slot(target)][0x40]=0;
            NEED(fm08_uefa_awards2_release_native(current_batch));current_batch=0;
            NEED(fm08_uefa_awards2_prepare_native(&api,resolve_comp,&epoch,season,r->kind,r->cup,r->quoted,r->count,&current_batch));
            NEED(fm08_uefa_finance2_apply(ledger,sizeof *ledger,season,r->kind,r->cup,fm08_uefa_awards2_credit_native,current_batch,&events)&&events==34);
        }else NEED(fm08_uefa_finance2_apply(ledger,sizeof *ledger,season,r->kind,r->cup,fm08_uefa_awards2_credit_native,current_batch,&events));
        fx=(unsigned int)pays;
        NEED(fm08_uefa_finance2_apply(ledger,sizeof *ledger,season,r->kind,r->cup,fm08_uefa_awards2_credit_native,current_batch,&events)&&events==0&&(unsigned int)pays==fx);
        NEED(fm08_uefa_awards2_release_native(current_batch));current_batch=0;
    }
    NEED(conversions==initial_conversions&&pays==due&&tv==108);
    NEED(fm08_uefa_finance2_valid(ledger,sizeof *ledger)&&ledger->event_count==(unsigned int)(11+due));write_packet(argv[3]);
    printf("{\"Status\":\"PASS_MANAGED_APPROVED_EUR_TO_X86_NATIVE_ABI_FX_AND_RETURNED_CREDITS_MOCK_NOT_FM\",\"Checks\":%d,\"Initial\":%d,\"Credits\":%d,\"TV\":%d,\"Conversions\":%d,\"PartialRetry\":true,\"RepricedOnResume\":false}\n",checks,n,pays,tv,conversions);
    free(untouched);free(guard);free(ledger);free(groups);return 0;
}
