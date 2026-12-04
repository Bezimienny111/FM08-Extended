#include "Fm08UefaPickerView.h"
#include "Fm08UefaPickerLabels.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int checks;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);exit(1);} } while(0)
typedef struct {int calls,deny_on;} label_context;
static int __cdecl label_ready(void *raw,const void *comp,const void *stage)
{label_context *c=raw;(void)comp;(void)stage;++c->calls;return c->deny_on&&c->calls>=c->deny_on?0:1;}
static void label_checks(const fm08_uefa_picker_view *v)
{
    unsigned char names[199][28],comp[64]={0},stage[64]={0},array[16]={0};
    unsigned char saved[sizeof names],*items[199];int i,row;const void *answer,*sentinel=(const void *)1234;
    unsigned int name_vt[16]={0},array_vt[16]={0},stage_vt[16]={0};label_context c={0,0};
    fm08_uefa_picker_label_api api={1,array,name_vt,array_vt,stage_vt,comp,&c,label_ready};
    memset(names,0,sizeof names);
    for(i=0;i<199;++i){*(void **)names[i]=name_vt;*(int *)(names[i]+20)=i+1;*(int *)(names[i]+24)=i;items[i]=names[i];}
    *(void **)array=array_vt;*(void ***)(array+4)=(void **)items;*(int *)(array+8)=199;*(int *)(array+12)=200;
    *(int *)(comp+20)=v->competition_uid;*(void **)stage=stage_vt;*(void **)(stage+0x30)=comp;
    memcpy(saved,names,sizeof names);
    for(row=0;row<v->count;++row){
        const fm08_uefa_picker_row *r=&v->rows[row];unsigned char stage_before[64];
        stage[0x18]=(unsigned char)r->native_stage;memcpy(stage_before,stage,sizeof stage);c.calls=0;answer=sentinel;
        CHECK(fm08_uefa_picker_label(v,row,stage,names[r->native_name_uid-1],comp,&api,&answer)==1);
        CHECK(answer==names[r->display_name_uid-1]&&c.calls==2);
        CHECK(!memcmp(names,saved,sizeof names)&&!memcmp(stage,stage_before,sizeof stage));
    }
    row=v->count-6; /* phase0 uses new alias186 while original semantic UID145 stays */
    stage[0x18]=0;answer=sentinel;
    *(int *)(array+8)=185;
    CHECK(fm08_uefa_picker_label(v,row,stage,names[144],comp,&api,&answer)==0&&answer==sentinel);
    *(int *)(array+8)=199;
    CHECK(fm08_uefa_picker_label(v,row,stage,names[143],comp,&api,&answer)==-1&&answer==sentinel);
    CHECK(fm08_uefa_picker_label(v,row,stage,names[144],names,&api,&answer)==-1&&answer==sentinel);
    stage[0x18]=1;
    CHECK(fm08_uefa_picker_label(v,row,stage,names[144],comp,&api,&answer)==-1&&answer==sentinel);
    stage[0x18]=0;c.calls=0;c.deny_on=1;
    CHECK(fm08_uefa_picker_label(v,row,stage,names[144],comp,&api,&answer)==-1&&answer==sentinel);
    c.calls=0;c.deny_on=2;
    CHECK(fm08_uefa_picker_label(v,row,stage,names[144],comp,&api,&answer)==-1&&answer==sentinel);
    c.deny_on=0;
    *(int *)(names[186]+20)=186; /* duplicate requested alias UID */
    CHECK(fm08_uefa_picker_label(v,row,stage,names[144],comp,&api,&answer)==-1&&answer==sentinel);
    *(int *)(names[186]+20)=187;*(int *)(names[185]+24)=12;
    CHECK(fm08_uefa_picker_label(v,row,stage,names[144],comp,&api,&answer)==-1&&answer==sentinel);
    *(int *)(names[185]+24)=185;*(int *)(array+12)=198;
    CHECK(fm08_uefa_picker_label(v,row,stage,names[144],comp,&api,&answer)==-1&&answer==sentinel);
    *(int *)(array+12)=200;*(void **)names[185]=array_vt;
    CHECK(fm08_uefa_picker_label(v,row,stage,names[144],comp,&api,&answer)==-1&&answer==sentinel);
    *(void **)names[185]=name_vt;
    /* UID lookup survives an explicit registry reordering with matching actual
     * client indices. No UID-1 shortcut is valid at the serializer boundary. */
    items[185]=names[190];items[190]=names[185];*(int *)(names[185]+24)=190;*(int *)(names[190]+24)=185;
    CHECK(fm08_uefa_picker_label(v,row,stage,names[144],comp,&api,&answer)==1&&answer==names[185]);
    CHECK(*(int *)((const unsigned char *)answer+24)==190&&*(int *)(names[144]+20)==145);
}
int main(int argc,char **argv)
{
    FILE *file;int uid,n,i,j,k,mask,limit,vstage,nstage,aliases[FM08_UEFA_PICKER_MAX],native_names[FM08_UEFA_PICKER_MAX];char key[5];
    fm08_uefa_picker_input input[FM08_UEFA_PICKER_MAX],subset[FM08_UEFA_PICKER_MAX];
    fm08_uefa_picker_view view,before,bad;
    if(argc!=2)return 2;file=fopen(argv[1],"r");if(!file)return 2;
    for(k=0;k<3;++k){
        CHECK(fscanf(file,"%d%d",&uid,&n)==2);CHECK(n>0&&n<=FM08_UEFA_PICKER_MAX);
        for(i=0;i<n;++i){CHECK(fscanf(file,"%d %4s %d %d",&input[i].native_stage,key,&aliases[i],&native_names[i])==4);memcpy(input[i].key,key,5);CHECK(input[i].native_stage==i);}
        memset(&view,0xA5,sizeof view);before=view;
        CHECK(!fm08_uefa_picker_build(-1,input,n,&view)&&!memcmp(&view,&before,sizeof view));
        CHECK(!fm08_uefa_picker_build(uid,input,0,&view)&&!memcmp(&view,&before,sizeof view));
        CHECK(!fm08_uefa_picker_build(uid,input,n+1,&view)&&!memcmp(&view,&before,sizeof view));
        CHECK(fm08_uefa_picker_build(uid,input,n,&view));
        label_checks(&view);
        /* Chronological qualifiers, then phase/playoff/R16/QF/SF/final. */
        CHECK(view.rows[n-6].native_stage==0);
        for(i=0;i<6;++i)CHECK(view.rows[n-6+i].native_stage==i);
        CHECK(view.rows[n-6].display_name_uid==186&&view.rows[n-5].display_name_uid==187&&view.rows[n-4].display_name_uid==188);
        CHECK(view.rows[n-3].display_name_uid==17&&view.rows[n-2].display_name_uid==18&&view.rows[n-1].display_name_uid==20);
        for(i=1;i<n-6;++i)CHECK(view.rows[i-1].qualifying_round<=view.rows[i].qualifying_round);
        for(i=0;i<n;++i){
            for(j=0;j<i;++j)CHECK(view.rows[i].display_name_uid!=view.rows[j].display_name_uid);
            bad=view;bad.rows[i].key[0]='?';vstage=777;
            CHECK(!fm08_uefa_picker_to_native(&bad,0,&vstage)&&vstage==777);
            bad=view;bad.rows[i].path=99;
            CHECK(!fm08_uefa_picker_to_view(&bad,0,&vstage)&&vstage==777);
            bad=view;bad.rows[i].native_stage=127;
            CHECK(!fm08_uefa_picker_to_view(&bad,0,&vstage)&&vstage==777);
            bad=view;bad.rows[i].display_name_uid=0;
            CHECK(!fm08_uefa_picker_to_view(&bad,0,&vstage)&&vstage==777);
        }
        limit=1<<n;
        /* Every possible allocated-stage subset, supplied in reverse order.
         * Verify total bijection and refusal of absent native coordinates. */
        for(mask=1;mask<limit;++mask){
            for(i=n-1,j=0;i>=0;--i)if(mask&(1<<i))subset[j++]=input[i];
            CHECK(fm08_uefa_picker_build(uid,subset,j,&view));CHECK(view.count==j);
            for(i=0;i<n;++i){
                vstage=777;nstage=888;
                if(mask&(1<<i)){
                    CHECK(fm08_uefa_picker_to_view(&view,i,&vstage));
                    CHECK(fm08_uefa_picker_to_native(&view,vstage,&nstage)&&nstage==i);
                    CHECK(view.rows[vstage].display_name_uid==aliases[i]);
                    CHECK(view.rows[vstage].native_name_uid==native_names[i]);
                }else CHECK(!fm08_uefa_picker_to_view(&view,i,&vstage)&&vstage==777);
            }
            vstage=777;CHECK(!fm08_uefa_picker_to_native(&view,-1,&vstage)&&vstage==777);
            CHECK(!fm08_uefa_picker_to_native(&view,j,&vstage)&&vstage==777);
        }
        subset[0]=input[0];subset[1]=input[0];before=view;
        CHECK(!fm08_uefa_picker_build(uid,subset,2,&view)&&!memcmp(&view,&before,sizeof view));
        subset[0]=input[0];subset[0].key[0]='?';
        CHECK(!fm08_uefa_picker_build(uid,subset,1,&view)&&!memcmp(&view,&before,sizeof view));
        subset[0]=input[0];subset[0].native_stage=-1;
        CHECK(!fm08_uefa_picker_build(uid,subset,1,&view)&&!memcmp(&view,&before,sizeof view));
    }
    CHECK(fscanf(file,"%4s",key)==EOF);fclose(file);
    printf("PASS %d checks; XML-backed chronological view/inverse/subset/refusal only, no native hooks or FM runtime\n",checks);return 0;
}
