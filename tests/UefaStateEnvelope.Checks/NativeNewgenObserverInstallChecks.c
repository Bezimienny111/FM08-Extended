#include "../../native/NewgenRoleShaping/FactoryObserverInstall.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* This OWNED image buffer is never executable and is not a game process. */
int main(int argc,char **argv)
{
    static const uint32_t calls[]={0x8828F8,0x882957,0x8829A7,0x8829F7,
        0x882A47,0x882A97,0x882AE9,0x882B37,0x883BC8,0x883F05,
        0x8840B5,0x8843AF,0x884491};
    static const struct {unsigned int address, size;} spans[]={
        {0x883F0A,28},{0x8840BA,27},{0x8843B4,25},{0x87FB54,3}
    };
    unsigned char *image,original;
    unsigned int i,j,checks=0;
    FILE *f;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL %u: %s\n",__LINE__,#x);return 1;} } while(0)
    CHECK(argc==2);
    image=(unsigned char *)malloc(0x1804000);
    CHECK(image!=NULL);
    f=fopen(argv[1],"rb");CHECK(f!=NULL);
    CHECK(fread(image,1,0x1804000,f)==0x1804000);CHECK(fgetc(f)==EOF);fclose(f);
    CHECK(fm08_newgen_factory_observer_preflight(image,0x1804000)==1);
    CHECK(fm08_newgen_factory_observer_preflight(NULL,0x1804000)==0);
    CHECK(fm08_newgen_factory_observer_preflight(image,0x1803FFF)==0);
    CHECK(fm08_newgen_factory_observer_preflight(image,0x1804001)==0);
    for(i=0;i<6;++i){
        original=image[0x482523+i];image[0x482523+i]^=1;
        CHECK(fm08_newgen_factory_observer_preflight(image,0x1804000)==0);
        image[0x482523+i]=original;
    }
    for(i=0;i<sizeof calls/sizeof calls[0];++i){
        unsigned int at=calls[i]-0x400000;
        original=image[at];image[at]=0x90;
        CHECK(fm08_newgen_factory_observer_preflight(image,0x1804000)==0);image[at]=original;
        image[at+1]^=1;CHECK(fm08_newgen_factory_observer_preflight(image,0x1804000)==0);image[at+1]^=1;
    }
    CHECK(fm08_newgen_factory_observer_preflight(image,0x1804000)==1);
    for(i=0;i<sizeof spans/sizeof spans[0];++i){
        for(j=0;j<spans[i].size;++j){
            unsigned int at=spans[i].address-0x400000+j;
            image[at]^=1;
            CHECK(fm08_newgen_factory_observer_preflight(image,0x1804000)==0);
            image[at]^=1;
        }
    }
    CHECK(fm08_newgen_factory_observer_preflight(image,0x1804000)==1);
    CHECK(fm08_newgen_factory_events.enabled==0 && fm08_newgen_factory_events.count==0);
    /* Installer is deliberately not invoked: owned preflight evidence only. */
    printf("PASS %u original-PE preflight checks; no installer invocation or FM process access\n",checks);
    free(image);
    return 0;
}
