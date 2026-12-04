/* Original match-side reputation initialization in owned storage only. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "MatchReputationInputFixture.h"
static unsigned checks,failures,parent_calls,bad_receiver;
static unsigned char match_data[0x5F2E0],fixture[0x40],team[0xC0],parent_team[0xC0],club[0x80],side[0x80];
static unsigned char team_before[sizeof team],parent_before[sizeof parent_team],side_expected[sizeof side];
static UINT_PTR club_vtable[12];
static void *home_code,*away_code,*team_code,*club_code;
static unsigned which_side;
#define CHECK(x) do{++checks;if(!(x))++failures;}while(0)
static void *__fastcall first_team(void *self,void *unused,unsigned index)
{(void)unused;++parent_calls;if(self!=club+0x64||index)++bad_receiver;return parent_team;}
__declspec(naked) static void initialize_side(void)
{
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        lea esi,match_data
        lea edi,fixture
        lea ebx,match_data
        add ebx,05F2D4h
        cmp which_side,0
        jne away
        call dword ptr home_code
        jmp done
    away:
        call dword ptr away_code
    done:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}
static unsigned char *copy_code(const unsigned char *raw,unsigned n,int tail)
{
    unsigned char *p=VirtualAlloc(NULL,n+1,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    if(!p)exit(3);memcpy(p,raw,n);if(tail)p[n]=0xC3;return p;
}
static void relocate(unsigned char *p,const relocation *r,unsigned count)
{
    unsigned i;for(i=0;i<count;++i){
        INT32 delta=(INT32)((UINT_PTR)(r[i].kind?club_code:team_code)-(UINT_PTR)(p+r[i].offset+4));
        CHECK(p[r[i].offset-1]==0xE8);memcpy(p+r[i].offset,&delta,4);
    }
}
static void seal(void *p,unsigned n)
{DWORD old;CHECK(VirtualProtect(p,n,PAGE_EXECUTE_READ,&old)!=0);CHECK(FlushInstructionCache(GetCurrentProcess(),p,n)!=0);}
static void one(int rep,int parent_rep,unsigned type,unsigned away)
{
    unsigned before;int expected=rep;which_side=away;
    memset(team,0xA7,sizeof team);memset(parent_team,0xA7,sizeof parent_team);
    memset(side,0xA7,sizeof side);memset(fixture,0xA7,sizeof fixture);memset(match_data,0xA7,sizeof match_data);
    *(short *)(team+0x70)=(short)rep;*(unsigned *)(team+0x3C)=type;*(UINT_PTR *)(team+0x38)=(UINT_PTR)club;
    *(short *)(parent_team+0x70)=(short)parent_rep;
    *(UINT_PTR *)(fixture+0x1C)=(UINT_PTR)team;*(UINT_PTR *)(fixture+0x28)=(UINT_PTR)team;
    *(UINT_PTR *)(match_data+0x5F2D4)=(UINT_PTR)side;*(UINT_PTR *)(match_data+0x5F2D8)=(UINT_PTR)side;
    memcpy(team_before,team,sizeof team);memcpy(parent_before,parent_team,sizeof parent_team);memcpy(side_expected,side,sizeof side);
    if(type&&expected<parent_rep/4)expected=parent_rep/4;
    *(short *)(side_expected+0x28)=(short)expected;before=parent_calls;
    initialize_side();
    CHECK(!memcmp(side,side_expected,sizeof side));CHECK(!memcmp(team,team_before,sizeof team));CHECK(!memcmp(parent_team,parent_before,sizeof parent_team));
    CHECK(parent_calls==before+(type?(rep<parent_rep/4?2:1):0));
}
int main(void)
{
    unsigned i,j,k;static const int edges[]={-32768,-1,0,1,1999,2000,2499,2500,4000,4500,5500,9899,9979,10000,32767};
    team_code=copy_code(team_raw,sizeof team_raw,0);club_code=copy_code(club_raw,sizeof club_raw,0);
    home_code=copy_code(home_raw,sizeof home_raw,1);away_code=copy_code(away_raw,sizeof away_raw,1);
    relocate(home_code,home_calls,sizeof home_calls/sizeof home_calls[0]);relocate(away_code,away_calls,sizeof away_calls/sizeof away_calls[0]);
    seal(team_code,sizeof team_raw);seal(club_code,sizeof club_raw);seal(home_code,sizeof home_raw+1);seal(away_code,sizeof away_raw+1);
    memset(club,0xA7,sizeof club);*(UINT_PTR *)(club+0x64)=(UINT_PTR)club_vtable;club[0x6C]=1;club_vtable[11]=(UINT_PTR)first_team;
    for(i=0;i<=10000;++i)for(j=0;j<2;++j)one((int)i,0x7FFF,0,j);
    for(i=0;i<sizeof edges/sizeof edges[0];++i)for(j=0;j<sizeof edges/sizeof edges[0];++j)for(k=1;k<=2;++k){one(edges[i],edges[j],k,0);one(edges[i],edges[j],k,1);}
    CHECK(!bad_receiver);
    printf("{\"status\":\"%s\",\"checks\":%u,\"cases\":%u,\"parent_callbacks\":%u,\"failures\":%u}\n",failures?"FAIL":"PASS_ORIGINAL_MATCH_SIDE_REPUTATION_INPUT_OWNED_NOT_SCORES",checks,20002+900,parent_calls,failures);
    VirtualFree(home_code,0,MEM_RELEASE);VirtualFree(away_code,0,MEM_RELEASE);VirtualFree(team_code,0,MEM_RELEASE);VirtualFree(club_code,0,MEM_RELEASE);
    return failures?1:0;
}
