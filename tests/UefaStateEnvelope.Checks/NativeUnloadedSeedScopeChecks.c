#include "Fm08UefaPrivateInstall.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef int (__cdecl *scope_fn)(const void *,const void *,const fm08_uefa_runtime_full_snapshot *,int,int);
int wmain(int argc,wchar_t **argv)
{
    fm08_uefa_runtime_full_snapshot *p,*before;
    unsigned char seed[0xA0]={0},other[0xA0]={0};
    FILE *file;HMODULE module;scope_fn scope;int checks=0,result;unsigned short year;
    if(argc!=3)return 2;
    module=LoadLibraryW(argv[1]);if(!module)return 3;
    scope=(scope_fn)GetProcAddress(module,"fm08_uefa_private_seed_unloaded_scope");if(!scope)return 4;
    p=malloc(sizeof *p);before=malloc(sizeof *before);if(!p||!before)return 5;
    file=_wfopen(argv[2],L"rb");if(!file||fread(p,sizeof *p,1,file)!=1||fgetc(file)!=EOF)return 6;
    fclose(file);memcpy(before,p,sizeof *p);
    *(unsigned int *)seed=0x0160E5E4u;year=(unsigned short)p->annual.season;
    *(unsigned short *)(seed+0x1E)=year;
#define NEED(x) do{if(!(x)){printf("FAIL line%d\n",__LINE__);return 1;}++checks;}while(0)
    NEED(scope(seed,seed,p,2,0)==1);
    NEED(!memcmp(before,p,sizeof *p));
    NEED(scope(seed,seed,p,1,0)==2);
    NEED(scope(seed,seed,p,0,0)==2);
    NEED(scope(other,seed,p,2,0)==2);
    NEED(scope(seed,seed,p,2,1)==-1);
    NEED(scope(seed,seed,NULL,2,0)==-1);
    *(unsigned short *)(seed+0x1E)=year+1;
    NEED(scope(seed,seed,p,2,0)==-1);
    *(unsigned short *)(seed+0x1E)=year;
    p->annual.abi=0;NEED(scope(seed,seed,p,2,0)==2);memcpy(p,before,sizeof *p);
    p->annual.abi=3;NEED(scope(seed,seed,p,2,0)==-1);memcpy(p,before,sizeof *p);
    p->phase.status.setup_status=0;NEED(scope(seed,seed,p,2,0)==-1);memcpy(p,before,sizeof *p);
    *(unsigned int *)seed=0;NEED(scope(seed,seed,p,2,0)==-1);
    *(unsigned int *)seed=0x0160E5E4u;
    result=scope(seed,seed,p,2,0);NEED(result==1&&!memcmp(before,p,sizeof *p));
    printf("PASS %d scoped unloaded-seeding ownership checks; no FM access or writes\n",checks);
    free(p);free(before);return 0;
}
