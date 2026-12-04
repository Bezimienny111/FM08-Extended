// Owned x86: actual DLL participant registration, no FM process access.
#include "Fm08UefaHost.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char byte;
typedef struct {const void *vt;void **data;short count,pad,capacity,pad2;} list;
typedef int (__cdecl *register_fn)(void *,void *,void *,uefa_team_lookup,uefa_register_stats);
static byte comp[0x240],stats[0x80],teams[128][0x74],rows[128][0x30];
static void *field_teams[128],*row_pointers[128];static list field;
static int db,checks,calls,bad_args,callback_mode;static unsigned int before_points;
#define CHECK(v,n) do{++checks;if(!(v)){printf("FAIL %s line%d\n",n,__LINE__);return 1;}}while(0)
static void *__fastcall lookup(void *database,void *unused,int uid)
{(void)unused;return database==&db&&uid>=1000&&uid<1128?teams[uid-1000]:NULL;}
static void __fastcall add_stats(void *receiver,void *unused,void *raw,int a,int b,int c)
{
    list *input=raw,*output=(list *)(stats+0x2C);int i,j;(void)unused;++calls;
    if(receiver!=comp||a!=-1||b!=-1||c!=-1||(unsigned int)input->vt!=0x012A9858u){bad_args=1;return;}
    if(callback_mode==1)return;
    *(unsigned int *)stats=0x015F040C;*(void **)(stats+8)=comp;*(void **)(comp+0xE0)=stats;
    output->vt=(void *)0x015F0310;output->data=row_pointers;output->capacity=128;
    for(i=0;i<input->count;++i){
        for(j=0;j<output->count;++j)if(*(void **)rows[j]==input->data[i]){bad_args=2;return;}
        j=output->count;*(void **)rows[j]=input->data[i];*(unsigned int *)(rows[j]+0x14)=10000u+(unsigned int)j;
        row_pointers[j]=rows[j];++output->count;
        if(callback_mode==2)return;
    }
}
static void reset(int uid,int n)
{
    int i;memset(comp,0,sizeof comp);memset(stats,0,sizeof stats);memset(rows,0,sizeof rows);
    memset(&field,0,sizeof field);memset(row_pointers,0,sizeof row_pointers);calls=bad_args=callback_mode=0;
    *(unsigned int *)comp=0x015F6D4C;*(int *)(comp+0x14)=uid;comp[0xE9]=(byte)(uid==1301394?21:22);
    field.vt=(void *)0x012A9858;field.data=field_teams;field.count=(short)n;field.capacity=128;
    for(i=0;i<128;++i){*(int *)(teams[i]+0x14)=1000+i;field_teams[i]=teams[i];}
}
int main(int argc,char **argv)
{
    HMODULE dll;register_fn run;list *output;int c,i;byte saved[sizeof rows];
    static const int cups[3]={1301394,1301396,99000001};
    if(argc!=2||(dll=LoadLibraryA(argv[1]))==NULL)return 2;
    run=(register_fn)GetProcAddress(dll,"fm08_uefa_register_entrant_stats");CHECK(run!=NULL,"actual DLL export");
    for(c=0;c<3;++c){reset(cups[c],26);
        CHECK(run(comp,&field,&db,lookup,add_stats)==1&&calls==1&&!bad_args,"all3 cups create real participant membership via exact RET16 callback");
        output=(list *)(stats+0x2C);CHECK(output->count==26,"26 unique native rows");memcpy(saved,rows,sizeof rows);
        CHECK(run(comp,&field,&db,lookup,add_stats)==2&&calls==1&&!memcmp(rows,saved,sizeof rows),"repeat does not call native initializer or reset statistics");
        field.count=40;before_points=*(unsigned int *)(rows[0]+0x14);
        CHECK(run(comp,&field,&db,lookup,add_stats)==1&&calls==2&&!bad_args&&output->count==40,"later round appends only new participants");
        CHECK(before_points==*(unsigned int *)(rows[0]+0x14)&&!memcmp(rows,saved,26*sizeof rows[0]),"earlier rows and sporting counters unchanged");
        for(i=0;i<40;++i)CHECK(*(void **)rows[i]==teams[i],"participant order and identities retained");
    }
    reset(1301394,128);CHECK(run(comp,&field,&db,lookup,add_stats)==1&&calls==1&&!bad_args,"maximum128 field");
    reset(1301394,2);CHECK(run(comp,&field,&db,lookup,add_stats)==1,"minimum pair field");
    reset(1301394,26);field_teams[7]=field_teams[0];CHECK(!run(comp,&field,&db,lookup,add_stats)&&!calls,"duplicate field before write");
    reset(1301394,26);field_teams[7]=NULL;CHECK(!run(comp,&field,&db,lookup,add_stats)&&!calls,"null TEAM before write");
    reset(1301394,26);*(int *)(teams[7]+0x14)=999;CHECK(!run(comp,&field,&db,lookup,add_stats)&&!calls,"noncanonical TEAM before write");
    reset(1301394,26);field.vt=NULL;CHECK(!run(comp,&field,&db,lookup,add_stats)&&!calls,"wrong list type");
    reset(1301394,26);field.capacity=2;CHECK(!run(comp,&field,&db,lookup,add_stats)&&!calls,"invalid field capacity");
    reset(1301398,26);CHECK(!run(comp,&field,&db,lookup,add_stats)&&!calls,"Intertoto excluded");
    reset(1301394,26);comp[0xE9]=22;CHECK(!run(comp,&field,&db,lookup,add_stats)&&!calls,"wrong native kind");
    reset(1301394,26);callback_mode=1;CHECK(!run(comp,&field,&db,lookup,add_stats)&&calls==1,"failed native publication refuses");
    reset(1301394,26);callback_mode=2;CHECK(!run(comp,&field,&db,lookup,add_stats)&&calls==1,"partial publication explicitly refuses for caller hold");
    reset(1301394,26);CHECK(run(comp,&field,&db,lookup,add_stats)==1,"prepare corrupt before");output=(list *)(stats+0x2C);
    output->data[1]=output->data[0];calls=0;CHECK(!run(comp,&field,&db,lookup,add_stats)&&!calls,"existing duplicate rows refuse before native mutation");
    printf("PASS %d actual DLL entrant stats assertions OWNED_X86_NOT_FM\n",checks);return 0;
}
