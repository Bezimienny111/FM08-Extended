#include "Fm08UefaSuperCupBinding.h"
#include <stdio.h>
#include <string.h>
static int checks,errors,mode=1,valid=1,built,refreshes,adds,nested,stock_calls,failures;
static int comp,other,cl,el,oldcl,oldel;
#define REQUIRE(x) do{++checks;if(!(x)){printf("FAIL line%d %s\n",__LINE__,#x);++errors;}}while(0)
static int __cdecl prep(void *ctx,const void *c,fm08_uefa_supercup_binding *b)
{(void)ctx;if(c!=&comp)return 0;if(mode==1){b->champions=&cl;b->europe=&el;b->pair.epoch=19;b->token=37;}return mode;}
static int __cdecl check(void *ctx,const void *c,const fm08_uefa_supercup_binding *b)
{(void)ctx;return valid&&c==&comp&&b->champions==&cl&&b->europe==&el&&b->pair.epoch==19&&b->token==37;}
static unsigned int __fastcall add(void *array,void *unused,const void **p)
{(void)array;(void)unused;++adds;if(stock_calls)REQUIRE(*p==&oldcl||*p==&oldel);else REQUIRE(*p==&cl||*p==&el);return 0x12345678u;}
static void __fastcall build(void *c,void *unused)
{
    const void *p=&oldel,*q=&oldcl;(void)unused;
    if(c==&other){++stock_calls;REQUIRE(fm08_uefa_supercup_add_europe(NULL,NULL,&p)==0x12345678u);--stock_calls;return;}
    if(mode!=1){++stock_calls;REQUIRE(fm08_uefa_supercup_add_europe(NULL,NULL,&p)==0x12345678u);--stock_calls;return;}
    if(nested)fm08_uefa_supercup_build(&other,NULL);
    REQUIRE(fm08_uefa_supercup_add_europe(NULL,NULL,&p)==0x12345678u);REQUIRE(p==&oldel);
    REQUIRE(fm08_uefa_supercup_add_champions(NULL,NULL,&q)==0x12345678u);REQUIRE(q==&oldcl);built=1;
}
static int __cdecl inspect(void *ctx,const void *c,const fm08_uefa_supercup_binding *b)
{(void)ctx;(void)c;(void)b;return built;}
static int __cdecl refresh(void *ctx,void *c,const fm08_uefa_supercup_binding *b)
{(void)ctx;(void)b;++refreshes;fm08_uefa_supercup_build(c,NULL);return 1;}
static void __cdecl failure(void *ctx,int code){(void)ctx;REQUIRE(code<=-141&&code>=-147);++failures;}
int main(void)
{
    fm08_uefa_supercup_api a={1,NULL,prep,check,build,add,inspect,refresh,failure},bad=a;
    const void *slot=&oldcl;int n;
    bad.add=NULL;REQUIRE(!fm08_uefa_supercup_configure(&bad));REQUIRE(fm08_uefa_supercup_configure(&a));
    mode=0;fm08_uefa_supercup_build(&comp,NULL);REQUIRE(adds==1&&!failures&&!built);
    mode=-1;n=adds;fm08_uefa_supercup_build(&comp,NULL);REQUIRE(adds==n&&failures==1);
    mode=1;valid=0;fm08_uefa_supercup_build(&comp,NULL);REQUIRE(adds==n&&failures==2);
    valid=1;nested=1;fm08_uefa_supercup_build(&comp,NULL);REQUIRE(built&&adds==n+3&&failures==2);
    ++stock_calls;REQUIRE(fm08_uefa_supercup_add_champions(NULL,NULL,&slot)==0x12345678u);--stock_calls;
    REQUIRE(slot==&oldcl);REQUIRE(fm08_uefa_supercup_sync(&comp)==0&&!refreshes);
    built=2;REQUIRE(fm08_uefa_supercup_sync(&comp)==0&&!refreshes);
    built=0;REQUIRE(fm08_uefa_supercup_sync(&comp)==1&&refreshes==1&&built==1);
    n=adds;REQUIRE(fm08_uefa_supercup_sync(&comp)==0&&refreshes==1&&adds==n);
    valid=0;REQUIRE(fm08_uefa_supercup_sync(&comp)==-1&&refreshes==1&&adds==n);
    printf("PASS %d SuperCup scoped native-call ABI and idempotency checks; errors%d\n",checks,errors);return errors?1:0;
}
