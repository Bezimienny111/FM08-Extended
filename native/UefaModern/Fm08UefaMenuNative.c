#include "Fm08UefaMenu.h"
#include "Fm08UefaRuntime.h"
#include "Fm08UefaPrivateTransport.h"
#include <windows.h>

static int __cdecl hide(void *context,const void *value)
{
    const unsigned char *comp=value,*conference;fm08_uefa_runtime_status before={0},after={0};
    unsigned int token;(void)context;
    __try {
        /* A menu is rebuilt inside native load before the display-ready gate.
         * Identity must nevertheless be the current canonical modern world.
         * Never call an initializer, rebuild a menu, or edit a COMP here. */
        if(fm08_uefa_private_world_mode()!=2)return 0;
        fm08_uefa_runtime_read_status(&before);token=*(const unsigned int *)0x01911160;
        if(!before.configured||before.world_mode!=2||!before.world_epoch||before.setup_status<1
            ||before.last_error||!token||fm08_uefa_private_world_options.sealed!=1)return -1;
        if(!comp||*(const unsigned int *)comp!=0x015F6D4Cu||*(const int *)(comp+0x14)!=1301398
            ||comp[0xE9]!=4||comp[0xD4]!=0)return -1;
        if(((const void *(__fastcall *)(void *,void *,int))0x00C21500)((void *)0x01B1ECD0,NULL,1301398)!=comp)return -1;
        conference=((const unsigned char *(__fastcall *)(void *,void *,int))0x00C21500)((void *)0x01B1ECD0,NULL,99000001);
        if(!conference||*(const unsigned int *)conference!=0x015F6D4Cu
            ||*(const int *)(conference+0x14)!=99000001||conference[0xE9]!=22)return -1;
        fm08_uefa_runtime_read_status(&after);
        return after.world_epoch==before.world_epoch&&after.world_mode==2&&!after.last_error
            &&*(const unsigned int *)0x01911160==token&&fm08_uefa_private_world_mode()==2?1:-1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return -1;}
}
int __cdecl fm08_uefa_menu_native_configure(void)
{
    fm08_uefa_menu_api a={1,NULL,(const void *)0x015F6D4C,hide,(fm08_menu_add_fn)0x00F7BA50};
    return fm08_uefa_menu_configure(&a);
}
