#include <windows.h>
#include <stdio.h>
#include <stdint.h>

/* Runs generated x86 on OWNED allocations, never opens FM or another process.
   Files and allocations are retained until ordinary process exit; no cleanup
   or file/directory deletion operation exists. */
static uint32_t word(FILE *f)
{
    uint32_t value=0;
    if(fread(&value,4,1,f)!=1){fprintf(stderr,"Truncated fixture\n");ExitProcess(2);}
    return value;
}
int main(int argc,char **argv)
{
    FILE *f;uint32_t n,i,entry,checks;
    if(argc!=2)return 2;
    f=fopen(argv[1],"rb");if(!f)return 2;
    if(word(f)!=0x44424631u)return 2;
    n=word(f);
    for(i=0;i<n;i++){
        uint32_t address=word(f),size=word(f),length=word(f);
        void *p;
        if(length>size||size>1048576u)return 2;
        p=VirtualAlloc((void*)(uintptr_t)address,size,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
        if(p!=(void*)(uintptr_t)address){fprintf(stderr,"Owned allocation unavailable %08lx\n",(unsigned long)address);return 3;}
        if(fread(p,1,length,f)!=length)return 2;
        if(!FlushInstructionCache(GetCurrentProcess(),p,length))return 3;
    }
    entry=word(f);checks=word(f);
    if(((int (__cdecl *)(void))(uintptr_t)entry)()!=0)return 4;
    for(i=0;i<checks;i++){
        uint32_t address=word(f),expected=word(f),actual=*(const uint32_t*)(uintptr_t)address;
        if(actual!=expected){fprintf(stderr,"Mismatch %08lx: %08lx expected %08lx\n",(unsigned long)address,(unsigned long)actual,(unsigned long)expected);return 5;}
    }
    if(fgetc(f)!=EOF)return 2;
    fclose(f);
    printf("PASS owned x86 database list ABI, ownership and selection (%lu assertions)\n",(unsigned long)checks);
    return 0;
}
