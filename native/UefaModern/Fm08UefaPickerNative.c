#include "Fm08UefaPickerNative.h"
#include "Fm08UefaPickerBinding.h"
#include "Fm08UefaRuntime.h"
#include "Fm08UefaPrivateLoad.h"
#include "Fm08UefaPrivateTransport.h"
#include <windows.h>
#include <string.h>

typedef unsigned char byte;
/* Read-only diagnostics; separate from the single game-thread log ring. */
volatile LONG fm08_uefa_picker_native_legacy_requests;
volatile LONG fm08_uefa_picker_native_invalid_requests;
static int __cdecl snapshot(void *context,int uid,fm08_uefa_picker_binding_snapshot *out)
{
    fm08_uefa_runtime_status before,after;fm08_uefa_picker_binding_snapshot s={0};
    const byte *root,*container;int mode;(void)context;
    __try{
        mode=fm08_uefa_private_world_mode();if(mode<0)return -1;if(mode!=2)return 0;
        fm08_uefa_runtime_read_status(&before);
        if(!before.configured||before.world_mode!=2||!before.world_epoch||before.setup_status<1||before.last_error
            ||!fm08_uefa_runtime_ready()||fm08_uefa_private_world_options.sealed!=1
            ||fm08_uefa_private_load_control.active||fm08_uefa_private_load_control.phase<0
            ||fm08_uefa_private_world_load_control.active||fm08_uefa_private_world_load_control.phase<0
            ||fm08_uefa_private_modern_load_control.active||fm08_uefa_private_modern_load_control.phase<0)return -1;
        s.epoch=before.world_epoch;s.token=*(const unsigned int *)0x01911160;
        /* C21500 looks up an existing current competition; D80AA0 deliberately
         * absent: that archive helper may construct objects and load files. */
        s.current=((void *(__fastcall *)(void *,void *,int))0x00C21500)((void *)0x01B1ECD0,NULL,uid);
        root=*(const byte *const *)0x01B1FAB8;s.archive=root?*(const void *const *)(root+0x3514):NULL;
        container=*(const byte *const *)(0x01B1ECD0+0x64);
        s.names=container?*(const void *const *)(container+4):NULL;
        fm08_uefa_runtime_read_status(&after);
        if(!s.token||!s.current||!s.names||after.world_epoch!=s.epoch||after.world_mode!=2||after.last_error
            ||after.setup_status<1||*(const unsigned int *)0x01911160!=s.token
            ||fm08_uefa_private_world_mode()!=2||!fm08_uefa_runtime_ready()
            ||fm08_uefa_private_load_control.active||fm08_uefa_private_world_load_control.active
            ||fm08_uefa_private_modern_load_control.active)return -1;
        *out=s;return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
static const fm08_uefa_picker_binding_api binding={1,NULL,snapshot,
    (const void *)0x015F6D4C,(const void *)0x015F6A08,(const void *)0x015FF21C,(const void *)0x015F6914,
    (const void *)0x01597704,(const void *)0x01595A24};
static int __cdecl prepare(void *context,const void *comp,fm08_uefa_picker_prepared *out)
{
    int result=fm08_uefa_picker_binding_prepare(context,comp,out);
    if(result<0)InterlockedIncrement(&fm08_uefa_picker_native_invalid_requests);
    else if(!result)InterlockedIncrement(&fm08_uefa_picker_native_legacy_requests);
    return result;
}
static int __cdecl default_stage(void *context,const void *comp)
{/* D75C40 returns the stage in AL only; upper EAX is unspecified. */
 (void)context;return ((signed char (__fastcall *)(const void *,void *))0x00D75C40)(comp,NULL);}
int __cdecl fm08_uefa_picker_native_prepare(void *context,const void *comp,fm08_uefa_picker_prepared *out)
{(void)context;return prepare((void *)&binding,comp,out);}
int __cdecl fm08_uefa_picker_native_prepare_stage(void *context,const void *stage,fm08_uefa_picker_prepared *out)
{(void)context;return fm08_uefa_picker_binding_prepare_stage((void *)&binding,stage,out);}
int __cdecl fm08_uefa_picker_native_check(void *context,const fm08_uefa_picker_prepared *p)
{(void)context;return fm08_uefa_picker_binding_check((void *)&binding,p);}
int __cdecl fm08_uefa_picker_native_configure(void)
{
    fm08_uefa_picker_transport_api api={0};api.abi=1;api.context=(void *)&binding;
    api.prepare=prepare;api.check=fm08_uefa_picker_binding_check;api.default_stage=default_stage;
    api.info=(fm08_picker_info_fn)0x007589C0;api.stream=(fm08_picker_stream_fn)0x00758180;
    api.stage=(fm08_picker_stage_fn)0x00777890;api.one=(fm08_picker_one_fn)0x007780E0;
    api.label=(fm08_picker_label_fn)0x00777550;api.name=(fm08_picker_name_fn)0x00C21480;
    api.byte=(fm08_picker_byte_fn)0x00F451A0;api.rules=(fm08_picker_rules_fn)0x00D74700;
    return fm08_uefa_picker_transport_configure(&api);
}
