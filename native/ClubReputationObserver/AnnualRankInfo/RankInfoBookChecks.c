#include "ReputationRankInfoBook.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks,failures,refusals;
static void check(int value){++checks;if(!value)++failures;}
static void refuse(fm08_reputation_rankinfo_owner *owner,unsigned epoch,unsigned token,const void *data,unsigned bytes)
{
    fm08_reputation_rankinfo_lease value,sentinel;memset(&sentinel,0xA7,sizeof sentinel);value=sentinel;
    check(fm08_reputation_rankinfo_book_publish(owner,epoch,token,data,bytes)==-1);
    check(fm08_reputation_rankinfo_owner_acquire(owner,1301396,2009,&value)==-1&&!memcmp(&value,&sentinel,sizeof value));++refusals;
}
int main(int argc,char **argv)
{
    static const int uids[3]={1301394,1301396,99000001};
    fm08_reputation_rankinfo_owner *owner;fm08_reputation_rankinfo_lease scope;
    unsigned char *image,*bad,*before;unsigned bytes,h[8],i,y,c,l;
    short counts[3][3][11];long length;FILE *f;
    if(argc!=2)return 2;f=fopen(argv[1],"rb");if(!f)return 3;
    if(fseek(f,0,SEEK_END)||(length=ftell(f))<32||length>(long)(FM08_REP_BOOK_HEADER+FM08_REP_RANK_YEARS*sizeof(fm08_uefa_qualifying_state))||fseek(f,0,SEEK_SET))return 3;
    bytes=(unsigned)length;image=malloc(bytes);bad=malloc(bytes+1);before=malloc(bytes);if(!image||!bad||!before)return 3;
    check(fread(image,1,bytes,f)==bytes&&fgetc(f)==EOF);fclose(f);memcpy(before,image,bytes);memcpy(h,image,32);
    check(h[3]==7&&h[5]==3&&h[6]==2007&&h[7]==2009);
    owner=fm08_reputation_rankinfo_owner_create();check(owner!=NULL);
    check(fm08_reputation_rankinfo_owner_begin_world(owner,7)==1);
    refuse(owner,7,h[4],NULL,bytes);refuse(owner,7,h[4],image,0);refuse(owner,7,h[4],image,31);
    refuse(owner,7,h[4],image,bytes-1);memcpy(bad,image,bytes);bad[bytes]=0;refuse(owner,7,h[4],bad,bytes+1);
    refuse(owner,8,h[4],image,bytes);refuse(owner,7,h[4]+1,image,bytes);
    for(i=0;i<8;++i){memcpy(bad,image,bytes);((unsigned *)bad)[i]++;refuse(owner,7,h[4],bad,bytes);}
    memcpy(bad,image,bytes);((unsigned *)bad)[5]=0;refuse(owner,7,h[4],bad,bytes);
    memcpy(bad,image,bytes);((unsigned *)bad)[5]=302;refuse(owner,7,h[4],bad,bytes);
    memcpy(bad,image,bytes);((unsigned *)(bad+32))[0]=0;refuse(owner,7,h[4],bad,bytes);
    memcpy(bad,image,bytes);((fm08_uefa_qualifying_state *)(bad+32))[1].season=2007;refuse(owner,7,h[4],bad,bytes);
    memcpy(bad,image,bytes);((fm08_uefa_qualifying_state *)(bad+32))[0].pairs[0][0]=0;refuse(owner,7,h[4],bad,bytes);
    check(fm08_reputation_rankinfo_book_publish(owner,7,h[4],image,bytes)==1);
    for(y=0;y<3;++y)for(c=0;c<3;++c){
        check(fm08_reputation_rankinfo_owner_acquire(owner,uids[c],(int)(2007+y),&scope)==1);
        memcpy(counts[y][c],scope.counts,sizeof scope.counts);
        check(fm08_reputation_rankinfo_owner_release(owner,scope.lease)==1);
    }
    check(counts[1][1][10]==8&&counts[2][1][10]==5&&counts[2][2][10]==23);
    check(fm08_reputation_rankinfo_owner_begin_annual(owner,7,h[4])==1);
    memcpy(bad,image,bytes);((fm08_uefa_qualifying_state *)(bad+32))[1].season=2007;refuse(owner,7,h[4],bad,bytes);
    check(fm08_reputation_rankinfo_book_publish(owner,7,h[4],image,bytes)==1);
    check(!memcmp(image,before,bytes));
    check(fm08_reputation_rankinfo_owner_begin_world(owner,8)==1&&fm08_reputation_rankinfo_owner_destroy(owner)==1);
    printf("{\"Status\":\"%s\",\"Checks\":%u,\"Refusals\":%u,\"Years\":3,\"CountRows\":99,\"Counts\":[",
        failures?"FAIL":"PASS_MANAGED_WIRE_NATIVE_OWNER_COMPLETE_THREE_YEAR_BOOK",checks,refusals);
    for(y=0;y<3;++y){if(y)printf(",");printf("[");for(c=0;c<3;++c){if(c)printf(",");printf("[");
        for(l=0;l<11;++l)printf("%s%d",l?",":"",counts[y][c][l]);printf("]");}printf("]");}
    printf("],\"Failures\":%u}\n",failures);free(image);free(bad);free(before);return failures?1:0;
}
