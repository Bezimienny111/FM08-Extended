#include "Fm08UefaSuperCupBinding.h"
#include <windows.h>
static fm08_uefa_supercup_api api;
typedef struct {const void *comp;fm08_uefa_supercup_binding binding;unsigned int adds;} scope;
__declspec(thread) static scope *active;
volatile long fm08_uefa_supercup_events[8];
static void fail(int reason)
{InterlockedIncrement(&fm08_uefa_supercup_events[7]);api.failure(api.context,reason);}
int __cdecl fm08_uefa_supercup_configure(const fm08_uefa_supercup_api *a)
{
    if(!a||a->abi!=1||!a->prepare||!a->check||!a->build||!a->add||!a->inspect||!a->refresh||!a->failure)return 0;
    api=*a;return 1;
}
void __fastcall fm08_uefa_supercup_build(void *comp,void *unused)
{
    scope s={0},*old=active;int result;(void)unused;
    if(!api.abi)return;
    s.comp=comp;result=api.prepare(api.context,comp,&s.binding);
    if(result<0){fail(-141);return;}
    if(!result){active=NULL;__try {api.build(comp,NULL);} __finally {active=old;}return;}
    if(!api.check(api.context,comp,&s.binding)){fail(-142);return;}
    InterlockedIncrement(&fm08_uefa_supercup_events[0]);active=&s;
    __try {api.build(comp,NULL);} __finally {active=old;}
    if(s.adds!=3u||!api.check(api.context,comp,&s.binding)
        ||api.inspect(api.context,comp,&s.binding)!=1){fail(-143);return;}
    InterlockedIncrement(&fm08_uefa_supercup_events[1]);
}
static unsigned int add(void *array,const void **slot,unsigned int bit)
{
    scope *s=active;const void *old;unsigned int result=0;
    if(!s)return api.add(array,NULL,slot);
    if(!slot||(s->adds&bit)||!api.check(api.context,s->comp,&s->binding)){fail(-144);return 0;}
    old=*slot;*slot=bit==1?s->binding.europe:s->binding.champions;
    __try {result=api.add(array,NULL,slot);} __finally {*slot=old;}
    s->adds|=bit;InterlockedIncrement(&fm08_uefa_supercup_events[2]);return result;
}
unsigned int __fastcall fm08_uefa_supercup_add_europe(void *a,void *unused,const void **p)
{(void)unused;return add(a,p,1);}
unsigned int __fastcall fm08_uefa_supercup_add_champions(void *a,void *unused,const void **p)
{(void)unused;return add(a,p,2);}
int __cdecl fm08_uefa_supercup_sync(void *comp)
{
    fm08_uefa_supercup_binding b={0};int r;
    if(!api.abi||active)return 0;
    r=api.prepare(api.context,comp,&b);if(r<0){fail(-145);return -1;}if(!r)return 0;
    if(!api.check(api.context,comp,&b)){fail(-146);return -1;}
    r=api.inspect(api.context,comp,&b);
    if(r==1||r==2){InterlockedIncrement(&fm08_uefa_supercup_events[r==1?4:5]);return 0;}
    if(r<0||api.refresh(api.context,comp,&b)!=1||!api.check(api.context,comp,&b)
        ||api.inspect(api.context,comp,&b)!=1){fail(-147);return -1;}
    InterlockedIncrement(&fm08_uefa_supercup_events[3]);return 1;
}
