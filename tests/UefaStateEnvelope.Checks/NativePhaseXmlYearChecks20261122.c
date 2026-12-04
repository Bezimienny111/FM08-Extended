#define main qualifier_checks_main
#include "NativeQualifierXmlNumbersChecks.c"
#undef main

typedef int (__cdecl *phase_year_t)(const void *,void *,int,const fm08_uefa_private_xml_numbers_api *,int *,int *);
static phase_year_t phase_year;
static xml_cell fixture_cell;
static xml_container fixture_list;
static void *phase_fields[3];
static void phase_model(int old_year,int desired,int string)
{
    if(string){reset_string_model(old_year,desired,0);xa.destroy(&xm.matches,NULL);}
    else reset_model(old_year,desired,0);
    xm.matches.value=0;xm.matches.type=&xm.integer_descriptor;xm.matches.key=0x696E6478u;
    xm.teams.key=0x79656172u;xm.rounds.key=0x6C676678u;
    memset(&fixture_list,0,sizeof fixture_list);fixture_list.vt=xm.av;fixture_list.count=144;
    fixture_cell.value=(int)&fixture_list;fixture_cell.type=&xm.list_descriptor;fixture_cell.key=0x6C676678u;
    phase_fields[0]=&xm.teams;phase_fields[1]=&xm.matches;phase_fields[2]=&fixture_cell;
    xm.record.data=phase_fields;xm.record.count=3;target_matches=0;
    xa.integer_descriptor=&xm.integer_descriptor;
    xa.destroy=(void (__fastcall *)(void *,void *))(code+15*128);
}
static int run_year(void){return phase_year(xm.competition,&xm.stage,target_teams,&xa,&writes,&rollbacks);}
int main(int argc,char **argv)
{
    HMODULE dll;FARPROC proc;FILE *f;unsigned char raw[2048];DWORD old;int i,rc;
    CHECK(argc==3,"DLL and pinned original XML primitive fixture");
    dll=LoadLibraryA(argv[1]);CHECK(dll!=NULL,"load actual native DLL owned only");
    proc=GetProcAddress(dll,"fm08_uefa_private_phase_xml_year");CHECK(proc!=NULL,"phase year exported");memcpy(&phase_year,&proc,sizeof phase_year);
    f=fopen(argv[2],"rb");CHECK(f&&fread(raw,1,sizeof raw,f)==sizeof raw&&fclose(f)==0,"read pinned original native XML primitives");
    code=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);CHECK(code!=NULL,"owned executable buffer");memcpy(code,raw,sizeof raw);
    CHECK(VirtualProtect(code,4096,PAGE_EXECUTE_READ,&old),"readonly original code");FlushInstructionCache(GetCurrentProcess(),code,sizeof raw);
    original_find=(void *(__fastcall *)(void *,void *,unsigned int))code;
    original_assign=(void *(__fastcall *)(void *,void *,const void *))(code+4*128);
    for(i=0;i<2;i++){
        phase_model(2007,2008,i);rc=run_year();
        CHECK(rc==1&&xm.teams.value==2008&&writes==1&&!rollbacks,"refresh only selector2007 to current2008 before phase build");
        CHECK(xm.teams.type==&xm.integer_descriptor&&xm.teams.key==0x79656172u&&xm.matches.value==0
            &&fixture_cell.value==(int)&fixture_list&&fixture_list.count==144,"preserve stage index, fixture list, key and canonical integer descriptor");
        CHECK(run_year()==1&&!writes&&!rollbacks,"idempotent no repeated writes");
        if(i){CHECK(live_strings==0,"original and backup STRING released exactly once");release_model();}
        phase_model(2007,2007,i);CHECK(run_year()==1&&!writes&&!rollbacks,"first season is already correct and remains unchanged");
        if(i){CHECK(live_strings==1,"idempotent string is not converted or released");release_model();CHECK(live_strings==0,"original string remains owned correctly");}
    }
    for(i=0;i<8;i++){
        phase_model(2007,2008,0);
        if(i==0)xm.matches.value=1;
        if(i==1)xm.list.count=2;
        if(i==2)xm.teams.key=0x6E746D73u;
        if(i==3)xm.teams.type=&xm.record_descriptor;
        if(i==4)fixture_cell.type=&xm.integer_descriptor;
        if(i==5)held_fail_at=1;
        if(i==6)held_fail_at=2;
        if(i==7)target_teams=2200;
        old_model=xm;CHECK(run_year()==0&&!writes&&!rollbacks&&!memcmp(&old_model,&xm,sizeof xm),"wrong stage/list/key/type/year/held refuses with no writes");
    }
    for(i=0;i<5;i++){
        phase_model(2007,2008,1);
        if(i==0)fail_at=1;
        if(i==1)fail_at=2;
        if(i==2)throw_at=2;
        if(i==3)held_fail_at=3;
        if(i==4)held_fail_at=4;
        CHECK(run_year()==0&&string_integer(NULL,NULL,&xm.teams)==2007&&live_strings==1,"failed owning copy/assignment/held restores original year and string ownership");
        release_model();CHECK(live_strings==0,"failed mutation leaks no owned string");
    }
    phase_model(2007,2008,0);fail_at=2;rollback_fail_at=3;
    CHECK(run_year()==-1,"failed rollback requires explicit HOLD");
    printf("PASS %d phase selector year checks OWNED x86 ONLY NOT FM\n",checks);return 0;
}
