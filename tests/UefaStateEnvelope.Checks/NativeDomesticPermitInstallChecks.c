#include "../../native/EnglandDomesticPermit/DomesticPermitInstall.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL%d: %s\n",__LINE__,#x);return 1;}}while(0)
static int __cdecl enter_fixture(void){return 1;}
static void __cdecl leave_fixture(void){}
int main(int argc,char **argv)
{
    FILE *f;unsigned char *raw,*image;long n;size_t read_count;IMAGE_DOS_HEADER *dos;
    IMAGE_NT_HEADERS32 *pe;IMAGE_SECTION_HEADER *sections;unsigned i;
    uint32_t generation=1;unsigned char ready=1,old;
    const uint32_t sites[]={0x502340,0x821650,0x821640,0x81D4C0,0x821520};
    CHECK(argc==2);
    CHECK(fopen_s(&f,argv[1],"rb")==0 && f!=NULL);
    CHECK(fseek(f,0,SEEK_END)==0);n=ftell(f);CHECK(n>0 && n<32000000);
    CHECK(fseek(f,0,SEEK_SET)==0);raw=(unsigned char *)malloc((size_t)n);CHECK(raw!=NULL);
    read_count=fread(raw,1,(size_t)n,f);CHECK(read_count==(size_t)n);CHECK(fclose(f)==0);
    dos=(IMAGE_DOS_HEADER *)raw;CHECK(dos->e_magic==IMAGE_DOS_SIGNATURE && dos->e_lfanew>0 && dos->e_lfanew<0x1000);
    pe=(IMAGE_NT_HEADERS32 *)(raw+dos->e_lfanew);CHECK(pe->OptionalHeader.SizeOfImage==0x1804000u);
    image=(unsigned char *)VirtualAlloc(NULL,0x1804000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);CHECK(image!=NULL);
    memcpy(image,raw,pe->OptionalHeader.SizeOfHeaders);sections=IMAGE_FIRST_SECTION(pe);
    for(i=0;i<pe->FileHeader.NumberOfSections;++i){
        CHECK(sections[i].PointerToRawData+sections[i].SizeOfRawData<=(uint32_t)n);
        CHECK(sections[i].VirtualAddress+sections[i].SizeOfRawData<=0x1804000u);
        memcpy(image+sections[i].VirtualAddress,raw+sections[i].PointerToRawData,sections[i].SizeOfRawData);
    }
    CHECK(fm08_domestic_permit_preflight(image,0x1804000u)==1);
    for(i=0;i<sizeof(sites)/sizeof(sites[0]);++i){old=image[sites[i]];image[sites[i]]^=1;
        CHECK(fm08_domestic_permit_preflight(image,0x1804000u)==0);image[sites[i]]=old;}
    CHECK(fm08_domestic_permit_preflight(image,0x1804000u)==1);
    CHECK(fm08_domestic_permit_preflight(image,0x1804000u-1)==0);
    CHECK(fm08_domestic_permit_preflight(NULL,0x1804000u)==0);
    CHECK(fm08_domestic_permit_preflight((const unsigned char *)1,0x1804000u)==0);
    CHECK(fm08_domestic_permit_install_before_entry(0,0,NULL,NULL,NULL,NULL)==0);
    CHECK(fm08_domestic_permit_install_before_entry(1,0,&generation,&ready,enter_fixture,leave_fixture)==-2);
    CHECK(fm08_domestic_permit_install_before_entry(1,1,NULL,&ready,enter_fixture,leave_fixture)==-2);
    CHECK(fm08_domestic_permit_install_before_entry(1,1,&generation,&ready,NULL,leave_fixture)==-2);
    /* This executable is not FM: even held+callbacks cannot pass image preflight.
     * No actual install or patch path executes in this fixture. */
    CHECK(fm08_domestic_permit_install_before_entry(1,1,&generation,&ready,enter_fixture,leave_fixture)==-3);
    printf("PASS %u owned private preflight checks; no live FM install\n",checks);return 0;
}
