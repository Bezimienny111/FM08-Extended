#include "ReputationRankInfoRuntime.h"
#include "ReputationRankInfoCounts.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks,failures;static void check(int v){++checks;if(!v)++failures;}
static void __cdecl wait_reader(void){check(0);}
static void stage(const unsigned char *book,unsigned bytes)
{
    fm08_reputation_rankinfo_control_state *s=&fm08_reputation_rankinfo_control;
    check(s->phase==1&&!s->decision&&!s->image_bytes);memcpy(s->image,book,bytes);s->image_bytes=bytes;s->decision=1;
}
int main(int argc,char **argv)
{
    fm08_reputation_rankinfo_control_state *s=&fm08_reputation_rankinfo_control;
    fm08_reputation_rankinfo_owner *owner;fm08_reputation_rankinfo_lease pin={0};unsigned char *book,*old,*saved_image;
    unsigned bytes=32+3*sizeof(fm08_uefa_qualifying_state),old_bytes=32+2*sizeof(fm08_uefa_qualifying_state),token;
    unsigned char header[64];FILE *f;int which;short counts[3][11];
    if(argc!=3)return 2;which=atoi(argv[2]);check(which>=0&&which<=2);
    f=fopen(argv[1],"rb");if(!f)return 3;book=malloc(bytes);old=malloc(old_bytes);saved_image=malloc(bytes);
    if(!book||!old||!saved_image){fclose(f);return 3;}
    check(fread(book,1,bytes,f)==bytes&&fgetc(f)==EOF);fclose(f);
    token=((unsigned *)book)[4];check(((unsigned *)book)[3]==7&&((unsigned *)book)[5]==3);
    memcpy(old,book,old_bytes);((unsigned *)old)[2]=old_bytes;((unsigned *)old)[5]=2;((unsigned *)old)[7]=2008;
    check(fm08_reputation_rankinfo_runtime_configure()==1);owner=fm08_reputation_rankinfo_runtime_owner();check(owner!=NULL);
    check(fm08_reputation_rankinfo_plan_begin(7,token,1,1,wait_reader)==1);
    check(s->phase==0&&s->kind==2&&s->generation==1&&s->thread==GetCurrentThreadId());
    check(fm08_reputation_rankinfo_owner_mutation_ready(owner,7,token,0)==1&&fm08_reputation_rankinfo_owner_enter(owner,&pin)==-1);
    check(fm08_reputation_rankinfo_plan_prepare(7,token,1,1)==1&&s->serial==1&&s->phase==1);
    stage(old,old_bytes);check(fm08_reputation_rankinfo_plan_complete(7,token,1,1)==1&&s->phase==2&&s->years==2);
    check(fm08_reputation_rankinfo_owner_acquire(owner,1301396,2008,&pin)==1&&pin.counts[10]==8);
    check(fm08_reputation_rankinfo_owner_release(owner,pin.lease)==1);
    check(fm08_reputation_rankinfo_plan_begin(7,token,2,0,wait_reader)==1&&s->phase==0&&s->kind==3);
    check(fm08_reputation_rankinfo_owner_mutation_ready(owner,7,token,1)==1&&fm08_reputation_rankinfo_owner_enter(owner,&pin)==-1);
    check(fm08_reputation_rankinfo_plan_prepare(7,token,2,0)==1&&s->serial==2);
    if(which==1){
        check(fm08_reputation_rankinfo_plan_complete(7,token,2,0)==0&&s->phase==-10);
        check(fm08_reputation_rankinfo_owner_enter(owner,&pin)==-1);
    }else if(which==2){
        fm08_uefa_qualifying_state *graphs=(fm08_uefa_qualifying_state *)(book+32);
        memcpy(&graphs[1],&graphs[0],sizeof graphs[1]);graphs[1].season=2008;
        check(fm08_reputation_rankinfo_counts(&graphs[1],sizeof graphs[1],counts)==1&&counts[1][10]==6);
        stage(book,bytes);check(fm08_reputation_rankinfo_plan_complete(7,token,2,0)==0&&s->phase==-11);
        check(fm08_reputation_rankinfo_owner_enter(owner,&pin)==-1);
    }else{
        stage(book,bytes);check(fm08_reputation_rankinfo_plan_complete(7,token,2,0)==1&&s->phase==2&&s->years==3&&s->last==2009);
        check(fm08_reputation_rankinfo_owner_acquire(owner,1301396,2008,&pin)==1&&pin.counts[10]==8);
        check(fm08_reputation_rankinfo_owner_release(owner,pin.lease)==1);
        check(fm08_reputation_rankinfo_owner_acquire(owner,1301396,2009,&pin)==1&&pin.counts[10]==5);
        check(fm08_reputation_rankinfo_owner_release(owner,pin.lease)==1);
        memcpy(header,s,sizeof header);memcpy(saved_image,s->image,bytes);
        check(fm08_reputation_rankinfo_plan_begin(7,token,3,0,wait_reader)==1&&s->phase==0&&s->serial==2);
        check(fm08_reputation_rankinfo_plan_cancel(7,token,3)==1);
        check(!memcmp(header,s,sizeof header)&&!memcmp(saved_image,s->image,bytes));
        check(fm08_reputation_rankinfo_owner_acquire(owner,1301396,2009,&pin)==1&&pin.counts[10]==5);
        check(fm08_reputation_rankinfo_owner_release(owner,pin.lease)==1);
    }
    printf("{\"Status\":\"%s\",\"Case\":%d,\"Checks\":%u,\"Failures\":%u}\n",
        failures?"FAIL":"PASS_INITIAL_ANNUAL_COUNT_BOOK_PUBLICATION_AND_ALREADY_PREPARED_RESUME_NOT_INSTALLED",which,checks,failures);
    free(book);free(old);free(saved_image);return failures?1:0;
}
