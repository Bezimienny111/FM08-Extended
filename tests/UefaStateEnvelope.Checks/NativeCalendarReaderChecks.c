#include "Fm08UefaCalendarReader.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char byte;
typedef struct {const void *vt;const void **data;short count,pad,capacity,pad2;} array16;
static byte managers[2][0x5E4],comps[4][0x240],teams[108][0x30],fixtures[400][0xA0];
static array16 buckets[2][366][3],history;
static const void *day_arrays[2][366][3],*item_arrays[2][366][3][64],*history_items[2];
static int fixture_array_vt,year_array_vt,fixture_vt,past_vt,date_vt;
static fm08_uefa_runtime_full_snapshot source,original;
static fm08_uefa_calendar_api api;
static fm08_uefa_calendar_snapshot output,before;
static int checks,number,fy[400],fd[400],fc[400];
#define CHECK(v,label) do{++checks;if(!(v)){printf("FAIL %s line%d\n",label,__LINE__);return 1;}}while(0)
static void *__fastcall team_lookup(void *database,void *unused,int uid)
{int i;(void)unused;if(database!=&api)return NULL;for(i=0;i<108;++i)if(*(int *)(teams[i]+0x14)==uid)return teams[i];return NULL;}
static void *__fastcall competition_lookup(void *database,void *unused,int uid)
{int i;(void)unused;if(database!=&api)return NULL;for(i=0;i<3;++i)if(*(int *)(comps[i]+0x14)==uid)return comps[i];return NULL;}
static unsigned int memory_hash(void)
{
    const byte *parts[8]={(const byte *)managers,(const byte *)comps,(const byte *)teams,(const byte *)fixtures,
        (const byte *)buckets,(const byte *)day_arrays,(const byte *)item_arrays,(const byte *)&source};
    const unsigned int sizes[8]={sizeof managers,sizeof comps,sizeof teams,sizeof fixtures,sizeof buckets,sizeof day_arrays,sizeof item_arrays,sizeof source};
    unsigned int hash=2166136261u,i,j;for(i=0;i<8;++i)for(j=0;j<sizes[i];++j)hash=(hash^parts[i][j])*16777619u;return hash;
}
static void append(int index,int year,int day,int cat)
{
    array16 *a=&buckets[year][day][cat];a->data[a->count++]=fixtures[index];
    fy[index]=year;fd[index]=day;fc[index]=cat;
}
static void move_fixture(int index,int year,int day)
{
    array16 *a=&buckets[fy[index]][fd[index]][fc[index]];int i;
    for(i=0;i<a->count&&a->data[i]!=fixtures[index];++i){}
    if(i<a->count){for(;i<a->count-1;++i)a->data[i]=a->data[i+1];--a->count;}
    *(short *)(fixtures[index]+0x3C)=(short)day;*(unsigned short *)(fixtures[index]+0x3E)=(unsigned short)(2008+year);
    append(index,year,day,fc[index]);
}
static void reset(void)
{
    int y,d,c,slot,cup,n=0,k;static const int uids[3]={1301394,1301396,99000001};
    source=original;memset(managers,0,sizeof managers);memset(comps,0,sizeof comps);memset(teams,0,sizeof teams);
    memset(fixtures,0,sizeof fixtures);memset(buckets,0,sizeof buckets);memset(&api,0,sizeof api);
    for(y=0;y<2;++y){
        *(unsigned short *)(managers[y]+0x5CA)=(unsigned short)(2008+y);managers[y][0x5CC]=(byte)(y==0);
        for(d=0;d<366;++d){
            *(const void **)(managers[y]+d*4)=day_arrays[y][d];
            for(c=0;c<3;++c){day_arrays[y][d][c]=&buckets[y][d][c];buckets[y][d][c].vt=&fixture_array_vt;
                buckets[y][d][c].data=item_arrays[y][d][c];buckets[y][d][c].capacity=64;}
        }
    }
    history_items[0]=managers[1];history_items[1]=NULL;history.vt=&year_array_vt;history.data=history_items;
    history.count=1;history.capacity=2;*(void **)(managers[0]+0x5E0)=&history;
    api.abi=1;api.manager=managers[0];api.categories=3;api.fixture_array_vtable=&fixture_array_vt;
    api.year_array_vtable=&year_array_vt;api.fixture_vtable=&fixture_vt;api.past_fixture_vtable=&past_vt;api.short_date_vtable=&date_vt;
    api.database=&api;api.team_lookup=team_lookup;api.competition_lookup=competition_lookup;
    for(cup=0;cup<3;++cup){int games=cup==2?6:8;
        api.competitions[cup]=comps[cup];*(int *)(comps[cup]+0x14)=uids[cup];*(short *)(comps[cup]+0xD8)=2008;comps[cup][0xE9]=(byte)(cup?22:21);
        for(slot=0;slot<36;++slot)*(int *)(teams[cup*36+slot]+0x14)=source.phase.slot_uids[cup][slot];
        for(d=0;d<games;++d)for(slot=0;slot<36;++slot){
            int other=(signed char)((const byte *)&source.plans[cup])[20+d*64+slot];
            if(other<1)continue;y=(cup<2&&d>=4)?1:0;k=y?15+(d-4)*21:240+d*21;
            *(void **)fixtures[n]=n%2?&past_vt:&fixture_vt;*(void **)(fixtures[n]+8)=comps[cup];
            *(void **)(fixtures[n]+0x1C)=teams[cup*36+slot];*(void **)(fixtures[n]+0x28)=teams[cup*36+other-1];
            *(void **)(fixtures[n]+0x38)=&date_vt;*(short *)(fixtures[n]+0x3C)=(short)k;
            *(short *)(fixtures[n]+0x3E)=(short)(2008+y);*(short *)(fixtures[n]+0x4C)=2008;
            append(n,y,k,cup);++n;
        }
    }
    number=n;
    // Other competitions/stages/seasons are present in the same calendar.
    *(int *)(comps[3]+0x14)=11;*(void **)(fixtures[n]+8)=comps[3];append(n++,0,242,0);
    *(void **)(fixtures[n]+8)=comps[0];fixtures[n][0x68]=6;append(n++,0,242,0);
    *(void **)(fixtures[n]+8)=comps[0];*(short *)(fixtures[n]+0x4C)=2007;append(n,0,242,0);
}
static int result(int expected,const char *label)
{
    int actual;unsigned int hash;memset(&output,0x6A,sizeof output);memcpy(&before,&output,sizeof before);hash=memory_hash();
    actual=fm08_uefa_read_phase_calendar(&source,&api,&output,sizeof output);
    if(actual!=expected||memcmp(&output,&before,sizeof output)||memory_hash()!=hash){printf("FAIL %s expected%d actual%d output_changed%d\n",label,expected,actual,memcmp(&output,&before,sizeof output)!=0);return 0;}
    ++checks;return 1;
}
int main(int argc,char **argv)
{
    FILE *file;int i;unsigned int hash;byte *code;typedef void *(__fastcall *getter)(void *,void *,int);getter get;
    if(argc!=4){puts("usage: NativeCalendarReaderChecks full-active.bin pinned-D8FE80.bin owned-calendar-output.bin");return 2;}
    file=fopen(argv[1],"rb");CHECK(file&&fread(&original,sizeof original,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0,"read retained exact active FullABI2 source");
    reset();CHECK(number==396&&sizeof output==7936,"three native plans describe396 fixtures and explicit calendar ABI7936");
    hash=memory_hash();CHECK(fm08_uefa_read_phase_calendar(&source,&api,&output,sizeof output)==1&&output.count==396
        &&memory_hash()==hash,"complete already-loaded two-year native fixture manager yields all396 records without any native mutation");
    for(i=0;i<396;++i)CHECK(output.records[i].season==2008&&output.records[i].native_date==((unsigned int)(2008+fy[i])<<16|(unsigned int)fd[i])
        &&output.records[i].home_uid==*(int *)((byte *)*(void **)(fixtures[i]+0x1C)+0x14)
        &&output.records[i].away_uid==*(int *)((byte *)*(void **)(fixtures[i]+0x28)+0x14),"each oriented UID pair retains its own actual day/year, including archived fixtures");
    move_fixture(0,0,fd[0]+2);CHECK(fm08_uefa_read_phase_calendar(&source,&api,&output,sizeof output)==1
        &&(output.records[0].native_date&65535u)==(unsigned int)fd[0],"individual native postponement is read directly, without round-date equality or rebasing");
    file=fopen(argv[3],"wb");CHECK(file&&fwrite(&output,sizeof output,1,file)==1&&fclose(file)==0,
        "retain exact pointer-free owned calendar packet for independent managed adapter checks");
    reset();{byte swap[366*4];memcpy(swap,managers[0],sizeof swap);memcpy(managers[0],managers[1],sizeof swap);memcpy(managers[1],swap,sizeof swap);
        *(short *)(managers[0]+0x5CA)=2009;*(short *)(managers[1]+0x5CA)=2008;}
    CHECK(fm08_uefa_read_phase_calendar(&source,&api,&output,sizeof output)==1,"root calendar can already be next January while prior calendar is retained as an existing year manager");
    reset();history.count=0;CHECK(result(0,"missing next calendar year remains pending without loading files"),"missing year guard");
    reset();buckets[fy[0]][fd[0]][fc[0]].count--;CHECK(result(0,"missing fixture leaves output untouched"),"missing fixture guard");
    reset();append(0,fy[0],fd[0],fc[0]);CHECK(result(-1,"duplicate stored target fixture refuses"),"duplicate fixture guard");
    reset();*(void **)(fixtures[0]+0x28)=*(void **)(fixtures[0]+0x1C);CHECK(result(-1,"self pair refuses"),"self pair guard");
    reset();{void *home=*(void **)(fixtures[0]+0x1C);*(void **)(fixtures[0]+0x1C)=*(void **)(fixtures[0]+0x28);*(void **)(fixtures[0]+0x28)=home;}
    CHECK(result(-1,"reversed native orientation differs from full phase plan"),"orientation guard");
    reset();++*(short *)(fixtures[0]+0x3C);CHECK(result(-1,"stale bucket/date mismatch refuses"),"bucket date guard");
    reset();move_fixture(0,0,181);CHECK(result(-1,"June30 of leap-year season start refuses"),"before July guard");
    reset();move_fixture(0,1,181);CHECK(result(-1,"July1 of next common year refuses"),"after June guard");
    reset();*(short *)(fixtures[0]+0x3E)=2009;CHECK(result(-1,"wrong fixture year refuses"),"fixture year guard");
    reset();*(void **)(fixtures[0]+0x38)=NULL;CHECK(result(-1,"invalid short date object refuses"),"date vtable guard");
    reset();*(void **)fixtures[0]=NULL;CHECK(result(-1,"unknown target fixture class refuses"),"fixture vtable guard");
    reset();*(void **)(fixtures[0]+0x28)=(void *)1;CHECK(result(-1,"unresolved target TEAM refuses without dereferencing it"),"TEAM guard");
    reset();history_items[1]=managers[1];history.count=2;CHECK(result(-1,"duplicate year managers refuse"),"history uniqueness guard");
    reset();buckets[fy[0]][fd[0]][fc[0]].capacity=-1;CHECK(result(-1,"invalid native array capacity refuses"),"array capacity guard");
    reset();buckets[fy[0]][fd[0]][fc[0]].vt=NULL;CHECK(result(-1,"wrong fixture array type refuses"),"array vtable guard");
    reset();api.categories=128;CHECK(result(-1,"invalid signed category count refuses before native access"),"category bound guard");
    reset();source.annual_flags=0;CHECK(result(-1,"not yet active phase refuses"),"active full guard");
    reset();source.plans[0].plan[0]=0;CHECK(result(-1,"broken native plan refuses"),"matrix guard");
    reset();*(int *)(teams[0]+0x14)=-1;CHECK(result(-1,"canonical TEAM lookup guard refuses"),"lookup guard");
    reset();api.competitions[0]=comps[3];CHECK(result(-1,"noncanonical COMP refuses"),"canonical COMP guard");
    reset();buckets[fy[0]][fd[0]][fc[0]].data[0]=(void *)1;CHECK(result(-1,"invalid native fixture pointer fails closed through SEH"),"invalid pointer guard");
    reset();api.manager=NULL;CHECK(result(-1,"missing native manager refuses"),"manager guard");
    // Execute only the pinned side getter's tiny original code in owned memory.
    // It reads this+1C+side*0C and RET4; no globals/calls/native mutation.
    code=VirtualAlloc(NULL,4096,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);CHECK(code!=NULL,"owned getter code allocation");
    file=fopen(argv[2],"rb");CHECK(file&&fread(code,15,1,file)==1&&fgetc(file)==EOF&&fclose(file)==0,"read exact pinned getter bytes");
    get=(getter)code;CHECK(get(fixtures[0],NULL,0)==*(void **)(fixtures[0]+0x1C)
        &&get(fixtures[0],NULL,1)==*(void **)(fixtures[0]+0x28),"actual shipped D8FE80 thiscall RET4 side getter executes on owned fixture layout");
    printf("PASS %d calendar assertions STATIC/SOURCE/OWNED x86, not FM runtime\n",checks);return 0;
}
