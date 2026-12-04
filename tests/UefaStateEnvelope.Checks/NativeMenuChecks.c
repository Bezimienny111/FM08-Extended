#include "Fm08UefaMenu.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char byte;
static int checks,decision=1,stock_calls,decision_calls,grouped;
static byte comp[0x240],before[0x240];
static const void *row[5],*parent=(void *)0x12345678,*text=(void *)0x23456789;
static unsigned int result,saved_ebx,saved_esi,saved_edi,expected_edi,stack_before,stack_after;
static void need(int yes,const char *why){++checks;if(!yes){fprintf(stderr,"FAIL %s\n",why);exit(1);}}
static int __cdecl hide(void *ctx,const void *value)
{need(ctx==(void *)17&&value==comp,"callback identity");++decision_calls;SetLastError(999);return decision;}
static void *__fastcall add(void *self,void *edx,const void *label,unsigned int a,unsigned int b,unsigned int c)
{
    need(self==parent&&edx==(void *)0x34567890,"original ECX and EDX");
    need(label==text&&a==0x4e554c4c&&b==0x4e4f4e45&&c==0x4e554c4c,"all four original stack arguments");
    need(GetLastError()==71,"helper preserves last error before original");++stock_calls;return (void *)0x76543210;
}
static void __declspec(naked) invoke(void)
{
    __asm {
        push ebp
        push ebx
        push esi
        push edi
        mov ebx,11223344h
        mov esi,22334455h
        mov edi,expected_edi
        lea ebp,row
        mov stack_before,esp
        push 4e554c4ch
        push 4e4f4e45h
        push 4e554c4ch
        push text
        mov ecx,parent
        mov edx,34567890h
        cmp grouped,0
        jne group_call
        call fm08_uefa_menu_single
        jmp finished
group_call:
        call fm08_uefa_menu_grouped
finished:
        mov result,eax
        mov saved_ebx,ebx
        mov saved_esi,esi
        mov saved_edi,edi
        mov stack_after,esp
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}
static void run(int should_hide)
{
    int calls=stock_calls;memcpy(before,comp,sizeof comp);
    expected_edi=grouped?(unsigned int)row[0]:0x33445566;
    SetLastError(71);invoke();
    need(result==(should_hide?0u:0x76543210u),"null suppression or exact original return");
    need(stock_calls==calls+!should_hide,"hidden item never allocated");
    need(stack_before==stack_after,"RET16 balances original arguments");
    need(saved_ebx==0x11223344&&saved_esi==0x22334455&&saved_edi==expected_edi,"nonvolatile registers intact");
    need(GetLastError()==71,"last error preserved");
    need(!memcmp(comp,before,sizeof comp),"competition bytes unchanged");
}
int main(void)
{
    fm08_uefa_menu_api api={1,(void *)17,(void *)0x015f6d4c,hide,add},bad=api;
    int i,previous;
    need(!fm08_uefa_menu_configure(NULL),"null configuration refused");
    bad.abi=2;need(!fm08_uefa_menu_configure(&bad),"unknown ABI refused");
    need(fm08_uefa_menu_configure(&api),"configured");
    need(fm08_uefa_menu_configure(&api),"idempotent same configuration");
    bad=api;bad.context=NULL;need(!fm08_uefa_menu_configure(&bad),"no reconfiguration");
    memset(comp,0x62,sizeof comp);*(unsigned int *)comp=0x015f6d4c;row[0]=comp;
    for(grouped=0;grouped<2;++grouped){
        *(int *)(comp+0x14)=1301398;
        decision=1;run(1);
        decision=0;run(0); /* classic/not modern */
        decision=-1;run(0); /* invalid or changing world */
        decision=1;
        for(i=0;i<4;++i){
            static const int ids[4]={1301394,1301396,1301397,99000001};
            *(int *)(comp+0x14)=ids[i];previous=decision_calls;run(0);
            need(decision_calls==previous,"other cups never enter modern callback");
        }
        *(int *)(comp+0x14)=1301398;*(unsigned int *)comp=0x160d61c;run(0);
        *(unsigned int *)comp=0x15f6d4c;row[0]=NULL;run(0);row[0]=(void *)1;run(0);row[0]=comp;
    }
    need(fm08_uefa_menu_events[2]==2,"only exact approved target hidden");
    need(fm08_uefa_menu_events[4]==4,"invalid callback and pointer events recorded");
    printf("PASS %d menu identity, original arguments, x86 bridge and no-mutation checks\n",checks);return 0;
}
