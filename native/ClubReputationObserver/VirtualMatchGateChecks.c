#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "VirtualMatchGateFixture.h"
static unsigned checks,failures,gets,workers,misses,wrong_receiver;
static unsigned char team[0xC0],people[512][0x110],match[0x5FC58],expected_match[0x5FC58];
static UINT_PTR list_vtable[12],person_vtables[2][126],match_vtable[6];
static int vb[2][2]={{-4,0xDC},{-4,40}};
static unsigned count;
static void check(int ok){++checks;if(!ok)++failures;}
static void *__fastcall get_person(void *self,void *unused,unsigned index)
{(void)unused;++gets;if(self!=team+0xB0||index>=count){++wrong_receiver;return NULL;}return people[index];}
static unsigned __fastcall quick_worker(void *self,void *unused)
{(void)unused;++workers;if(self!=match)++wrong_receiver;return 0xDEADBEEFu;}
static void *code(const unsigned char *raw,unsigned bytes,const unsigned char *tail,unsigned tail_bytes,UINT_PTR jump)
{
    unsigned char *p;DWORD old;
    p=(unsigned char *)VirtualAlloc(NULL,bytes+tail_bytes,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if(!p)exit(3);memcpy(p,raw,bytes);if(tail_bytes)memcpy(p+bytes,tail,tail_bytes);
    if(jump){int delta=(int)(jump-(UINT_PTR)(p+bytes));check(p[bytes-5]==0xE9);memcpy(p+bytes-4,&delta,4);}
    check(VirtualProtect(p,bytes+tail_bytes,PAGE_EXECUTE_READ,&old)!=0);
    check(FlushInstructionCache(GetCurrentProcess(),p,bytes+tail_bytes)!=0);return p;
}
typedef short (__fastcall *count_fn)(void *,void *);
typedef int (__fastcall *dispatch_fn)(void *,void *,unsigned,unsigned,unsigned,unsigned,unsigned);
int main(void)
{
    /* The detailed branch is only a local marker,never a substitute match engine. */
    unsigned char detail[]={0xFF,0x05,0,0,0,0,0xB8,2,0,0,0,0x5E,0x83,0xC4,0x70,0xC2,0x14,0};
    unsigned char before[sizeof team],expected[sizeof team];unsigned i,j,virt,full,offset,prior,want,flag,mask;
    count_fn counter;dispatch_fn dispatch;void *truth,*falsity,*thunk;
    {UINT_PTR p=(UINT_PTR)&misses;memcpy(detail+2,&p,4);}
    counter=(count_fn)code(counter_raw,sizeof counter_raw,NULL,0,0);
    truth=code(true_raw,sizeof true_raw,NULL,0,0);falsity=code(false_raw,sizeof false_raw,NULL,0,0);
    thunk=code(virtual_thunk_raw,sizeof virtual_thunk_raw,NULL,0,(UINT_PTR)truth);
    dispatch=(dispatch_fn)code(dispatch_raw,sizeof dispatch_raw,detail,sizeof detail,0);
    list_vtable[11]=(UINT_PTR)get_person;person_vtables[0][125]=(UINT_PTR)falsity;person_vtables[1][125]=(UINT_PTR)thunk;
    match_vtable[5]=(UINT_PTR)quick_worker;
    for(i=0;i<sizeof roster_cases/sizeof roster_cases[0];++i){
        const roster_case *r=&roster_cases[i];count=r->count;full=virt=0;
        memset(team,0xA7,sizeof team);*(UINT_PTR *)(team+0xB0)=(UINT_PTR)list_vtable;*(short *)(team+0xB8)=(short)count;team[0xA0]=0xFF;
        for(j=0;j<count;++j){
            unsigned v=r->virtual_flags[j];check(v<=1);virt+=v;full+=!v;
            memset(people[j],0xA7,sizeof people[j]);*(UINT_PTR *)(people[j]+4)=(UINT_PTR)vb[v];offset=(unsigned)vb[v][1]+4;
            *(UINT_PTR *)(people[j]+offset)=(UINT_PTR)person_vtables[v];*(unsigned *)(people[j]+offset-4)=offset;
        }
        memcpy(before,team,sizeof team);memcpy(expected,team,sizeof team);expected[0xA0]=(unsigned char)virt;prior=gets;
        check(counter(team,NULL)==(short)full);check(gets==prior+count);check(!memcmp(team,expected,sizeof team));
        prior=gets;check(counter(team,NULL)==(short)full);check(gets==prior);check(!memcmp(team,expected,sizeof team));
        team[0xA0]=0xFF;prior=gets;check(counter(team,NULL)==(short)full);check(gets==prior+count);
        check(before[0xA0]==0xFF&&full+virt==count);
    }
    for(flag=0;flag<256;++flag)for(mask=0;mask<16;++mask){
        memset(match,0xA7,sizeof match);*(UINT_PTR *)match=(UINT_PTR)match_vtable;match[0x5F232]=(unsigned char)flag;match[0x5FC54]=(unsigned char)mask;
        memcpy(expected_match,match,sizeof match);want=(flag||(mask&12))?0:2;
        expected_match[0x5F22C]=(unsigned char)(want==0);prior=workers;j=misses;
        check(dispatch(match,NULL,0x12345678,0xABCDE001,0xABCDE002,0xABCDE003,0xABCDE004)==(int)want);
        check(workers==prior+(flag!=0));check(misses==j+(want==2));check(!memcmp(match,expected_match,sizeof match));
    }
    check(!wrong_receiver);
    printf("{\"status\":\"%s\",\"checks\":%u,\"actual_rosters\":%u,\"dispatch_cases\":4096,\"quick_callbacks\":%u,\"detail_markers\":%u,\"failures\":%u}\n",
        failures?"FAIL":"PASS_ORIGINAL_X86_NONVIRTUAL_COUNT_AND_QUICK_DISPATCH_PREFIX_OWNED_NOT_SCORES",checks,
        (unsigned)(sizeof roster_cases/sizeof roster_cases[0]),workers,misses,failures);
    VirtualFree((void *)counter,0,MEM_RELEASE);VirtualFree(truth,0,MEM_RELEASE);VirtualFree(falsity,0,MEM_RELEASE);VirtualFree(thunk,0,MEM_RELEASE);VirtualFree((void *)dispatch,0,MEM_RELEASE);
    return failures?1:0;
}
