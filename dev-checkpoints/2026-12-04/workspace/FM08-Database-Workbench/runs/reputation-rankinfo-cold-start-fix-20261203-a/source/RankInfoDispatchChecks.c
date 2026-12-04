#define RANKINFO_GATE_MAIN retained_gate_main
#include "RankInfoGateChecks.c"
#undef RANKINFO_GATE_MAIN
#include "ReputationRankInfoDispatch.h"

static DWORD entry_error;static unsigned dispatch_snapshots,dispatch_holds;
static unsigned char __fastcall dispatch_original(const void *self,void *unused,int index,void *out,signed char *maximum)
{
    unsigned char result;entry_error=GetLastError();
    if(bad==16){SetLastError(0xE16);RaiseException(0xE1234567,0,0,NULL);}
    result=original(self,unused,index,out,maximum);SetLastError(0xDA7A);return result;
}
static int __cdecl dispatch_snapshot(void *unused,int id,fm08_uefa_picker_binding_snapshot *s)
{++dispatch_snapshots;SetLastError(0xBAD2);return query_snapshot(unused,id,s);}
static void __cdecl dispatch_hold(int reason,int kind)
{check(reason==-241&&kind==0);++dispatch_holds;RaiseException(0xE2345678,0,0,NULL);}
static int dispatch_run(const void *self,int index,void *out,signed char *maximum,unsigned caller,int *raised)
{
    int result=-99;*raised=0;
    __try{result=caller?fm08_reputation_rankinfo_dispatch_with_caller(self,index,out,maximum,caller):
        fm08_reputation_rankinfo_dispatch(self,NULL,index,out,maximum);}
    __except((GetExceptionCode()==0xE1234567||GetExceptionCode()==0xE2345678)?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH)
        {*raised=GetExceptionCode()==0xE1234567?1:2;}
    return result;
}
int main(int argc,char **argv)
{
    fm08_reputation_rankinfo_dispatch_api a={0};unsigned y,l,before,old_snapshots,projected=0;
    unsigned char out[16],expected[16],foreign[0x208];signed char maximum;int raised,result;DWORD error;
    char *args[3];if(argc!=2)return 2;args[0]=argv[0];args[1]=argv[1];args[2]="7";
    if(retained_gate_main(3,args))return 3;
    gate_frame.mode=1;*(unsigned short *)(hosts[0]+0xD8)=2008;
    a.abi=1;a.owner=gate_owner;a.competition_vtable=host_vtable;a.frame=frame;
    a.snapshot=dispatch_snapshot;a.original=dispatch_original;a.hold=dispatch_hold;
    a.owner=NULL;check(!fm08_reputation_rankinfo_dispatch_configure(&a));a.owner=gate_owner;
    check(fm08_reputation_rankinfo_dispatch_configure(&a)==1&&!fm08_reputation_rankinfo_dispatch_configure(&a));
    for(cup=0;cup<3;++cup){
        reset();*(unsigned short *)(hosts[0]+0xD8)=2008;*(unsigned short *)(hosts[1]+0xD8)=2009;
        for(y=0;y<2;++y)for(l=0;l<11;++l){
            /* Owner-selected rows, independently checked against all 99 J rows by the book test. */
            fm08_reputation_rankinfo_lease pin={0};
            check(fm08_reputation_rankinfo_owner_acquire(gate_owner,uid(),2008+(int)y,&pin)==1);
            memcpy(expected,rows[y][l],16);memcpy(expected,&pin.counts[l],2);
            check(fm08_reputation_rankinfo_owner_release(gate_owner,pin.lease)==1);
            memset(out,0x55,16);maximum=-7;SetLastError(0xABCD);
            result=dispatch_run(hosts[y],(int)(l|0x123400),out,&maximum,0,&raised);error=GetLastError();
            check(result==1&&!raised&&maximum==11&&!memcmp(out,expected,16));
            check(entry_error==0xABCD&&error==0xDA7A);++projected;
        }
    }
    cup=1;reset();*(unsigned short *)(hosts[0]+0xD8)=2008;*(unsigned short *)(hosts[1]+0xD8)=2009;
    maximum=-7;check(dispatch_run(hosts[0],10,out,&maximum,0,&raised)==1&&!raised&&*(short *)out==8);
    check(dispatch_run(hosts[1],10,out,&maximum,0,&raised)==1&&!raised&&*(short *)out==5);
    before=originals;bad=16;SetLastError(0xABCD);result=dispatch_run(hosts[1],10,out,&maximum,0,&raised);error=GetLastError();
    check(result==-99&&raised==1&&error==0xE16);bad=0;check(originals==before);
    check(fm08_reputation_rankinfo_owner_begin_archive(gate_owner,7,gate_frame.token)==1);
    check(fm08_reputation_rankinfo_owner_finish_archive(gate_owner,7,gate_frame.token)==1);
    memcpy(foreign,hosts[1],sizeof foreign);before=originals;old_snapshots=dispatch_snapshots;
    check(dispatch_run(foreign,10,out,&maximum,0,&raised)==-99&&raised==2&&originals==before&&dispatch_snapshots>old_snapshots);
    gate_frame.mode=0;before=originals;SetLastError(0xABCD);
    check(dispatch_run(hosts[1],10,out,&maximum,0,&raised)==1&&!raised&&originals==before+1&&*(short *)out==6);
    check(entry_error==0xABCD&&GetLastError()==0xDA7A);
    gate_frame.mode=2;gate_frame.epoch=8;check(fm08_reputation_rankinfo_owner_begin_world(gate_owner,8)==1);
    before=originals;old_snapshots=dispatch_snapshots;
    check(dispatch_run((void *)1,10,out,&maximum,0,&raised)==-99&&raised==2&&originals==before&&dispatch_snapshots==old_snapshots);
    check(dispatch_run((void *)1,11,out,&maximum,0,&raised)==-99&&raised==2&&originals==before&&dispatch_snapshots==old_snapshots);
    SetLastError(0xABCD);check(dispatch_run(hosts[1],10,out,&maximum,0xD6C976,&raised)==1&&!raised&&*(short *)out==6);
    check(entry_error==0xABCD&&GetLastError()==0xDA7A);
    check(dispatch_run(hosts[1],123456,NULL,&maximum,0xD6C94F,&raised)==1&&!raised&&maximum==11);
    before=originals;check(dispatch_run((void *)1,10,out,&maximum,0xD6B978,&raised)==-99&&raised==2&&originals==before);
    check(projected==66&&dispatch_holds==4);
    printf("{\"Status\":\"%s\",\"Checks\":%u,\"Rows\":%u,\"Holds\":%u,\"Failures\":%u}\n",
        failures?"FAIL":"PASS_TYPED_DISPATCH_CURRENT_ARCHIVE_BYTE_INDEX_LASTERROR_AND_HELD_WARMER_NOT_INSTALLED",checks,projected,dispatch_holds,failures);
    return failures?1:0;
}
