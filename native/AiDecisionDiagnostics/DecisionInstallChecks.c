#include "DecisionInstall.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL:%u:%s\n",__LINE__,#x);return 1;}}while(0)
int main(int argc,char **argv)
{
    unsigned char *image=(unsigned char *)VirtualAlloc(NULL,0x1804000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    IMAGE_DOS_HEADER *dos;IMAGE_NT_HEADERS32 *pe;uint32_t offsets[]={0xC223,0x5015FB,0x821650,0x821640};
    unsigned i;uint32_t generation;LONG flight;
    CHECK(image!=NULL);dos=(IMAGE_DOS_HEADER *)image;dos->e_magic=IMAGE_DOS_SIGNATURE;dos->e_lfanew=0x100;
    pe=(IMAGE_NT_HEADERS32 *)(image+0x100);pe->Signature=IMAGE_NT_SIGNATURE;pe->FileHeader.Machine=IMAGE_FILE_MACHINE_I386;
    pe->OptionalHeader.Magic=IMAGE_NT_OPTIONAL_HDR32_MAGIC;pe->OptionalHeader.ImageBase=0x400000;pe->OptionalHeader.SizeOfImage=0x1804000;
    memcpy(image+0xC223,"\xE8\x98\xA6\x4E\x00",5);
    memcpy(image+0x5015FB,"\xE8\x90\xD2\xFD\xFF",5);
    memcpy(image+0x821650,"\x8B\x44\x24\x04\x83\xF8\xFF\x8B\x49\x38\x74\x24",12);
    memcpy(image+0x821640,"\xE9\xBB\xBF\xFF\xFF",5);
    CHECK(fm08_ai_diagnostic_preflight(image,0x1804000));
    CHECK(!fm08_ai_diagnostic_preflight(NULL,0x1804000));
    CHECK(!fm08_ai_diagnostic_preflight(image,0x1803FFF));
    for(i=0;i<4;++i){image[offsets[i]]^=1;CHECK(!fm08_ai_diagnostic_preflight(image,0x1804000));image[offsets[i]]^=1;}
    pe->OptionalHeader.ImageBase=0x500000;CHECK(!fm08_ai_diagnostic_preflight(image,0x1804000));pe->OptionalHeader.ImageBase=0x400000;
    pe->FileHeader.Machine=IMAGE_FILE_MACHINE_AMD64;CHECK(!fm08_ai_diagnostic_preflight(image,0x1804000));pe->FileHeader.Machine=IMAGE_FILE_MACHINE_I386;
    dos->e_lfanew=0x1001;CHECK(!fm08_ai_diagnostic_preflight(image,0x1804000));dos->e_lfanew=0x100;
    CHECK(fm08_ai_diagnostic_install_before_entry(0,0)==0 && fm08_ai_control.installed==0);
    CHECK(fm08_ai_diagnostic_install_before_entry(1,0)==-2 && fm08_ai_control.installed==0);
    CHECK(!fm08_ai_observation_acquire());
    CHECK(fm08_ai_generation_begin(1)==1 && fm08_ai_control.phase==1);
    CHECK(!fm08_ai_generation_ready(1,123,0) && fm08_ai_control.phase==1 && !fm08_ai_observation_acquire());
    CHECK(fm08_ai_generation_ready(1,123,1)==1 && fm08_ai_control.phase==2);
    CHECK(fm08_ai_events.generation==1 && fm08_ai_events.enabled==1);
    fm08_ai_events.count=7;CHECK(fm08_ai_generation_ready(1,123,1)==1 && fm08_ai_events.count==7);
    CHECK(fm08_ai_observation_acquire() && fm08_ai_control.in_flight==1);
    CHECK(fm08_ai_generation_begin(2)==0 && fm08_ai_control.gate==0 && fm08_ai_events.enabled==0);
    CHECK(fm08_ai_generation_begin(2)==0 && fm08_ai_control.phase==1);
    CHECK(!fm08_ai_observation_acquire());
    CHECK(fm08_ai_generation_ready(2,456,1)==0 && fm08_ai_control.phase==1);
    fm08_ai_observation_release();CHECK(fm08_ai_control.in_flight==0);
    CHECK(fm08_ai_generation_ready(2,456,1)==1 && fm08_ai_events.generation==2);
    CHECK(fm08_ai_events.count==0 && fm08_ai_control.world_token==456);
    generation=fm08_ai_control.generation;flight=fm08_ai_control.in_flight;
    CHECK(fm08_ai_generation_begin(generation)==-1 && fm08_ai_control.gate==0);
    CHECK(fm08_ai_control.in_flight==flight);
    CHECK(fm08_ai_generation_begin(3)==1);
    CHECK(fm08_ai_generation_ready(2,123,1)==-1 && fm08_ai_control.gate==0);
    CHECK(fm08_ai_generation_begin(4)==1 && fm08_ai_generation_ready(4,0,1)==-1);
    CHECK(fm08_ai_generation_begin(5)==1 && fm08_ai_generation_ready(5,789,1)==1);
    fm08_ai_control.in_flight=1024;CHECK(!fm08_ai_observation_acquire() && fm08_ai_control.in_flight==1024);fm08_ai_control.in_flight=0;
    fm08_ai_diagnostic_disable();CHECK(fm08_ai_control.gate==0 && !fm08_ai_events.enabled && !fm08_ai_observation_acquire());
    if(argc==2){
        FILE *file=NULL;unsigned char *raw;long bytes;IMAGE_SECTION_HEADER *section;
        CHECK(fopen_s(&file,argv[1],"rb")==0 && file!=NULL);
        CHECK(fseek(file,0,SEEK_END)==0);bytes=ftell(file);CHECK(bytes>0x1000 && bytes<50000000);
        CHECK(fseek(file,0,SEEK_SET)==0);raw=(unsigned char *)malloc((size_t)bytes);CHECK(raw!=NULL);
        CHECK(fread(raw,1,(size_t)bytes,file)==(size_t)bytes);CHECK(fclose(file)==0);
        dos=(IMAGE_DOS_HEADER *)raw;CHECK(dos->e_magic==IMAGE_DOS_SIGNATURE && dos->e_lfanew>=0x40 && dos->e_lfanew<0x1000);
        pe=(IMAGE_NT_HEADERS32 *)(raw+dos->e_lfanew);CHECK(pe->FileHeader.NumberOfSections<=96 && pe->OptionalHeader.SizeOfImage==0x1804000);
        CHECK(pe->OptionalHeader.SizeOfHeaders<=0x1000);
        memset(image,0,0x1804000);memcpy(image,raw,pe->OptionalHeader.SizeOfHeaders);
        section=IMAGE_FIRST_SECTION(pe);
        for(i=0;i<pe->FileHeader.NumberOfSections;++i){
            CHECK(section[i].PointerToRawData+section[i].SizeOfRawData<=(uint32_t)bytes);
            CHECK(section[i].VirtualAddress+section[i].SizeOfRawData<=0x1804000);
            memcpy(image+section[i].VirtualAddress,raw+section[i].PointerToRawData,section[i].SizeOfRawData);
        }
        CHECK(fm08_ai_diagnostic_preflight(image,0x1804000));
        for(i=0;i<4;++i){image[offsets[i]]^=1;CHECK(!fm08_ai_diagnostic_preflight(image,0x1804000));image[offsets[i]]^=1;}
    }
    printf("PASS %u owned preflight/generation assertions; no actual install or FM process\n",checks);return 0;
}
