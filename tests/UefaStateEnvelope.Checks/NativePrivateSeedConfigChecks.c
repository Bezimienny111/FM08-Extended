#include "Fm08UefaPrivateInstall.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int checks;
static void need(int ok,const char *why){++checks;if(!ok){fprintf(stderr,"FAIL %s\n",why);exit(1);}}
int main(int argc,char **argv)
{
    unsigned char seed[8256],code[4096]={0};FILE *f;int c,i;
    struct {unsigned int before[16];fm08_uefa_runtime_config config;unsigned int after[16];} value;
    fm08_uefa_runtime_config unchanged;void *owned_vtable[1]={(void *)1};
    need(argc==2,"runtime seed argument");f=fopen(argv[1],"rb");need(f!=NULL,"real package seed opened");
    need(fread(seed,1,sizeof seed,f)==sizeof seed&&fgetc(f)==EOF,"exact8256byte runtime seed");fclose(f);
    memset(&value,0xA5,sizeof value);
    need(fm08_uefa_private_seed_config(seed,sizeof seed,code,&value.config)==1,"actual installer decoder accepts deployed seed");
    for(i=0;i<16;++i)need(value.before[i]==0xA5A5A5A5&&value.after[i]==0xA5A5A5A5,"configuration canaries unchanged");
    for(c=0;c<3;++c){
        const unsigned char *part=seed+12+c*(12+36*sizeof(fm08_uefa_rank_row));
        need(value.config.bracket_decisions[c]==*(const unsigned int *)(part+8),"bracket settings not overwritten by UID copy");
        need(!memcmp(value.config.phase_seed[c],part+12,sizeof value.config.phase_seed[c]),"full36row matrix identical to deployed seed");
        for(i=0;i<36;++i)need(value.config.slot_uids[c][i]==*(const int *)(part+12+i*sizeof(fm08_uefa_rank_row)),"exact108participant UID projection");
    }
    need(value.config.original_completion&&value.config.league_vtable&&value.config.cup_vtable&&value.config.discipline
        &&value.config.original_result&&value.config.competition_lookup,"adjacent callbacks intact");
    unchanged=value.config;need(!fm08_uefa_private_seed_config(seed,sizeof seed-1,code,&value.config)&&!memcmp(&unchanged,&value.config,sizeof unchanged),"truncated seed refuses without output writes");
    /* Configure's only native-address dereference is base_vtable[0]; supply
     * an owned cell. No callback or FM address is executed by this validator. */
    value.config.factory.base_vtable=owned_vtable;
    need(fm08_uefa_runtime_configure(&value.config)==1,"actual runtime accepts actual installer configuration");
    printf("PASS %d actual startup seed/configuration checks OWNED_X86_NOT_FM\n",checks);return 0;
}
