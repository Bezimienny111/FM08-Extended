#include "Fm08UefaScore.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char byte;
static int checks;
#define CHECK(x) do {++checks;if(!(x)){printf("FAIL %d line%d\n",checks,__LINE__);return 1;}}while(0)
static byte stats[16],comp[0x240],fixture[0x100],home[0x80],away[0x80],round_name[0x20],stage_objects[13][0x70];
static const void *stages[13];
static int database;
static const void *__fastcall teams(void *db,void *unused,int uid){(void)unused;if(db!=&database)return 0;return uid==1001?home:uid==1002?away:0;}
static const void *__fastcall competitions(void *db,void *unused,int uid){(void)unused;return db==&database&&uid==*(int *)(comp+0x14)?comp:0;}
static fm08_uefa_score_api api={1,&database,teams,competitions};
static void setup(int uid,int season,int stage)
{
    int i;memset(stats,0,sizeof stats);memset(comp,0,sizeof comp);memset(fixture,0,sizeof fixture);
    memset(home,0,sizeof home);memset(away,0,sizeof away);memset(round_name,0,sizeof round_name);
    *(unsigned int *)stats=0x01586E5C;*(const void **)(stats+8)=fixture;
    *(unsigned int *)comp=0x015F6D4C;*(int *)(comp+0x14)=uid;comp[0xE9]=(byte)(uid==1301394?21:22);
    *(unsigned short *)(comp+0xD8)=(unsigned short)season;comp[0xD4]=13;*(const void ***)(comp+0xD0)=stages;
    for(i=0;i<13;++i){memset(stage_objects[i],0,sizeof stage_objects[i]);stages[i]=stage_objects[i];
        *(unsigned int *)stage_objects[i]=i?0x015F6914:0x015FF21C;stage_objects[i][0x18]=(byte)i;*(const void **)(stage_objects[i]+0x30)=comp;}
    *(unsigned int *)fixture=0x0152CC74;*(const void **)(fixture+8)=comp;
    *(const void **)(fixture+0x1C)=home;*(const void **)(fixture+0x28)=away;*(int *)(home+0x14)=1001;*(int *)(away+0x14)=1002;
    *(unsigned int *)(fixture+0x38)=0x0121A5BC;*(short *)(fixture+0x3C)=200;*(unsigned short *)(fixture+0x3E)=(unsigned short)season;
    *(unsigned short *)(fixture+0x4C)=(unsigned short)season;fixture[0x68]=(byte)stage;
    memset(fixture+0x88,0xFF,12);fixture[0x88]=2;fixture[0x8E]=1;fixture[0x8D]=1;fixture[0x93]=10;
}
static int read(fm08_uefa_match_score *out){return fm08_uefa_read_match_score(stats,comp,2008,fixture[0x68],1001,1002,&api,out);}
static int refuses_unchanged(int expected)
{
    fm08_uefa_match_score out,copy;memset(&out,0xA5,sizeof out);copy=out;
    return read(&out)==expected&&!memcmp(&out,&copy,sizeof out);
}
static void *load_code(const char *path)
{
    FILE *f;long n;void *p;SIZE_T bytes;
    f=fopen(path,"rb");if(!f)return 0;if(fseek(f,0,SEEK_END)|| (n=ftell(f))<=0||n>256){fclose(f);return 0;}
    rewind(f);p=VirtualAlloc(0,(SIZE_T)n,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE);
    bytes=p?fread(p,1,(size_t)n,f):0;fclose(f);if(bytes!=(SIZE_T)n)return 0;
    if(!FlushInstructionCache(GetCurrentProcess(),p,(SIZE_T)n))return 0;return p;
}
typedef const byte *(__fastcall *native_record)(const void *,void *,char);
typedef char (__fastcall *native_goals)(const void *,void *,char,char,char);
int main(int argc,char **argv)
{
    int cup,stage,i;unsigned int uids[3]={1301394,1301396,99000001};
    fm08_uefa_match_score out;byte before[sizeof fixture];FILE *f;native_record record;native_goals goals;
    CHECK(argc==4);record=(native_record)load_code(argv[1]);goals=(native_goals)load_code(argv[2]);CHECK(record&&goals);
    for(cup=0;cup<3;++cup)for(stage=0;stage<13;++stage){
        setup((int)uids[cup],2008,stage);memcpy(before,fixture,sizeof before);
        CHECK(read(&out)==1);CHECK(out.abi==1&&out.bytes==56&&out.competition_uid==(int)uids[cup]&&out.stage==stage);
        CHECK(out.home_uid==1001&&out.away_uid==1002&&out.home_goals==2&&out.away_goals==1);
        CHECK(!out.round_name_known&&!out.round_name_uid&&out.native_date==((2008u<<16)|200u));
        CHECK(!memcmp(before,fixture,sizeof before));CHECK(record(fixture,0,0)==fixture+0x88&&record(fixture,0,1)==fixture+0x8E);
        CHECK(goals(fixture,0,0,1,0)==out.home_goals&&goals(fixture,0,1,1,0)==out.away_goals);
    }
    setup(1301394,2008,0);fixture[0x88]=fixture[0x8E]=0;fixture[0x8D]=fixture[0x93]=9;
    CHECK(read(&out)==1&&out.home_goals==0&&out.away_goals==0); // actual completed0:0
    fixture[0x8D]=3;fixture[0x93]=10;fixture[0x8B]=5;fixture[0x91]=4;
    CHECK(read(&out)==1&&out.home_goals==0&&out.away_goals==0); // shootout winner remains drawn score
    fixture[0x8A]=2;fixture[0x90]=1;CHECK(read(&out)==1&&out.home_goals==2&&out.away_goals==1);
    CHECK(goals(fixture,0,0,1,0)==2&&goals(fixture,0,1,1,0)==1); // cumulativeET, not pens5:4
    *(void **)(fixture+0x5C)=round_name;*(int *)(round_name+0x14)=164;
    CHECK(read(&out)==1&&out.round_name_known==1&&out.round_name_uid==164);*(int *)(round_name+0x14)=0;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);fixture[0x8D]=fixture[0x93]=0;CHECK(refuses_unchanged(0));
    fixture[0x8D]=0;fixture[0x93]=10;CHECK(refuses_unchanged(-1));
    for(i=0;i<256;++i)if(i!=0&&i!=1&&i!=2&&i!=3&&i!=7&&i!=9&&i!=10){fixture[0x8D]=(byte)i;CHECK(refuses_unchanged(-1));}
    setup(1301394,2008,0);*(unsigned int *)fixture=0x0152CFD0;CHECK(refuses_unchanged(0));
    *(unsigned int *)fixture=0x12345678;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);fixture[0x88]=0xFF;CHECK(refuses_unchanged(-1));fixture[0x88]=0x80;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);fixture[0x8A]=1;fixture[0x90]=2;CHECK(refuses_unchanged(-1));
    fixture[0x8A]=2;fixture[0x90]=0xFF;CHECK(refuses_unchanged(-1));fixture[0x8A]=0xFE;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);fixture[0x88]=fixture[0x8E]=127;fixture[0x8D]=fixture[0x93]=9;CHECK(read(&out)==1&&out.home_goals==127);
    for(i=1;i<=3;++i){setup(1301394,2008,0);fixture[0x6E]=(byte)i;CHECK(refuses_unchanged(-1));}
    setup(1301394,2008,0);*(unsigned int *)stats=0x01238B84;CHECK(read(&out)==1);*(unsigned int *)stats=0;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);*(short *)(fixture+0x3C)=181;CHECK(refuses_unchanged(-1));*(short *)(fixture+0x3C)=182;CHECK(read(&out)==1);
    *(short *)(fixture+0x3C)=366;CHECK(refuses_unchanged(-1));*(short *)(fixture+0x3C)=-1;CHECK(refuses_unchanged(-1));
    *(unsigned short *)(fixture+0x3E)=2009;*(short *)(fixture+0x3C)=180;CHECK(read(&out)==1);
    *(short *)(fixture+0x3C)=181;CHECK(refuses_unchanged(-1));*(unsigned short *)(fixture+0x3E)=2007;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);*(unsigned short *)(fixture+0x4C)=2007;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);*(unsigned short *)(comp+0xD8)=2007;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);*(unsigned int *)comp=0;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);comp[0xE9]=22;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);*(void **)(fixture+8)=home;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);*(void **)(fixture+0x28)=home;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);*(int *)(home+0x14)=1002;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);*(void **)(stage_objects[0]+0x30)=home;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);*(unsigned int *)stage_objects[0]=0;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);comp[0xD4]=0;CHECK(refuses_unchanged(-1));
    setup(1301394,2008,0);api.abi=2;CHECK(refuses_unchanged(-1));api.abi=1;
    CHECK(fm08_uefa_read_match_score((void *)1,comp,2008,0,1001,1002,&api,&out)==-1);
    CHECK(fm08_uefa_read_match_score(stats,comp,2008,0,1002,1001,&api,&out)==-1);
    CHECK(fm08_uefa_read_match_score(stats,comp,1899,0,1001,1002,&api,&out)==-1);
    CHECK(fm08_uefa_read_match_score(stats,comp,2008,0,1001,1002,&api,0)==-1);
    setup(1301394,2008,0);CHECK(read(&out)==1);f=fopen(argv[3],"wb");CHECK(f!=0);CHECK(fwrite(&out,1,sizeof out,f)==sizeof out);CHECK(fclose(f)==0);
    printf("PASS %d owned x86 score checks; packet56; no FM\n",checks);return 0;
}
