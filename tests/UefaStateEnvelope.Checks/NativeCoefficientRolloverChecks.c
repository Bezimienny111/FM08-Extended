#include "Fm08UefaCoefficientRollover.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char byte;
static unsigned int checks;
#define CHECK(v,n) do{++checks;if(!(v)){printf("FAIL %s line%d\n",n,__LINE__);return 1;}}while(0)
static int selected,canonical,initial,closed,logs,holds,originals,reason,initial_calls,closed_calls;
static unsigned int called_mode;static void *called_seed;
static int __cdecl selection(void *c){(void)c;return selected;}
static int __cdecl seed_check(void *c,const void *s){(void)c;(void)s;return canonical;}
static int __cdecl initial_check(void *c,const void *s){(void)c;(void)s;++initial_calls;return initial;}
static int __cdecl closed_check(void *c,const void *s){(void)c;(void)s;++closed_calls;return closed;}
static void __cdecl log_failure(void *c,int r,const void *s,unsigned int m){(void)c;(void)s;(void)m;++logs;reason=r;}
static void __cdecl hold_failure(void *c,int r,const void *s,unsigned int m){(void)c;(void)s;(void)m;++holds;reason=r;}
static void __fastcall stock(void *s,void *unused,unsigned int m){if(unused)originals=-100;else ++originals;called_seed=s;called_mode=m;}
static fm08_uefa_coefficient_roll_api api={1,NULL,selection,seed_check,initial_check,closed_check,log_failure,hold_failure,stock};
static void reset(void){selected=canonical=initial=closed=1;logs=holds=originals=reason=initial_calls=closed_calls=0;called_seed=NULL;called_mode=0;}
static int policy_checks(void)
{
    int m,r;void *seed=(void *)0x12345678;fm08_uefa_coefficient_roll_api broken;
    for(m=0;m<3;++m){reset();selected=0;r=fm08_uefa_coefficient_roll_execute(seed,(unsigned)m,&api);
        CHECK(r==1&&originals==1&&called_seed==seed&&called_mode==(unsigned)m&&!logs&&!holds&&!initial_calls&&!closed_calls,"classic delegates exact argument");}
    for(m=-1;m<=1;++m){reset();selected=m;canonical=0;r=fm08_uefa_coefficient_roll_execute(seed,99,&api);
        CHECK(r==1&&originals==1&&!holds,"foreign delegates even invalid modern mode/selection");}
    reset();CHECK(fm08_uefa_coefficient_roll_execute(seed,1,&api)==2&&!originals&&!holds&&initial_calls==1&&!closed_calls,"proven initial suppresses stock");
    reset();CHECK(fm08_uefa_coefficient_roll_execute(seed,0,&api)==3&&!originals&&!holds&&!initial_calls&&closed_calls==1,"proven closed suppresses stock");
    reset();for(m=0;m<8;++m)CHECK(fm08_uefa_coefficient_roll_execute(seed,0,&api)==3,"same retained receipt repeats without stock");
    CHECK(!originals&&!logs&&!holds,"repeat never appends");
    for(m=-1;m<=2;++m)if(m!=1){reset();initial=m;r=fm08_uefa_coefficient_roll_execute(seed,1,&api);
        CHECK(r==-5&&holds==1&&logs==1&&reason==-5&&!originals&&!closed_calls,"missing initial exact receipt held");
        reset();closed=m;r=fm08_uefa_coefficient_roll_execute(seed,0,&api);
        CHECK(r==-6&&holds==1&&logs==1&&reason==-6&&!originals&&!initial_calls,"missing closed exact receipt held");}
    reset();selected=-1;CHECK(fm08_uefa_coefficient_roll_execute(seed,0,&api)==-2&&holds==1&&!originals,"invalid selection holds");
    reset();canonical=-1;CHECK(fm08_uefa_coefficient_roll_execute(seed,0,&api)==-3&&holds==1&&!originals,"invalid seed holds");
    reset();CHECK(fm08_uefa_coefficient_roll_execute(NULL,0,&api)==-3&&holds==1,"canonical null rejects");
    reset();CHECK(fm08_uefa_coefficient_roll_execute(seed,2,&api)==-4&&holds==1&&!initial_calls&&!closed_calls,"unknown modern mode holds");
    reset();broken=api;broken.closed_projection_receipt=NULL;
    CHECK(fm08_uefa_coefficient_roll_execute(seed,1,&broken)==-1&&holds==1&&!originals,"missing production callback holds");
    reset();broken=api;broken.abi=2;CHECK(fm08_uefa_coefficient_roll_execute(seed,0,&broken)==-1&&holds==1,"unknown API holds");
    reset();broken=api;broken.original=NULL;selected=0;
    CHECK(fm08_uefa_coefficient_roll_execute(seed,0,&broken)==-1&&holds==1,"no silent classic lost original");
    CHECK(fm08_uefa_coefficient_roll_execute(seed,0,NULL)==-1,"null API explicit refuse");
    return 0;
}
static unsigned int fbits(float value){unsigned int n;memcpy(&n,&value,4);return n;}
static unsigned int sum5(const unsigned int *p)
{volatile float sum=0;float f;int i;for(i=0;i<5;++i){memcpy(&f,p+i,4);sum=(float)(sum+f);}return fbits(sum);}
static int preloaded_checks(const char *actual)
{
    fm08_uefa_preloaded_history_row a[53],b[53],saved[53];int i,j;FILE *f;
    for(i=0;i<53;++i){a[i].nation_uid=i+1;for(j=0;j<6;++j)a[i].history_bits[j]=fbits((float)(i+j)+0.125f);
        a[i].current_bits=a[i].previous_bits=sum5(a[i].history_bits);}
    if(actual){f=fopen(actual,"rb");CHECK(f&&fread(a,sizeof a,1,f)==1,"read53 actual observed preloaded rows");fclose(f);}
    memcpy(saved,a,sizeof a);
    CHECK(fm08_uefa_preloaded_2007_before(a,53,2007,0x07D700A5u,2007),"exact native first rollover beforeimage");
    for(i=0;i<53;++i){b[i]=a[i];for(j=0;j<5;++j)b[i].history_bits[j]=a[i].history_bits[j+1];
        b[i].history_bits[5]=0;b[i].previous_bits=a[i].current_bits;b[i].current_bits=sum5(b[i].history_bits);}
    CHECK(fm08_uefa_preloaded_2007_after(a,b,53),"exact native preloaded rotation preserves last closed2006 and appends empty current slot");
    CHECK(!memcmp(saved,a,sizeof a),"validators never modify source history");
    CHECK(!fm08_uefa_preloaded_2007_before(a,52,2007,0x07D700A5u,2007),"partial federation coverage refused");
    CHECK(!fm08_uefa_preloaded_2007_before(a,53,2008,0x07D700A5u,2007),"later season cannot reuse first rollover");
    CHECK(!fm08_uefa_preloaded_2007_before(a,53,2007,0x07D700A4u,2007),"day before deadline refused");
    CHECK(!fm08_uefa_preloaded_2007_before(a,53,2007,0x07D700A6u,2007),"day after deadline refused");
    CHECK(!fm08_uefa_preloaded_2007_before(a,53,2007,0x07D700A5u,2008),"already advanced native deadline refused");
    for(i=0;i<53;++i){
        b[i].history_bits[3]^=1;CHECK(!fm08_uefa_preloaded_2007_after(a,b,53),"one changed historical FLOAT refuses");b[i].history_bits[3]^=1;
        b[i].current_bits^=1;CHECK(!fm08_uefa_preloaded_2007_after(a,b,53),"one changed new cache bit refuses");b[i].current_bits^=1;
        b[i].previous_bits^=1;CHECK(!fm08_uefa_preloaded_2007_after(a,b,53),"one changed prior cache bit refuses");b[i].previous_bits^=1;
        b[i].history_bits[5]=fbits(1);CHECK(!fm08_uefa_preloaded_2007_after(a,b,53),"invented current-season points refused");b[i].history_bits[5]=0;
    }
    a[1].nation_uid=a[0].nation_uid;CHECK(!fm08_uefa_preloaded_2007_before(a,53,2007,0x07D700A5u,2007),"duplicate nation refused");
    return 0;
}
static byte *entry,*trampoline;static unsigned int decision,run_mode,path;
static unsigned int before_sp,after_sp,before_flags,after_flags,seen_flags,predicate_flags,entry_flags;
static unsigned int predicate_seed,predicate_unused,predicate_mode;
static unsigned int seen[7],after[7],seen_mode,expected_eax;
static __declspec(naked) int __fastcall predicate(void *s,void *unused,unsigned int m)
{
    (void)s;(void)unused;(void)m;
    __asm {mov predicate_seed,ecx
        mov predicate_unused,edx
        mov eax,[esp+4]
        mov predicate_mode,eax
        pushfd
        pop predicate_flags
        mov eax,decision
        mov ecx,11111111h
        mov edx,22222222h
        mov ebx,33333333h
        mov esi,44444444h
        mov edi,55555555h
        mov ebp,66666666h
        clc
        std
        ret 4}
}
static __declspec(naked) void native_continuation(void)
{
    __asm {mov path,1
        mov seen[0],eax
        mov seen[4],ecx
        mov seen[8],edx
        mov seen[12],ebx
        mov seen[16],esi
        mov seen[20],edi
        mov seen[24],ebp
        pushfd
        pop seen_flags
        mov eax,[esp+20]
        mov seen_mode,eax
        mov eax,seen[0]
        add esp,10h
        ret 4}
}
static __declspec(naked) void before_original(void)
{
    __asm {pushfd
        pop entry_flags
        jmp trampoline}
}
static __declspec(naked) void invoke(void)
{
    __asm {pushfd
        pushad
        mov before_sp,esp
        mov eax,run_mode
        push eax
        mov eax,87654321h
        mov ecx,12345678h
        mov edx,23456789h
        mov ebx,34567890h
        mov esi,45678901h
        mov edi,56789012h
        mov ebp,67890123h
        stc
        std
        pushfd
        pop before_flags
        call entry
        mov after_sp,esp
        mov after[0],eax
        mov after[4],ecx
        mov after[8],edx
        mov after[12],ebx
        mov after[16],esi
        mov after[20],edi
        mov after[24],ebp
        pushfd
        pop after_flags
        cld
        popad
        popfd
        ret}
}
static int machine_checks(const byte *prefix)
{
    byte copy[35],bad[7];unsigned int base;int d,m;DWORD previous;
    entry=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    CHECK(entry!=NULL,"owned executable allocation");trampoline=entry+64;base=(unsigned int)entry;
    CHECK(fm08_uefa_coefficient_roll_build_entry(entry,35,base,predicate,(const void *)(unsigned int)before_original),"entry builder");
    // The pinned7 original bytes run, then owned continuation replaces native
    // entry+7. Choosing native_entry=(continuation-7) preserves builder math.
    CHECK(fm08_uefa_coefficient_roll_build_trampoline(trampoline,12,(unsigned int)trampoline,prefix,(unsigned int)native_continuation-7),"pinned original trampoline");
    CHECK(VirtualProtect(entry,4096,PAGE_EXECUTE_READ,&previous),"owned code read execute");
    FlushInstructionCache(GetCurrentProcess(),entry,4096);
    for(d=-1;d<=3;++d)for(m=0;m<2;++m){
        decision=(unsigned int)d;run_mode=(unsigned int)m;path=0;memset(seen,0,sizeof seen);seen_mode=99;
        invoke();expected_eax=d==1?0x87654300u|(unsigned int)m:0x87654321u;
        CHECK(before_sp==after_sp,"RET4 exact stack balance");
        CHECK(predicate_seed==0x12345678&&predicate_unused==0&&predicate_mode==(unsigned int)m,"fastcall predicate receiver EDX0 and exact arg");
        CHECK(!(predicate_flags&0x400),"predicate DF cleared");
        CHECK(after[0]==expected_eax&&after[1]==0x12345678&&after[2]==0x23456789&&after[3]==0x34567890
            &&after[4]==0x45678901&&after[5]==0x56789012&&after[6]==0x67890123,"all registers restored and only native AL changed");
        if(d==1){CHECK(path==1&&seen_mode==(unsigned)m&&seen[0]==expected_eax&&seen[1]==0x12345678,"delegate actual original-prefix continuation");
            CHECK((seen_flags&0x400)==(before_flags&0x400),"delegate original DF restored before prefix");
            CHECK((entry_flags&0xCD5)==(before_flags&0xCD5),"delegate CF DF arithmetic flags restored before original");}
        else {CHECK(!path,"suppressed/refused mock never delegates");CHECK((after_flags&0xCD5)==(before_flags&0xCD5),"skip CF DF arithmetic flags preserved");}
    }
    memset(copy,0xA5,sizeof copy);memcpy(bad,prefix,7);bad[0]^=1;
    CHECK(!fm08_uefa_coefficient_roll_build_trampoline(copy,12,base,bad,123)&&copy[0]==0xA5,"wrong prefix no output overwrite");
    CHECK(!fm08_uefa_coefficient_roll_build_entry(copy,34,base,predicate,trampoline)&&copy[0]==0xA5,"short builder no partial write");
    CHECK(!fm08_uefa_coefficient_roll_build_entry(copy,35,base,NULL,trampoline)&&copy[0]==0xA5,"missing predicate no partial write");
    return 0;
}
static unsigned int access_seed,access_flag,access_calls;
static __declspec(naked) void access_continuation(void)
{
    __asm {mov access_seed,ecx
        mov eax,[esp+6Ch]
        mov access_flag,eax
        inc access_calls
        pop ebx
        add esp,64h
        ret 4}
}
static int access_machine_checks(void)
{
    static const byte prefix[6]={0x83,0xEC,0x64,0xB0,1,0x53};
    byte *p;DWORD old;int delta,i;unsigned int sp_before,sp_after;
    void (__fastcall *original)(void *,void *,unsigned int);
    p=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);CHECK(p!=NULL,"owned post-sort trampoline page");
    memcpy(p,prefix,6);p[6]=0xE9;delta=(int)((byte *)access_continuation-(p+11));memcpy(p+7,&delta,4);
    CHECK(VirtualProtect(p,4096,PAGE_EXECUTE_READ,&old),"post-sort original prefix is executable readonly");
    FlushInstructionCache(GetCurrentProcess(),p,11);original=(void (__fastcall *)(void *,void *,unsigned int))p;
    for(i=0;i<3;++i){unsigned int flag=i==2?0x12345678u:(unsigned int)i;access_calls=0;
        __asm mov sp_before,esp
        original((void *)0x12345678,NULL,flag);
        __asm mov sp_after,esp
        CHECK(sp_before==sp_after&&access_calls==1&&access_seed==0x12345678&&access_flag==flag,
            "E1C4F0 relocated prefix preserves receiver, exact stack argument and RET4");
    }return 0;
}
static int sort_bad_mode;
static int __cdecl owned_compare(const void *a,const void *b)
{
    float x,y;memcpy(&x,(const byte *)*(const void *const *)a+0x10,4);
    memcpy(&y,(const byte *)*(const void *const *)b+0x10,4);return x>y?-1:x<y?1:0;
}
static int __cdecl owned_sort(void *context,void **rows,int count)
{
    (void)context;
    if(sort_bad_mode==1)return 0;
    qsort(rows,(size_t)count,sizeof(void *),owned_compare);
    if(sort_bad_mode==2)rows[1]=rows[0];
    if(sort_bad_mode==3){void *t=rows[0];rows[0]=rows[count-1];rows[count-1]=t;}
    if(sort_bad_mode==4)rows[0]=(void *)1;
    return 1;
}
static int sort_checks(void)
{
    byte rows[53][0x2C],old_rows[sizeof rows];void *order[53],*old_order[53];int i,bad;float value;
    memset(rows,0x5A,sizeof rows);
    for(i=0;i<53;++i){value=(float)((i*17)%53);memcpy(rows[i]+0x10,&value,4);order[i]=rows[i];}
    memcpy(old_rows,rows,sizeof rows);memcpy(old_order,order,sizeof order);sort_bad_mode=0;
    CHECK(fm08_uefa_preloaded_sort_rows(order,53,owned_sort,NULL)==1,"53 preloaded rows sorted before first allocation");
    CHECK(!memcmp(rows,old_rows,sizeof rows),"sort preserves every nation/cache/history row byte");
    for(i=0;i<53;++i){memcpy(&value,(byte *)order[i]+0x10,4);CHECK(value==(float)(52-i),"descending coefficient order");}
    for(bad=1;bad<=4;++bad){memcpy(order,old_order,sizeof order);sort_bad_mode=bad;
        CHECK(!fm08_uefa_preloaded_sort_rows(order,53,owned_sort,NULL),"failed/duplicate/unsorted/foreign callback refused");
        CHECK(!memcmp(order,old_order,sizeof order)&&!memcmp(rows,old_rows,sizeof rows),"failed sort commits nothing");}
    sort_bad_mode=0;memcpy(order,old_order,sizeof order);
    CHECK(!fm08_uefa_preloaded_sort_rows(order,52,owned_sort,NULL),"partial53 federation field refused");
    CHECK(!fm08_uefa_preloaded_sort_rows(order,53,NULL,NULL),"missing native sorting callback refused");
    order[1]=order[0];CHECK(!fm08_uefa_preloaded_sort_rows(order,53,owned_sort,NULL),"duplicate source row refused");
    return 0;
}
static __declspec(naked) void date_observer(void *seed)
{
    (void)seed;
    __asm {mov eax,[esp+4]
        mov access_seed,eax
        inc access_calls
        pushfd
        pop predicate_flags
        mov eax,11111111h
        mov ecx,22222222h
        mov edx,33333333h
        mov ebx,44444444h
        mov esi,55555555h
        mov edi,66666666h
        mov ebp,77777777h
        clc
        std
        ret}
}
static __declspec(naked) void date_continuation(void)
{
    __asm {mov path,1
        ret 4}
}
static int date_tail_checks(void)
{
    static const byte prefix[7]={0x66,0x8B,0x15,0x14,0xEE,0xB1,0x01};
    byte copy[26],bad[7];void *data;DWORD old;int i;
    data=VirtualAlloc((void *)0x01B10000,0x10000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    CHECK(data==(void *)0x01B10000,"owned native-date address range");
    *(unsigned short *)0x01B1EE14=165;
    entry=VirtualAlloc(NULL,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
    CHECK(entry!=NULL,"owned post-date trampoline");
    CHECK(fm08_uefa_preloaded_date_tail(entry,26,(unsigned int)entry,date_observer,prefix,(const void *)(unsigned int)date_continuation),"build post-date exact native continuation");
    CHECK(VirtualProtect(entry,4096,PAGE_EXECUTE_READ,&old),"post-date code readonly executable");
    FlushInstructionCache(GetCurrentProcess(),entry,26);
    for(i=0;i<3;++i){path=access_calls=0;invoke();
        CHECK(path==1&&access_calls==1&&access_seed==0x45678901,"post-date observer gets exact native ESI once");
        CHECK(before_sp==after_sp,"post-date callback stack balanced");
        CHECK(!(predicate_flags&0x400),"post-date observer runs with DF clear");
        CHECK(after[0]==0x87654321&&after[1]==0x12345678&&after[2]==0x234500A5&&after[3]==0x34567890
            &&after[4]==0x45678901&&after[5]==0x56789012&&after[6]==0x67890123,"all original registers preserved except native MOV DX result");
        CHECK((after_flags&0xCD5)==(before_flags&0xCD5),"post-date callback preserves arithmetic flags and DF");
    }
    memset(copy,0xA5,sizeof copy);memcpy(bad,prefix,7);bad[0]^=1;
    CHECK(!fm08_uefa_preloaded_date_tail(copy,26,(unsigned int)entry,date_observer,bad,(const void *)(unsigned int)date_continuation)&&copy[0]==0xA5,"wrong native post-date prefix refused without writes");
    CHECK(!fm08_uefa_preloaded_date_tail(copy,25,(unsigned int)entry,date_observer,prefix,(const void *)(unsigned int)date_continuation)&&copy[0]==0xA5,"short post-date buffer refused without writes");
    return 0;
}
static int owned_fault(EXCEPTION_POINTERS *fault)
{
    printf("OWNED_CHECK_FAULT code%08lX eip%08lX esp%08lX entry%p after%08X/%08X\n",
        fault->ExceptionRecord->ExceptionCode,fault->ContextRecord->Eip,fault->ContextRecord->Esp,
        entry,before_sp,after_sp);fflush(stdout);return EXCEPTION_EXECUTE_HANDLER;
}
int main(int argc,char **argv)
{
    FILE *f;byte prefix[7];
    if((argc!=2&&argc!=3)||(f=fopen(argv[1],"rb"))==NULL)return 2;
    if(fread(prefix,1,7,f)!=7){fclose(f);return 2;}fclose(f);
    __try {
        if(policy_checks()||preloaded_checks(argc==3?argv[2]:NULL)||machine_checks(prefix)||access_machine_checks()||sort_checks()||date_tail_checks())return 1;
    } __except(owned_fault(GetExceptionInformation())){return 1;}
    printf("PASS %u coefficient rollover policy/machine checks SOURCE_OWNED_X86_NOT_FM\n",checks);return 0;
}
