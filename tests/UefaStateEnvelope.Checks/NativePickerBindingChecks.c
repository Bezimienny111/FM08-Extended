#include "Fm08UefaPickerBinding.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char byte;
static int checks;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
typedef struct {
    byte current[256],archive[256],foreign[256],array[16],names[199][28];
    byte stages[13][128],settings[13][64],rounds[13][48];
    void *stage_items[13],*round_items[13],*name_items[199];
    int vt[6],mode,calls,change_on,uid,slots;
    fm08_uefa_picker_binding_snapshot snapshot;
    fm08_uefa_picker_binding_api api;
} fixture;
static int __cdecl snapshot(void *context,int uid,fm08_uefa_picker_binding_snapshot *out)
{
    fixture *f=context;++f->calls;if(f->change_on&&f->calls>=f->change_on)++f->snapshot.epoch;
    if(uid!=f->uid)return -1;*out=f->snapshot;return f->mode;
}
static void init(fixture *f,int uid,int count,const int *native_names)
{
    int i;memset(f,0,sizeof *f);f->uid=uid;f->slots=count;f->mode=1;
    f->api.abi=1;f->api.context=f;f->api.snapshot=snapshot;
    f->api.competition_vtable=&f->vt[0];f->api.stage_array_vtable=&f->vt[1];
    f->api.league_vtable=&f->vt[2];f->api.cup_vtable=&f->vt[3];
    f->api.name_array_vtable=&f->vt[4];f->api.name_vtable=&f->vt[5];
    f->snapshot.epoch=5;f->snapshot.token=123;f->snapshot.current=f->current;f->snapshot.names=f->array;
    *(void **)f->array=&f->vt[4];*(void ***)(f->array+4)=f->name_items;
    *(int *)(f->array+8)=199;*(int *)(f->array+12)=200;
    for(i=0;i<199;++i){*(void **)f->names[i]=&f->vt[5];*(int *)(f->names[i]+20)=i+1;
        *(int *)(f->names[i]+24)=i;f->name_items[i]=f->names[i];}
    *(void **)f->current=&f->vt[0];*(int *)(f->current+20)=uid;
    *(void **)(f->current+0xCC)=&f->vt[1];*(void ***)(f->current+0xD0)=f->stage_items;
    f->current[0xD4]=(byte)count;*(unsigned short *)(f->current+0xD8)=2010;
    f->current[0xE9]=(byte)(uid==1301394?21:22);
    for(i=0;i<count;++i){
        f->stage_items[i]=f->stages[i];*(void **)f->stages[i]=i?&f->vt[3]:&f->vt[2];
        f->stages[i][0x18]=(byte)i;*(void **)(f->stages[i]+0x30)=f->current;
        if(i){*(void **)(f->stages[i]+0x34)=f->settings[i];f->settings[i][0x14]=1;
            f->round_items[i]=f->rounds[i];*(void **)(f->settings[i]+0x10)=&f->round_items[i];
            *(void **)(f->rounds[i]+0x1C)=f->names[native_names[i]-1];
        }else{*(void **)(f->stages[i]+0x3C)=f->settings[i];*(void **)(f->settings[i]+4)=f->names[native_names[i]-1];}
    }
}
static void refuse(fixture *f,const void *comp,int expected)
{
    fm08_uefa_picker_prepared p,before;memset(&p,0xA5,sizeof p);before=p;
    CHECK(fm08_uefa_picker_binding_prepare(&f->api,comp,&p)==expected);
    CHECK(!memcmp(&p,&before,sizeof p));
}
static void test(fixture *f,int uid,int n,const int *originals,const int *aliases)
{
    fm08_uefa_picker_prepared p,bad;fm08_uefa_picker_input slot;
    int i,row,mask,limit=1<<n;
    init(f,uid,n,originals);
    CHECK(fm08_uefa_picker_binding_prepare(&f->api,f->current,&p)==1);
    CHECK(fm08_uefa_picker_binding_check(&f->api,&p)==1);
    for(i=0;i<n;++i){
        CHECK(fm08_uefa_picker_slot(uid,i,&slot)&&slot.native_stage==i);
        CHECK(fm08_uefa_picker_to_view(&p.view,i,&row));
        CHECK(p.stages[row]==f->stages[i]&&p.originals[row]==f->names[originals[i]-1]
            &&p.labels[row]==f->names[aliases[i]-1]);
    }
    /* Every allocated subset; neither hidden placeholders nor sporting writes. */
    for(mask=1;mask<limit;++mask){
        for(i=0;i<n;++i)f->stage_items[i]=mask&(1<<i)?f->stages[i]:NULL;
        CHECK(fm08_uefa_picker_binding_prepare(&f->api,f->current,&p)==1);
        CHECK(fm08_uefa_picker_binding_check(&f->api,&p)==1);
    }
    for(i=0;i<n;++i)f->stage_items[i]=f->stages[i];
    CHECK(fm08_uefa_picker_binding_prepare(&f->api,f->current,&p)==1);
    for(i=0;i<n;++i){
        f->stages[i][0x18]=127;CHECK(!fm08_uefa_picker_binding_check(&f->api,&p));refuse(f,f->current,-1);f->stages[i][0x18]=(byte)i;
        *(void **)(f->stages[i]+0x30)=f->foreign;CHECK(!fm08_uefa_picker_binding_check(&f->api,&p));
        refuse(f,f->current,-1);*(void **)(f->stages[i]+0x30)=f->current;
    }
    ++f->snapshot.epoch;CHECK(!fm08_uefa_picker_binding_check(&f->api,&p));--f->snapshot.epoch;
    ++f->snapshot.token;CHECK(!fm08_uefa_picker_binding_check(&f->api,&p));--f->snapshot.token;
    bad=p;bad.native_stage_slots=200;CHECK(!fm08_uefa_picker_binding_check(&f->api,&bad));
    bad=p;bad.labels[0]=f->names[0];CHECK(!fm08_uefa_picker_binding_check(&f->api,&bad));
    f->mode=0;refuse(f,f->current,0);CHECK(!fm08_uefa_picker_binding_check(&f->api,&p));
    f->mode=-1;refuse(f,f->current,-1);f->mode=1;
    *(int *)(f->array+8)=185;refuse(f,f->current,0);*(int *)(f->array+8)=198;refuse(f,f->current,-1);
    *(int *)(f->array+8)=199;*(int *)(f->names[198]+20)=198;refuse(f,f->current,-1);*(int *)(f->names[198]+20)=199;
    *(int *)(f->names[185]+24)=0;refuse(f,f->current,-1);*(int *)(f->names[185]+24)=185;
    f->calls=0;f->change_on=2;refuse(f,f->current,-1);f->change_on=0;
    /* Correct UID with foreign pointer must not adopt or lazily load a COMP. */
    memcpy(f->foreign,f->current,sizeof f->foreign);refuse(f,f->foreign,-1);
    memcpy(f->archive,f->current,sizeof f->archive);*(unsigned short *)(f->archive+0xD8)=2009;
    f->snapshot.archive=f->archive;
    /* Live FM archive uses its own array, but every stage parent is current. */
    *(void ***)(f->current+0xD0)=NULL;f->current[0xD4]=0;
    CHECK(fm08_uefa_picker_binding_prepare(&f->api,f->archive,&p)==1);
    CHECK(p.stage_owner==f->current&&fm08_uefa_picker_binding_check(&f->api,&p));
    for(i=0;i<n;++i){
        CHECK(fm08_uefa_picker_binding_prepare_stage(&f->api,f->stages[i],&p)==1);
        CHECK(p.competition==f->archive&&p.stage_owner==f->current);
    }
    *(void **)(f->stages[0]+0x30)=f->foreign;
    refuse(f,f->archive,-1);
    CHECK(fm08_uefa_picker_binding_prepare_stage(&f->api,f->stages[0],&p)==-1);
    *(void **)(f->stages[0]+0x30)=f->current;
    for(i=0;i<n;++i)*(void **)(f->stages[i]+0x30)=f->archive;
    CHECK(fm08_uefa_picker_binding_prepare(&f->api,f->archive,&p)==1);
    CHECK(p.native_year==2009&&p.current_year==2010&&fm08_uefa_picker_binding_check(&f->api,&p));
    f->snapshot.archive=f->foreign;CHECK(!fm08_uefa_picker_binding_check(&f->api,&p));
    refuse(f,f->archive,-1);f->snapshot.archive=f->archive;
    *(unsigned short *)(f->archive+0xD8)=2010;refuse(f,f->archive,-1);
    *(unsigned short *)(f->archive+0xD8)=2009;
    /* The SI-normalized index can differ from UID-1. */
    f->name_items[185]=f->names[190];f->name_items[190]=f->names[185];
    *(int *)(f->names[185]+24)=190;*(int *)(f->names[190]+24)=185;
    CHECK(fm08_uefa_picker_binding_prepare(&f->api,f->archive,&p)==1);
    CHECK(fm08_uefa_picker_binding_check(&f->api,&p));
    *(int *)(f->foreign+20)=42;refuse(f,f->foreign,0);
    refuse(f,(const void *)1,-1);
}
int main(int argc,char **argv)
{
    FILE *file;fixture *f;int cup,uid,n,i,index,aliases[13],originals[13];char key[5];
    if(argc!=2||(file=fopen(argv[1],"r"))==NULL)return 2;
    f=calloc(1,sizeof *f);if(!f)return 2;
    for(cup=0;cup<3;++cup){
        CHECK(fscanf(file,"%d%d",&uid,&n)==2&&n>0&&n<=13);
        for(i=0;i<n;++i)CHECK(fscanf(file,"%d %4s %d %d",&index,key,&aliases[i],&originals[i])==4&&index==i);
        test(f,uid,n,originals,aliases);
    }
    fclose(file);free(f);
    printf("PASS %d checks; owned x86 native-layout prepare/check, all subsets, current/archive/epoch/name guards; no FM access or hooks\n",checks);return 0;
}
