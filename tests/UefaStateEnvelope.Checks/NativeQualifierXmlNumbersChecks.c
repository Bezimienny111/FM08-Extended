#include "Fm08UefaPrivateInstall.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {int value;void *type;unsigned int key;} xml_cell;
typedef struct {void **vt;void **data;int count;} xml_container;
typedef struct {
    void *iv[22],*lv[22],*rv[22],*sv[22],*cv[12],*av[12];
    void **integer_descriptor,**list_descriptor,**record_descriptor,**string_descriptor;
    xml_cell teams,matches,round,rounds;
    void *round_fields[2],*stage_fields[1],*round_records[1];
    xml_container record,stage,list;int competition[2];
} xml_model;
typedef int (__cdecl *helper_t)(const void *,void *,int,int,int,const fm08_uefa_private_xml_numbers_api *,int *,int *);
static xml_model xm,old_model;
static fm08_uefa_private_xml_numbers_api xa;
static unsigned char *code;
static helper_t helper;
static void *(__fastcall *original_find)(void *,void *,unsigned int);
static void *(__fastcall *original_assign)(void *,void *,const void *);
static int checks,assign_calls,held_calls,writes,rollbacks,fail_at,throw_at,rollback_fail_at,held_fail_at,held_mutate_at;
static int missing_teams,alias_cells,target_teams,target_matches,target_stage;
typedef struct {int value;unsigned int magic;} numeric_string;
static int live_strings,string_copies,string_releases;
static void __fastcall string_copy(void *traits,void *unused,const xml_cell *src,xml_cell *dst)
{
    numeric_string *old=(numeric_string *)src->value,*p=malloc(sizeof *p);(void)traits;(void)unused;
    if(!p||!old||old->magic!=0x713AB19u)RaiseException(0xE0004444,0,0,NULL);
    *p=*old;++live_strings;++string_copies;dst->value=(int)p;dst->type=src->type;
}
static void __fastcall string_release(void *traits,void *unused,xml_cell *cell)
{
    numeric_string *p=(numeric_string *)cell->value;(void)traits;(void)unused;
    if(p){if(p->magic!=0x713AB19u)RaiseException(0xE0004445,0,0,NULL);p->magic=0;free(p);--live_strings;++string_releases;}
    cell->value=(int)0xDEADDEADu;cell->type=NULL;
}
static int __fastcall string_integer(void *traits,void *unused,const xml_cell *cell)
{
    const numeric_string *p=(const numeric_string *)cell->value;(void)traits;(void)unused;
    if(!p||p->magic!=0x713AB19u)RaiseException(0xE0004446,0,0,NULL);return p->value;
}
#define CHECK(x,n) do{++checks;if(!(x)){printf("FAIL %s line%d resultdiagnostics %d/%d calls%d held%d\n",n,__LINE__,writes,rollbacks,assign_calls,held_calls);return 1;}}while(0)
static void *__fastcall dictionary_slot(void *raw,void *unused,int i)
{xml_container *c=raw;(void)unused;return i>=0&&i<c->count?c->data+i:NULL;}
static void *__fastcall test_find(void *raw,void *unused,unsigned int key)
{
    if(raw==&xm.record&&key==0x6E746D73u&&missing_teams)return NULL;
    if(raw==&xm.record&&key==0x6E6D6D74u&&alias_cells)return &xm.teams;
    return original_find(raw,unused,key);
}
static void *__fastcall test_assign(void *dst,void *unused,const void *src)
{
    ++assign_calls;
    if(assign_calls==fail_at||assign_calls==throw_at){
        // A failure before native assignment leaves an owning STRING intact;
        // injecting an integer payload under its descriptor would fabricate
        // an impossible destructor input rather than an assign failure.
        if(((xml_cell *)dst)->type!=&xm.string_descriptor)*(unsigned int *)dst=*(const unsigned int *)src;
        if(assign_calls==throw_at)RaiseException(0xE0001234,0,0,NULL);return NULL;}
    if(assign_calls==rollback_fail_at)return NULL;
    return original_assign(dst,unused,src);
}
static int __cdecl test_held(void *ctx,const void *comp,int stage,int teams,int matches)
{
    ++held_calls;
    if(held_calls==held_mutate_at)xm.teams.value^=1;
    return ctx==&xm&&comp==xm.competition&&stage==target_stage&&teams==target_teams&&matches==target_matches&&held_calls!=held_fail_at;
}
static void reset_model(int before_teams,int desired_teams,int stage)
{
    memset(&xm,0,sizeof xm);memset(&xa,0,sizeof xa);
    xm.iv[1]=code+8*128;xm.iv[2]=code+5*128;xm.iv[3]=code+6*128;xm.iv[7]=xm.iv[8]=code+7*128;
    xm.lv[1]=code+10*128;xm.lv[20]=code+3*128;xm.rv[1]=code+9*128;xm.rv[21]=code+3*128;
    xm.cv[10]=(void *)dictionary_slot;xm.av[11]=code+14*128;
    xm.integer_descriptor=xm.iv;xm.list_descriptor=xm.lv;xm.record_descriptor=xm.rv;
    xm.teams.value=before_teams;xm.teams.type=&xm.integer_descriptor;xm.teams.key=0x6E746D73u;
    xm.matches.value=before_teams/2;xm.matches.type=&xm.integer_descriptor;xm.matches.key=0x6E6D6D74u;
    xm.round.value=(int)&xm.record;xm.round.type=&xm.record_descriptor;
    xm.rounds.value=(int)&xm.list;xm.rounds.type=&xm.list_descriptor;xm.rounds.key=0x726E6473u;
    xm.round_fields[0]=&xm.teams;xm.round_fields[1]=&xm.matches;xm.stage_fields[0]=&xm.rounds;xm.round_records[0]=&xm.round;
    xm.record.vt=xm.cv;xm.record.data=xm.round_fields;xm.record.count=2;
    xm.stage.vt=xm.cv;xm.stage.data=xm.stage_fields;xm.stage.count=1;
    xm.list.vt=xm.av;xm.list.data=xm.round_records;xm.list.count=1;
    xm.competition[0]=1301394;xm.competition[1]=2008;
    xa.abi=1;xa.context=&xm;xa.find=test_find;
    xa.list=(void *(__fastcall *)(void *,void *))(code+128);
    xa.record=(void *(__fastcall *)(void *,void *))(code+2*128);
    xa.item=(void *(__fastcall *)(void *,void *,int))(code+14*128);
    xa.integer=(int (__fastcall *)(void *,void *))(code+12*128);xa.assign=test_assign;
    xa.list_type=xm.lv;xa.record_type=xm.rv;xa.integer_type=xm.iv;xa.held=test_held;
    target_teams=desired_teams;target_matches=desired_teams/2;target_stage=stage;
    assign_calls=held_calls=writes=rollbacks=fail_at=throw_at=rollback_fail_at=held_fail_at=held_mutate_at=missing_teams=alias_cells=0;
}
static int call_helper(void){return helper(xm.competition,&xm.stage,target_stage,target_teams,target_matches,&xa,&writes,&rollbacks);}
static void reset_string_model(int before_teams,int desired_teams,int stage)
{
    numeric_string *p,*q;reset_model(before_teams,desired_teams,stage);
    xm.sv[2]=(void *)string_release;xm.sv[3]=(void *)string_copy;xm.sv[7]=xm.sv[8]=(void *)string_integer;
    xm.string_descriptor=xm.sv;p=malloc(sizeof *p);q=malloc(sizeof *q);
    if(!p||!q)RaiseException(0xE0004447,0,0,NULL);
    p->value=before_teams;p->magic=0x713AB19u;q->value=before_teams/2;q->magic=0x713AB19u;live_strings+=2;
    xm.teams.value=(int)p;xm.matches.value=(int)q;xm.teams.type=xm.matches.type=&xm.string_descriptor;
    xa.string_type=xm.sv;xa.integer_descriptor=&xm.integer_descriptor;
    xa.destroy=(void (__fastcall *)(void *,void *))(code+15*128);
}
static void release_model(void)
{xa.destroy(&xm.teams,NULL);xa.destroy(&xm.matches,NULL);}
int main(int argc,char **argv)
{
    HMODULE dll;FARPROC proc;FILE *file;unsigned char raw[2048];DWORD old;int n,r,c,shape[4],changed=0;
    if(argc!=4)return 2;
    dll=LoadLibraryA(argv[1]);CHECK(dll!=NULL,"load actual compiled private DLL in OWNED process only");
    proc=GetProcAddress(dll,"fm08_uefa_private_qualifier_xml_numbers");CHECK(proc!=NULL,"actual exported helper present");
    memcpy(&helper,&proc,sizeof helper);
    file=fopen(argv[2],"rb");CHECK(file&&fread(raw,1,sizeof raw,file)==sizeof raw,"read pinned original XML primitives plus SHORT getter");fclose(file);
    code=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);CHECK(code!=NULL,"owned original-code buffer");memcpy(code,raw,sizeof raw);
    CHECK(VirtualProtect(code,4096,PAGE_EXECUTE_READ,&old),"original code readonly executable");FlushInstructionCache(GetCurrentProcess(),code,sizeof raw);
    original_find=(void *(__fastcall *)(void *,void *,unsigned int))code;
    original_assign=(void *(__fastcall *)(void *,void *,const void *))(code+4*128);
    for(n=2;n<=128;n+=2){reset_model(84,n,6);old_model=xm;
        CHECK(call_helper()==1&&xm.teams.value==n&&xm.matches.value==n/2,"actual DLL applies exact dynamic round count2..128");
        CHECK(writes==(n==84?0:2)&&!rollbacks&&xm.teams.type==old_model.teams.type&&xm.matches.type==old_model.matches.type
            &&xm.teams.key==old_model.teams.key&&xm.matches.key==old_model.matches.key,"same descriptor/key and exact successful write diagnostics");
        CHECK(call_helper()==1&&!writes&&!rollbacks&&assign_calls==(n==84?0:2),"already correct repeated call has zero new writes");
    }
    file=fopen(argv[3],"rb");CHECK(file!=NULL,"open actual old/new shape fixture");
    for(n=0;n<19;++n){CHECK(fread(shape,4,4,file)==4,"read each actual qualifying node shape");reset_model(shape[2],shape[3],shape[1]);xm.competition[0]=shape[0];
        CHECK(call_helper()==1&&xm.teams.value==shape[3]&&xm.matches.value==shape[3]/2,"old42/10/24/106 XML adapts actual42/10/23/104 graph");
        CHECK(writes==(shape[2]==shape[3]?0:2)&&!rollbacks,"only changed actual nodes written before native allocation");if(writes)changed++;}
    fclose(file);CHECK(changed==2,"BYE approved shape changes exactly two native round counts");
    for(c=0;c<14;++c){reset_model(84,104,12);
        if(c==0)xm.teams.type=&xm.record_descriptor;
        if(c==1)xm.list.count=2;
        if(c==2)alias_cells=1;
        if(c==3)missing_teams=1;
        if(c==4)xm.round.type=&xm.integer_descriptor;
        if(c==5)xm.rounds.type=&xm.integer_descriptor;
        if(c==6)held_fail_at=1;
        if(c==7)held_fail_at=2;
        if(c==8)xm.teams.value=-1;
        if(c==9)xm.teams.value=83;
        if(c==10)xm.matches.value=41;
        if(c==11)target_teams=23;
        if(c==12)target_matches=53;
        if(c==13)target_stage=5;
        old_model=xm;r=call_helper();CHECK(r==0&&!writes&&!rollbacks&&!assign_calls&&!memcmp(&xm,&old_model,sizeof xm),"bad type/list/alias/missing/count/held preflight refuses before all writes");
    }
    for(c=0;c<6;++c){reset_model(84,104,12);
        if(c<2)fail_at=c+1;else if(c<4)throw_at=c-1;else if(c==4)held_fail_at=3;else held_mutate_at=3;
        old_model=xm;r=call_helper();CHECK(r==0&&rollbacks==2&&!memcmp(&xm,&old_model,sizeof xm),"partial native setter/exception/final held change restores both keys and payloads");
        CHECK(xm.teams.key==0x6E746D73u&&xm.matches.key==0x6E6D6D74u&&xm.teams.value==84&&xm.matches.value==42,"rollback exact original numeric cells retained");
    }
    reset_model(84,104,12);fail_at=1;rollback_fail_at=2;
    CHECK(call_helper()==-1,"failed rollback explicitly requires production HOLD");
    for(n=2;n<=128;n+=2){reset_string_model(84,n,6);
        CHECK(call_helper()==1&&xm.teams.value==n&&xm.matches.value==n/2,"actual native assignment converts owned XML STRING pair to canonical INT");
        CHECK(writes==2&&!rollbacks&&live_strings==0&&xm.teams.type==&xm.integer_descriptor&&xm.matches.type==&xm.integer_descriptor,"backup and original strings released exactly once; keys remain");
        CHECK(xm.teams.key==0x6E746D73u&&xm.matches.key==0x6E6D6D74u&&call_helper()==1&&!writes,"converted pair is idempotent through original integer path");release_model();
    }
    for(c=0;c<7;++c){reset_string_model(84,26,6);
        if(c<2)fail_at=c+3;else if(c<4)throw_at=c+1;else if(c==4)held_fail_at=4;else if(c==5)held_fail_at=3;else held_fail_at=2;
        r=call_helper();CHECK(r==0&&live_strings==2&&xm.teams.type==&xm.string_descriptor&&xm.matches.type==&xm.string_descriptor,"failed copy/held/assignment restores owning original STRING cells without leaks");
        CHECK(string_integer(NULL,NULL,&xm.teams)==84&&string_integer(NULL,NULL,&xm.matches)==42,"rollback retains original text numeric semantics");release_model();CHECK(live_strings==0,"restored model cleanup balances all native-copy ownership");
    }
    reset_string_model(84,26,6);fail_at=1;
    CHECK(call_helper()==0&&!writes&&live_strings==2,"failed first owning backup leaves original XML untouched");release_model();CHECK(!live_strings,"first backup failure leaves no allocation leak");
    reset_string_model(84,26,6);fail_at=2;
    CHECK(call_helper()==0&&!writes&&live_strings==2,"failed second owning backup releases first copy and preserves originals");release_model();CHECK(!live_strings,"second backup failure leaves no allocation leak");
    CHECK(string_copies>0&&string_releases>string_copies,"owning STRING copies/releases exercised by actual native assignment");
    printf("PASS %d actual DLL qualifier XML integration checks SOURCE_OWNED_NOT_FM\n",checks);return 0;
}
