#include "Fm08UefaCoefficientRollover.h"
#include <string.h>
static int preloaded_float(unsigned int value)
{return !(value&0x80000000u)&&(value&0x7F800000u)!=0x7F800000u;}
static unsigned int preloaded_sum(const unsigned int *values)
{
    volatile float total=0;float value;unsigned int bits;int i;
    for(i=0;i<5;++i){memcpy(&value,values+i,4);total=(float)(total+value);}
    value=total;memcpy(&bits,&value,4);return bits;
}
int __cdecl fm08_uefa_preloaded_2007_before(const fm08_uefa_preloaded_history_row *rows,
    int count,int season,unsigned int date,int next_year)
{
    int i,j;if(!rows||count!=53||season!=2007||date!=0x07D700A5u||next_year!=2007)return 0;
    for(i=0;i<count;++i){
        if(rows[i].nation_uid<=0||rows[i].current_bits!=rows[i].previous_bits)return 0;
        for(j=0;j<i;++j)if(rows[i].nation_uid==rows[j].nation_uid)return 0;
        for(j=0;j<6;++j)if(!preloaded_float(rows[i].history_bits[j]))return 0;
        if(rows[i].current_bits!=preloaded_sum(rows[i].history_bits))return 0;
    }return 1;
}
int __cdecl fm08_uefa_preloaded_2007_after(const fm08_uefa_preloaded_history_row *before,
    const fm08_uefa_preloaded_history_row *after,int count)
{
    int i,j;if(!after||!fm08_uefa_preloaded_2007_before(before,count,2007,0x07D700A5u,2007))return 0;
    for(i=0;i<count;++i){
        if(after[i].nation_uid!=before[i].nation_uid||after[i].history_bits[5]
            ||after[i].previous_bits!=before[i].current_bits)return 0;
        for(j=0;j<5;++j)if(after[i].history_bits[j]!=before[i].history_bits[j+1])return 0;
        if(after[i].current_bits!=preloaded_sum(after[i].history_bits))return 0;
    }return 1;
}
int __cdecl fm08_uefa_preloaded_sort_rows(void **rows,int count,
    int (__cdecl *sort)(void *,void **,int),void *context)
{
    void *before[53],*shadow[53];unsigned int bits[53],value;float previous=0,current;int i,j;
    if(!rows||count!=53||!sort)return 0;
    for(i=0;i<count;++i){
        if(!rows[i])return 0;
        for(j=0;j<i;++j)if(rows[i]==rows[j])return 0;
        before[i]=shadow[i]=rows[i];memcpy(bits+i,(unsigned char *)rows[i]+0x10,4);
        if(!preloaded_float(bits[i]))return 0;
    }
    if(sort(context,shadow,count)!=1||memcmp(rows,before,sizeof before))return 0;
    for(i=0;i<count;++i){
        for(j=0;j<count&&shadow[i]!=before[j];++j){}
        if(j==count)return 0;
        memcpy(&value,(unsigned char *)shadow[i]+0x10,4);
        if(value!=bits[j])return 0;
        for(j=0;j<i;++j)if(shadow[i]==shadow[j])return 0;
        memcpy(&current,&value,4);if(i&&previous<current)return 0;previous=current;
    }
    memcpy(rows,shadow,sizeof shadow);return 1;
}
static int refuse(const fm08_uefa_coefficient_roll_api *a,int reason,void *seed,unsigned int mode)
{
    if(a&&a->log)a->log(a->context,reason,seed,mode);
    if(a&&a->hold)a->hold(a->context,reason,seed,mode);
    return reason;
}
int __cdecl fm08_uefa_coefficient_roll_decide(void *seed,unsigned int mode,const fm08_uefa_coefficient_roll_api *a)
{
    int selected,canonical;
    if(!a||a->abi!=1||!a->is_selected||!a->canonical_seed)
        return refuse(a,UEFA_COEF_ROLL_BAD_API,seed,mode);
    selected=a->is_selected(a->context);
    if(!selected)return UEFA_COEF_ROLL_DELEGATE;
    canonical=a->canonical_seed(a->context,seed);
    if(!canonical)return UEFA_COEF_ROLL_DELEGATE;
    if(selected!=1)return refuse(a,UEFA_COEF_ROLL_BAD_SELECTION,seed,mode);
    if(canonical!=1||!seed)return refuse(a,UEFA_COEF_ROLL_BAD_SEED,seed,mode);
    if(!a->initial_or_load_projection_ready||!a->closed_projection_receipt||!a->log||!a->hold)
        return refuse(a,UEFA_COEF_ROLL_BAD_API,seed,mode);
    if(mode>1)return refuse(a,UEFA_COEF_ROLL_BAD_MODE,seed,mode);
    if(mode){
        if(a->initial_or_load_projection_ready(a->context,seed)!=1)
            return refuse(a,UEFA_COEF_ROLL_MISSING_INITIAL,seed,mode);
        return UEFA_COEF_ROLL_INITIAL;
    }
    if(a->closed_projection_receipt(a->context,seed)!=1)
        return refuse(a,UEFA_COEF_ROLL_MISSING_CLOSED,seed,mode);
    return UEFA_COEF_ROLL_CLOSED;
}
int __cdecl fm08_uefa_coefficient_roll_execute(void *seed,unsigned int mode,const fm08_uefa_coefficient_roll_api *a)
{
    int result=fm08_uefa_coefficient_roll_decide(seed,mode,a);
    if(result==UEFA_COEF_ROLL_DELEGATE){
        if(!a->original)return refuse(a,UEFA_COEF_ROLL_BAD_API,seed,mode);
        a->original(seed,0,mode);
    }
    return result;
}
static void word(unsigned char *p,unsigned int value){memcpy(p,&value,4);}
int __cdecl fm08_uefa_preloaded_date_tail(unsigned char *out,unsigned int bytes,unsigned int address,
    void (__cdecl *observer)(void *),const unsigned char *prefix,const void *resume)
{
    static const unsigned char expected[7]={0x66,0x8B,0x15,0x14,0xEE,0xB1,0x01};
    unsigned char code[26]={0x9C,0x60,0xFC,0x56,0xE8,0,0,0,0,
        0x83,0xC4,4,0x61,0x9D,0,0,0,0,0,0,0,0xE9,0,0,0,0};
    if(!out||bytes!=sizeof code||!address||!observer||!resume||!prefix||memcmp(prefix,expected,7))return 0;
    word(code+5,(unsigned int)observer-(address+9));memcpy(code+14,prefix,7);
    word(code+22,(unsigned int)resume-(address+26));memcpy(out,code,sizeof code);return 1;
}
int __cdecl fm08_uefa_coefficient_roll_build_entry(unsigned char *out,unsigned int bytes,unsigned int address,
    fm08_uefa_coefficient_roll_predicate predicate,const void *trampoline)
{
    unsigned char code[UEFA_COEF_ROLL_ENTRY_BYTES]={
        0x9C,0x60,0xFC,0xFF,0x74,0x24,0x28,0x33,0xD2,0x8B,0x4C,0x24,0x1C,
        0xE8,0,0,0,0,0x83,0xF8,1,0x74,5,0x61,0x9D,0xC2,4,0,0x61,0x9D,0xE9,0,0,0,0};
    if(!out||bytes!=sizeof code||!address||!predicate||!trampoline)return 0;
    word(code+14,(unsigned int)predicate-(address+18));
    word(code+31,(unsigned int)trampoline-(address+35));
    memcpy(out,code,sizeof code);return 1;
}
int __cdecl fm08_uefa_coefficient_roll_build_trampoline(unsigned char *out,unsigned int bytes,unsigned int address,
    const unsigned char *prefix,unsigned int native_entry)
{
    static const unsigned char expected[7]={0x83,0xEC,0x10,0x8A,0x44,0x24,0x14};
    unsigned char code[UEFA_COEF_ROLL_TRAMPOLINE_BYTES];
    if(!out||bytes!=sizeof code||!address||!prefix||!native_entry||memcmp(prefix,expected,7))return 0;
    memcpy(code,expected,7);code[7]=0xE9;word(code+8,native_entry+7-(address+12));
    memcpy(out,code,sizeof code);return 1;
}
