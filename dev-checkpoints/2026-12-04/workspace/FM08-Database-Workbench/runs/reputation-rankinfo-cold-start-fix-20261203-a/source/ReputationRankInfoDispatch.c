#include "ReputationRankInfoDispatch.h"
#include "ReputationRankInfoConstructor.h"
#include <windows.h>
#include <intrin.h>
#pragma intrinsic(_ReturnAddress)

static fm08_reputation_rankinfo_dispatch_api native;
static fm08_reputation_rankinfo_binding binding;
static fm08_reputation_rankinfo_query_api query;
static int configured;
static int __cdecl mode(void *unused)
{
    fm08_reputation_rankinfo_gate_frame f={0};(void)unused;
    if(native.frame(native.context,&f)!=1)return -1;
    if(f.mode==0)return 0;
    return f.mode==1&&fm08_reputation_rankinfo_calls_reader()?1:-1;
}
static int __cdecl snapshot(void *unused,int uid,fm08_uefa_picker_binding_snapshot *out)
{(void)unused;return native.snapshot(native.context,uid,out);}
int __cdecl fm08_reputation_rankinfo_dispatch_configure(const fm08_reputation_rankinfo_dispatch_api *a)
{
    if(configured||!a||a->abi!=1||!a->owner||a->owner!=fm08_reputation_rankinfo_calls_owner()
        ||!a->competition_vtable||!a->frame||!a->snapshot||!a->original||!a->hold)return 0;
    native=*a;binding.abi=1;binding.owner=a->owner;binding.mode=mode;binding.snapshot=snapshot;
    query.abi=2;query.context=&binding;query.competition_vtable=a->competition_vtable;
    query.acquire=fm08_reputation_rankinfo_binding_acquire;query.check=fm08_reputation_rankinfo_binding_check;
    query.release=fm08_reputation_rankinfo_binding_release;query.original=a->original;configured=1;return 1;
}
__declspec(noreturn) static void held(void)
{
    if(configured)native.hold(-241,0);
    for(;;)Sleep(10);
}
/* Native creation primes templates, sums their counts and initializes draws
 * before the first modern plan exists. That is one explicit COLD lifecycle,
 * not a caller-address exception. Retain stock semantics under a pristine
 * owner lease; no selected stages or modern counts are available yet. Any
 * started load/plan or previous publication closes this admission permanently. */
static int fresh_stock_query(const void *receiver,int index,void *output,signed char *maximum,
    unsigned char *value)
{
    fm08_reputation_rankinfo_gate_frame before={0},after={0};fm08_reputation_rankinfo_lease pin={0};
    DWORD error=GetLastError(),last;int uid,done=0,receiver_valid=0;const void *table;
    if(!receiver||!value
        ||native.frame(native.context,&before)!=1||before.mode!=4
        ||fm08_reputation_rankinfo_owner_enter_fresh(native.owner,&pin)!=1){SetLastError(error);return 0;}
    __try{
        if(native.frame(native.context,&after)==1&&after.mode==4&&after.token==before.token
            &&fm08_reputation_rankinfo_owner_check_unpublished(native.owner,&pin)==1){
            /* A malformed receiver refuses after releasing the lease; native
             * getter exceptions still propagate unchanged outside this probe. */
            __try{
                uid=*(const int *)((const unsigned char *)receiver+0x14);
                table=*(const void *const *)receiver;
                receiver_valid=uid>0&&table
                    &&*(const void *const *)((const unsigned char *)table+0x284)==(const void *)0xD73AE0
                    &&((uid!=1301394&&uid!=1301396&&uid!=99000001)
                        ||(table==native.competition_vtable&&!((const unsigned char *)receiver)[0xD4]
                            &&*(const unsigned short *)((const unsigned char *)receiver+0xD8)>=1900
                            &&*(const unsigned short *)((const unsigned char *)receiver+0xD8)<=2200));
            }__except(EXCEPTION_EXECUTE_HANDLER){receiver_valid=0;}
            if(receiver_valid){
                SetLastError(error);*value=native.original(receiver,NULL,index,output,maximum);done=1;
            }
        }
    }__finally{
        last=GetLastError();
        if(fm08_reputation_rankinfo_owner_release(native.owner,pin.lease)!=1){SetLastError(last);held();}
        SetLastError(last);
    }
    if(!done)SetLastError(error);return done;
}
unsigned char __cdecl fm08_reputation_rankinfo_dispatch_with_caller(const void *receiver,int index,void *output,signed char *maximum,unsigned int caller)
{
    DWORD error=GetLastError();int result;unsigned char startup_value;
    if(!configured)held();
    if(fm08_reputation_rankinfo_constructor_warm(receiver,caller)||fm08_reputation_rankinfo_calls_warm(caller)){
        SetLastError(error);return native.original(receiver,NULL,index,output,maximum);}
    if(fresh_stock_query(receiver,index,output,maximum,&startup_value))return startup_value;
    /* Unsupported native indices also must not bypass a closed load/teardown
     * frame. Only the exact native warmer is allowed before this check. */
    if(mode(NULL)<0){SetLastError(error);held();}
    SetLastError(error);result=fm08_reputation_rankinfo_query(&query,receiver,index,output,maximum);
    if(result==1)return 1;
    if(!result){SetLastError(error);return native.original(receiver,NULL,index,output,maximum);}
    SetLastError(error);held();
}
unsigned char __fastcall fm08_reputation_rankinfo_dispatch(const void *receiver,void *unused,int index,void *output,signed char *maximum)
{(void)unused;return fm08_reputation_rankinfo_dispatch_with_caller(receiver,index,output,maximum,(unsigned int)_ReturnAddress());}
