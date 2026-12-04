#include "ReputationRankInfoBinding.h"
#include <string.h>

static int selected(int uid){return uid==1301394||uid==1301396||uid==99000001;}
static int valid(const fm08_reputation_rankinfo_binding *a)
{return a&&a->abi==1&&a->owner&&a->mode&&a->snapshot;}
int __cdecl fm08_reputation_rankinfo_binding_acquire(void *raw,const void *receiver,fm08_reputation_rankinfo_lease *s)
{
    const fm08_reputation_rankinfo_binding *a=raw;const unsigned char *comp=receiver;
    fm08_uefa_picker_binding_snapshot p={0};int mode,uid,year;
    if(!valid(a)||!s||!comp)return -1;
    mode=a->mode(a->context);if(mode!=1)return mode==0?0:-1;
    /* The caller's finally releases even if a later pointer access/callback
     * throws. No COMP byte is read before this shared lifecycle admission. */
    if(fm08_reputation_rankinfo_owner_enter(a->owner,s)!=1
        &&fm08_reputation_rankinfo_owner_enter_writer(a->owner,s)!=1)return -1;
    uid=*(const int *)(comp+0x14);
    if(!selected(uid)){
        if(fm08_reputation_rankinfo_owner_release(a->owner,s->lease)!=1)return -1;
        memset(s,0,sizeof *s);return 0;
    }
    year=*(const unsigned short *)(comp+0xD8);
    if(fm08_reputation_rankinfo_owner_select(a->owner,uid,year,s)!=1
        ||a->snapshot(a->context,uid,&p)!=1||p.epoch!=s->epoch||p.token!=s->token)return -1;
    s->current=p.current;s->archive=p.archive;return 1;
}
int __cdecl fm08_reputation_rankinfo_binding_check(void *raw,const fm08_reputation_rankinfo_lease *s)
{
    const fm08_reputation_rankinfo_binding *a=raw;fm08_uefa_picker_binding_snapshot p={0};
    if(!valid(a)||!s||!selected(s->competition_uid)||a->mode(a->context)!=1
        ||fm08_reputation_rankinfo_owner_check(a->owner,s)!=1)return 0;
    return a->snapshot(a->context,s->competition_uid,&p)==1&&p.epoch==s->epoch&&p.token==s->token
        &&p.current==s->current&&p.archive==s->archive;
}
void __cdecl fm08_reputation_rankinfo_binding_release(void *raw,unsigned __int64 cookie)
{
    const fm08_reputation_rankinfo_binding *a=raw;
    if(valid(a))(void)fm08_reputation_rankinfo_owner_release(a->owner,cookie);
}
