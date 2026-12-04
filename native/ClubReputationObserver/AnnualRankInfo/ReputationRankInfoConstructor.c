#include "ReputationRankInfoConstructor.h"
#include "ReputationRankInfoCalls.h"
#include <windows.h>
#include <string.h>

typedef struct {const void *self;fm08_reputation_rankinfo_lease pin;int owned,kind;} constructor_scope;
__declspec(thread) static constructor_scope frames[64];__declspec(thread) static unsigned depth;
__declspec(thread) static struct {void *manager;unsigned int args[3];constructor_scope frame;int active;} initial_year;
static fm08_reputation_rankinfo_owner *owner;static fm08_rep_original_constructor original;
static void (__cdecl *hold)(int,int);
int __cdecl fm08_reputation_rankinfo_constructor_configure(fm08_reputation_rankinfo_owner *o,fm08_rep_original_constructor ctor,void (__cdecl *stop)(int,int))
{
    if(owner||!o||o!=fm08_reputation_rankinfo_calls_owner()||!ctor||!stop)return 0;owner=o;original=ctor;hold=stop;return 1;
}
__declspec(noreturn) static void refused(void)
{if(hold)hold(-249,6);for(;;)Sleep(10);}
static int current(const void *self)
{return depth&&frames[depth-1].self==self&&fm08_reputation_rankinfo_owner_check_unpublished(owner,&frames[depth-1].pin)==1;}
int __cdecl fm08_reputation_rankinfo_constructor_clear(const void *self,unsigned int caller)
{return current(self)&&caller==(frames[depth-1].kind==1?0xD80949u:0xD64998u);}
int __cdecl fm08_reputation_rankinfo_constructor_warm(const void *self,unsigned int caller)
{return (caller==0xD6C94F||caller==0xD6C976)&&current(self);}
unsigned int __fastcall fm08_reputation_rankinfo_constructor(void *self,void *unused,unsigned int a,unsigned int b,unsigned int c)
{
    constructor_scope frame={0};unsigned int value=0;int entered;DWORD before=GetLastError(),after;(void)unused;
    if(!owner||!self||depth==64)refused();frame.self=self;frame.kind=1;
    if(depth){
        /* A nested constructor continues the already admitted old scope even
         * when another thread has begun draining it. No new admission then. */
        if(fm08_reputation_rankinfo_owner_check_unpublished(owner,&frames[depth-1].pin)!=1)refused();
        frame.pin=frames[depth-1].pin;entered=1;
    }else{
        entered=fm08_reputation_rankinfo_owner_enter_unpublished(owner,&frame.pin);
        frame.owned=entered==1;
    }
    if(entered<0)refused();
    if(!entered){SetLastError(before);return original(self,NULL,a,b,c);}
    frames[depth++]=frame;SetLastError(before);
    __try{value=original(self,NULL,a,b,c);}
    __finally{
        after=GetLastError();memset(&frames[--depth],0,sizeof frames[0]);
        if(frame.owned&&fm08_reputation_rankinfo_owner_release(owner,frame.pin.lease)!=1){SetLastError(after);refused();}
        SetLastError(after);
    }
    return value;
}
int __cdecl fm08_reputation_rankinfo_initial_year_arm(void *manager,void *receiver,unsigned int a,unsigned int b,unsigned int c)
{
    constructor_scope f={0};int uid,result;DWORD error=GetLastError();
    if(!receiver)return 0;uid=*(const int *)((const unsigned char *)receiver+0x14);
    if(uid!=1301394&&uid!=1301396&&uid!=99000001)return 0;
    if(!owner||!manager||initial_year.active||depth==64)return -1;f.self=receiver;f.kind=2;
    if(depth){
        if(fm08_reputation_rankinfo_owner_check_unpublished(owner,&frames[depth-1].pin)!=1)return -1;
        f.pin=frames[depth-1].pin;result=1;
    }else{result=fm08_reputation_rankinfo_owner_enter_unpublished(owner,&f.pin);f.owned=result==1;}
    SetLastError(error);if(result!=1)return -1;
    initial_year.manager=manager;initial_year.args[0]=a;initial_year.args[1]=b;initial_year.args[2]=c;
    initial_year.frame=f;initial_year.active=1;return 1;
}
int __cdecl fm08_reputation_rankinfo_initial_year_call(void *manager,void *comp,unsigned int a,unsigned int b,unsigned int c,
    fm08_rep_original_initial_year original_year,unsigned int *out)
{
    constructor_scope f;DWORD before=GetLastError(),after;unsigned int value=0;int valid;
    if(!initial_year.active)return 0;f=initial_year.frame;
    valid=out&&original_year&&depth<64&&manager==initial_year.manager&&comp==f.self
        &&a==initial_year.args[0]&&b==initial_year.args[1]&&c==initial_year.args[2]
        &&fm08_reputation_rankinfo_owner_check_unpublished(owner,&f.pin)==1;
    memset(&initial_year,0,sizeof initial_year);
    if(!valid){if(f.owned)(void)fm08_reputation_rankinfo_owner_release(owner,f.pin.lease);SetLastError(before);refused();}
    frames[depth++]=f;SetLastError(before);
    __try{value=original_year(manager,NULL,comp,a,b,c);}
    __finally{
        after=GetLastError();memset(&frames[--depth],0,sizeof frames[0]);
        if(f.owned&&fm08_reputation_rankinfo_owner_release(owner,f.pin.lease)!=1){SetLastError(after);refused();}
        SetLastError(after);
    }
    *out=value;return 1;
}
