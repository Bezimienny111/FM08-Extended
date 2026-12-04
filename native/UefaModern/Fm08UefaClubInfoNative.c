#include "Fm08UefaClubInfo.h"
#include "Fm08UefaRuntime.h"
#include "Fm08UefaAllocationNative.h"
#include <windows.h>
#include <string.h>

typedef unsigned char byte;
static int __cdecl mode(void *ctx){(void)ctx;return fm08_uefa_allocation_native_mode();}
static const void *__cdecl team(void *ctx,void *properties)
{
    const byte *value;(void)ctx;
    /* Exactly the existing team-information context getter; no global selected
     * club, current manager or cached TEAM pointer crosses a UI request. */
    value=((const byte *(__fastcall *)(void *,void *))0x0077AF10)(properties,NULL);
    if(!value||*(const unsigned int *)value!=0x015A9E0Cu||value[0x40]
        ||*(const int *)(value+0x3C))return NULL;
    return value;
}
static int __cdecl prepare(void *ctx,const void *raw,fm08_uefa_club_info_value *out)
{
    const byte *p=raw,*club,*nation,*existing;fm08_uefa_club_info_value value={0};
    int uid,nation_uid,result;(void)ctx;
    __try{
        if(!p||!out||mode(NULL)!=1)return -1;
        uid=*(const int *)(p+0x14);
        if(uid<=0||((const void *(__fastcall *)(void *,void *,int))0x00C21640)
            ((void *)0x01B1ECD0,NULL,uid)!=p)return -1;
        club=*(const byte *const *)(p+0x38);if(!club)return -1;
        /* Verified CLUB association getter, not a guessed nation/name list. */
        if(*(const unsigned int *)(*(const byte *const *)club+0x6C)!=0x00D670C0u)return -1;
        nation=*(const byte *const *)(club+0xDC);
        if(!nation||*(const unsigned int *)nation!=0x015AA73Cu)return -1;
        nation_uid=*(const int *)(nation+0x14);
        if(*(const int *)(club+0x14)==0x5747C2)nation_uid=778; /* native Vaduz exception */
        existing=*(const byte *const *)(p+0xDC);
        if(existing){int id=*(const int *)(existing+0x14);
            if(id!=1301394&&id!=1301396&&id!=1301398&&id!=99000001)return 0;}
        result=fm08_uefa_runtime_read_club_info(uid,nation_uid,&value);
        if(result==1){value.token=*(const unsigned int *)0x01911160;if(!value.token)return -1;*out=value;}
        return result;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
static int __cdecl check(void *ctx,const fm08_uefa_club_info_value *p)
{
    fm08_uefa_club_info_value again={0};(void)ctx;
    if(!p||mode(NULL)!=1||p->token!=*(const unsigned int *)0x01911160)return 0;
    if(fm08_uefa_runtime_read_club_info(p->team,p->nation,&again)!=1)return 0;
    again.token=p->token;return !memcmp(&again,p,sizeof again);
}
static const void *__cdecl competition(void *ctx,int uid,int season)
{
    const byte *p;(void)ctx;
    p=((const byte *(__fastcall *)(void *,void *,int))0x00C21500)((void *)0x01B1ECD0,NULL,uid);
    return p&&*(const unsigned int *)p==0x015F6D4Cu&&*(const int *)(p+0x14)==uid
        &&*(const unsigned short *)(p+0xD8)==season?p:NULL;
}
int __cdecl fm08_uefa_club_info_native_configure(void)
{
    fm08_uefa_club_info_api a={0};a.abi=1;a.mode=mode;a.team=team;
    a.prepare=prepare;a.check=check;a.competition=competition;
    a.original=(fm08_club_info_getter)0x00779CF0;
    return fm08_uefa_club_info_configure(&a);
}
