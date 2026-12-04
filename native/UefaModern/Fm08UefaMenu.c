#include "Fm08UefaMenu.h"
#include <windows.h>
#include <string.h>

static fm08_uefa_menu_api api;
static int configured;
static fm08_menu_add_fn stock_add;
volatile long fm08_uefa_menu_events[8];
int __cdecl fm08_uefa_menu_configure(const fm08_uefa_menu_api *input)
{
    if(!input||input->abi!=1||!input->competition_vtable||!input->hide||!input->add)return 0;
    if(configured)return !memcmp(input,&api,sizeof api);
    api=*input;stock_add=input->add;configured=1;return 1;
}
static int __stdcall hide_item(const unsigned char *comp)
{
    int result;DWORD error=GetLastError();
    InterlockedIncrement(&fm08_uefa_menu_events[0]);
    __try {
        if(!configured||!comp||*(const void *const *)comp!=api.competition_vtable
            ||*(const int *)(comp+0x14)!=1301398){result=0;goto done;}
        InterlockedIncrement(&fm08_uefa_menu_events[1]);
        result=api.hide(api.context,comp);
        if(result==1)InterlockedIncrement(&fm08_uefa_menu_events[2]);
        else {
            InterlockedIncrement(&fm08_uefa_menu_events[result<0?4:3]);
            result=0;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        InterlockedIncrement(&fm08_uefa_menu_events[4]);result=0;
    }
done:SetLastError(error);return result;
}
/* Exact 4FC6C5 -> F7BA50: EBP points at the 20-byte menu row;
 * [EBP] is COMP. Preserve the four caller stack arguments and all registers.
 * A hidden item takes the native null-result branch before allocation. */
__declspec(naked) void *fm08_uefa_menu_single(void)
{
    __asm {
        pushfd
        pushad
        push dword ptr [ebp]
        call hide_item
        test eax,eax
        jz stock
        popad
        popfd
        xor eax,eax
        ret 16
stock:
        popad
        popfd
        jmp dword ptr [stock_add]
    }
}
/* Exact grouped-child 4FC616 uses EDI=COMP, not [EBP]. */
__declspec(naked) void *fm08_uefa_menu_grouped(void)
{
    __asm {
        pushfd
        pushad
        push edi
        call hide_item
        test eax,eax
        jz stock
        popad
        popfd
        xor eax,eax
        ret 16
stock:
        popad
        popfd
        jmp dword ptr [stock_add]
    }
}
