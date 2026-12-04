/* Reuse the retained caller/lease fixtures; execute the original BYTE array
 * getter instead of its full-integer mock for this ABI regression. */
#define main retained_full_integer_main
#include "RankInfoQueryChecks.c"
#undef main
#include "RankInfoByteFixture.h"

static int expected_index;
static unsigned raw_calls,alias_rows,byte_cases;
static unsigned char __fastcall tracked_original(const void *self,void *unused,int index,void *out,signed char *maximum)
{
    check(index==expected_index);++raw_calls;
    return original(self,unused,index,out,maximum);
}
int main(void)
{
    static const unsigned upper[]={0,0x100,0x12345600,0x80000000,0xA7A7A700,0xFFFFFF00};
    static const unsigned char miss_tail[]={0x30,0xC0,0x5E,0x5F,0x5D,0x5B,0x83,0xC4,0x20,0xC2,0x0C,0};
    fm08_reputation_rankinfo_query_api api={2,NULL,host_vtable,acquire,held,release,tracked_original};
    unsigned y,p,b,pattern,l,before;int decision,raised,raw;unsigned char output[16],expected[16];
    void *vectors[2][11],*array_code;signed char maximum;
    query=(query_fn)code(query_raw,sizeof query_raw,miss_tail,sizeof miss_tail);
    writer=(writer_fn)code(writer_raw,sizeof writer_raw,miss_tail,0);
    array_code=code(byte_array_raw,sizeof byte_array_raw,miss_tail,0);
    for(cup=0;cup<3;++cup){reset();
        list_vtable[0x2C/4]=(UINT_PTR)array_code;
        for(y=0;y<2;++y){
            for(l=0;l<11;++l)vectors[y][l]=rows[y][l];
            *(void ***)(hosts[y]+0x1F8)=vectors[y];
        }
        for(y=0;y<2;++y)for(p=0;p<sizeof upper/sizeof upper[0];++p)for(b=0;b<256;++b)for(pattern=0;pattern<3;++pattern){
            raw=(int)(upper[p]|b);expected_index=raw;before=raw_calls;
            memset(output,0x5B,sizeof output);memset(expected,0x5B,sizeof expected);maximum=-7;
            if(b<11&&pattern!=2){memcpy(expected,rows[y][b],16);memcpy(expected,&historical_counts[y][cup][b],2);}
            decision=run(&api,hosts[y],raw,pattern==2?NULL:output,pattern==1?NULL:&maximum,&raised);
            check(!raised&&!active);
            if(b<11||pattern==2){
                check(decision==1&&raw_calls==before+1);
                check(maximum==(pattern==1?-7:11));
                if(b<11&&p&&pattern!=2)++alias_rows;
            }else check(decision==0&&raw_calls==before&&maximum==-7);
            check(!memcmp(output,expected,16));
            ++byte_cases;
        }
    }
    /* Existing validation/exception behavior must still release its lease. */
    cup=0;
    for(b=1;b<=24;++b){reset();bad=(int)b;expected_index=9;
        memset(output,0x5B,sizeof output);memset(expected,0x5B,sizeof expected);maximum=-7;before=releases;
        decision=run(&api,hosts[0],9,output,&maximum,&raised);
        check((b==11||b==16||b==17||b==24)?raised:!raised&&decision==-1);
        check(!active&&releases==before+1&&maximum==-7&&!memcmp(output,expected,16));
    }
    check(grants==releases&&!active);
    printf("{\"Status\":\"%s\",\"Checks\":%u,\"ByteCases\":%u,\"AliasRows\":%u,\"RawOriginalCalls\":%u,\"Grants\":%u,\"Releases\":%u,\"Failures\":%u}\n",
        failures?"FAIL":"PASS_ORIGINAL_X86_BYTE_INDEX_AND_MAX_ONLY_ABI",checks,byte_cases,alias_rows,raw_calls,grants,releases,failures);
    VirtualFree((void *)query,0,MEM_RELEASE);VirtualFree((void *)writer,0,MEM_RELEASE);VirtualFree(array_code,0,MEM_RELEASE);
    return failures?1:0;
}
