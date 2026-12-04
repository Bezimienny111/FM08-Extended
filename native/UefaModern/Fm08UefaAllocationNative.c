#include "Fm08UefaAllocationNative.h"
#include "Fm08UefaAllocationTransport.h"
#include "Fm08UefaRuntime.h"
#include "Fm08UefaPrivateLoad.h"
#include "Fm08UefaPrivateTransport.h"
#include <windows.h>
#include <string.h>

typedef unsigned char byte;
static int __cdecl mode(void *context)
{
    fm08_uefa_runtime_status s={0};int m;(void)context;
    __try{
        m=fm08_uefa_private_world_mode();if(m<0)return -1;if(m!=2)return 0;
        fm08_uefa_runtime_read_status(&s);
        if(!s.configured||s.world_mode!=2||!s.world_epoch||s.setup_status<1||s.last_error
            ||fm08_uefa_private_world_options.sealed!=1||!fm08_uefa_runtime_ready()
            ||fm08_uefa_private_load_control.active||fm08_uefa_private_load_control.phase<0
            ||fm08_uefa_private_world_load_control.active||fm08_uefa_private_world_load_control.phase<0
            ||fm08_uefa_private_modern_load_control.active||fm08_uefa_private_modern_load_control.phase<0)return -1;
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
int __cdecl fm08_uefa_allocation_native_mode(void){return mode(NULL);}
static int __cdecl check(void *context,const fm08_uefa_allocation_prepared *p)
{
    fm08_uefa_runtime_status s={0};
    if(!p||mode(context)!=1)return 0;
    fm08_uefa_runtime_read_status(&s);
    return s.world_epoch==p->epoch&&p->token&&*(const unsigned int *)0x01911160==p->token;
}
static int __cdecl prepare(void *context,fm08_uefa_allocation_prepared *out)
{
    fm08_uefa_allocation_prepared p={0};fm08_uefa_allocation_row actual;
    const byte *manager=(const byte *)0x01B1FAB0,*wrappers,*wrapper,*state,*seed=NULL,*data;
    const byte *row,*nation,*comp;int count,i,found=0,m;const byte *seed_data;short seed_count;
    static const int cup_uids[3]={1301394,1301396,99000001};
    __try{
        m=mode(context);if(m!=1)return m;
        if(!fm08_uefa_runtime_read_allocation(&p.view,&p.epoch))return -1;
        p.token=*(const unsigned int *)0x01911160;
        /* Resolve existing EUR_SEEDING exactly as the verified passive reader:
         * no E1B440 initializer, native method, lazy archive or global rewrite. */
        wrappers=*(const byte *const *)(manager+0x10);count=(signed char)manager[0x14];
        if(!wrappers||count<1||count>127)return -1;
        for(i=0;i<count;++i){
            wrapper=*(const byte *const *)(wrappers+i*4);
            if(!wrapper||wrapper[0x2D]!=5)continue;
            state=*(const byte *const *)(wrapper+0x28);
            if(state){const byte *candidate=*(const byte *const *)(state+0x60);
                if(candidate&&*(const unsigned int *)candidate==0x0160E5E4u){seed=candidate;++found;}}
        }
        if(found!=1||!seed||*(const unsigned int *)(seed+0x54)!=0x0160E568u)return -1;
        seed_count=*(const short *)(seed+0x5C);seed_data=*(const byte *const *)(seed+0x58);
        if(!seed_data||seed_count!=p.view.count||seed_count<1||seed_count>FM08_UEFA_ALLOCATION_MAX_ASSOCIATIONS)return -1;
        p.row_count=seed_count;data=seed_data;
        for(i=0;i<seed_count;++i){
            row=*(const byte *const *)(data+i*4);if(!row)return -1;
            nation=*(const byte *const *)row;
            if(!nation||*(const unsigned int *)nation!=0x015AA73Cu)return -1;
            p.rows[i]=row;p.nations[i]=*(const int *)(nation+0x14);
            if(!fm08_uefa_allocation_find(&p.view,p.nations[i],&actual))return -1;
        }
        /* A prepared following-season graph must not masquerade as the three
         * current competition objects. Refuse that transition, never forecast. */
        for(i=0;i<3;++i){
            comp=((const byte *(__fastcall *)(void *,void *,int))0x00C21500)((void *)0x01B1ECD0,NULL,cup_uids[i]);
            if(!comp||*(const unsigned int *)comp!=0x015F6D4Cu
                ||*(const unsigned short *)(comp+0xD8)!=p.view.season)return -1;
        }
        if(seed_count!=*(const short *)(seed+0x5C)||seed_data!=*(const byte *const *)(seed+0x58)
            ||!check(context,&p))return -1;
        *out=p;return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
int __cdecl fm08_uefa_allocation_native_configure(void)
{
    fm08_uefa_allocation_api api={0};api.abi=1;api.prepare=prepare;api.check=check;api.mode=mode;
    api.stream=(fm08_allocation_stream_fn)0x007815B0;
    api.count=(fm08_allocation_count_fn)0x00E1B880;
    api.text=(fm08_allocation_text_fn)0x00F521C0;
    api.competition=(fm08_allocation_comp_fn)0x00C21500;
    return fm08_uefa_allocation_configure(&api);
}
