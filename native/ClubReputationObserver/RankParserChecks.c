#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "RankParserFixture.h"

typedef struct { unsigned mask;unsigned char value[3]; } xml_rank;
typedef void (__stdcall *parse_fn)(unsigned,unsigned,xml_rank *,unsigned char *);
typedef void (__fastcall *append_fn)(void *,void *,unsigned char **);
static unsigned checks,failures,append_count,allocation_count;
static unsigned char allocated[5],last_row[5];
static void check(int ok){++checks;if(!ok)++failures;}
static int attribute(unsigned id)
{
    if(id==0x63726b20u)return 0;
    if(id==0x6867726bu)return 1;
    if(id==0x6c77726bu)return 2;
    ++failures;return 0;
}
static unsigned char __fastcall present(xml_rank *xml,void *unused,unsigned id)
{(void)unused;return (unsigned char)((xml->mask>>attribute(id))&1u);}
static unsigned char *__fastcall select_value(xml_rank *xml,void *unused,unsigned id)
{int index=attribute(id);(void)unused;check((xml->mask&(1u<<index))!=0);return xml->value+index;}
static unsigned char __fastcall byte_value(unsigned char *value,void *unused)
{(void)unused;return *value;}
static void *__cdecl allocate_five(unsigned bytes)
{check(bytes==5);++allocation_count;memset(allocated,0xCC,sizeof allocated);return allocated;}
static void __fastcall append_five(void *list,void *unused,unsigned char **row)
{(void)list;(void)unused;check(*row==allocated);memcpy(last_row,*row,5);++append_count;}

static void *copy_code(const unsigned char *source,unsigned size)
{
    void *p=VirtualAlloc(NULL,size,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
    if(!p)exit(3);memcpy(p,source,size);return p;
}
static void relative_call(unsigned char *code,unsigned offset,UINT_PTR target)
{
    int displacement=(int)(target-(UINT_PTR)(code+offset+5));
    check(code[offset]==0xE8);memcpy(code+offset+1,&displacement,4);
}
static void ready(void *code,unsigned bytes)
{DWORD old;check(VirtualProtect(code,bytes,PAGE_EXECUTE_READ,&old)!=0);check(FlushInstructionCache(GetCurrentProcess(),code,bytes)!=0);}

int main(void)
{
    unsigned char *parser=(unsigned char *)copy_code(parser_raw,sizeof parser_raw);
    unsigned char *writer=(unsigned char *)copy_code(writer_raw,sizeof writer_raw);
    append_fn append_vtable[1];unsigned char stage[0x90],rules[0x60],round[0xA0],before[0xA0];
    parse_fn parse;unsigned i,j,base_append;xml_rank xml;
    for(i=0;i<sizeof parser_calls/sizeof parser_calls[0];++i){
        const call_patch *p=&parser_calls[i];UINT_PTR target;
        if(p->target==0xF4C2E0u)target=(UINT_PTR)present;
        else if(p->target==0xF4C250u)target=(UINT_PTR)select_value;
        else if(p->target==0xF5BD60u)target=(UINT_PTR)byte_value;
        else if(p->target==0xE0BC50u)target=(UINT_PTR)writer;
        else return 4;
        relative_call(parser,p->offset,target);
    }
    relative_call(writer,writer_allocator_call,(UINT_PTR)allocate_five);
    ready(parser,sizeof parser_raw);ready(writer,sizeof writer_raw);parse=(parse_fn)parser;
    append_vtable[0]=append_five;
    memset(stage,0,sizeof stage);memset(rules,0,sizeof rules);
    *(unsigned char **)(stage+0x84)=rules;*(append_fn **)(rules+0x48)=append_vtable;
    rules[0x14]=0;
    for(i=0;i<sizeof rank_cases/sizeof rank_cases[0];++i){
        const rank_case *c=&rank_cases[i];
        xml.mask=7;xml.value[0]=c->current;xml.value[1]=c->high;xml.value[2]=c->low;
        base_append=append_count;
        if(c->league){
            parse(c->team,1,&xml,stage);
            check(append_count==base_append+1);
            check(last_row[0]==0&&last_row[1]==c->team&&last_row[2]==c->current&&last_row[3]==c->low&&last_row[4]==c->high);
        }else{
            memset(round,0xA7,sizeof round);memcpy(before,round,sizeof round);
            before[0x53+c->team]=c->current;before[0x55+c->team]=c->high;before[0x57+c->team]=c->low;
            parse(c->team,0,&xml,round);
            check(append_count==base_append);check(memcmp(round,before,sizeof round)==0);
        }
    }
    /* Native absence/default branches,not a replacement parser implementation. */
    for(i=0;i<8;++i){
        xml.mask=i;xml.value[0]=7;xml.value[1]=2;xml.value[2]=9;
        for(j=0;j<2;++j){
            unsigned char high=(unsigned char)((i&2)?2:7),low=(unsigned char)((i&4)?9:7);
            memset(round,0xA7,sizeof round);memcpy(before,round,sizeof round);base_append=append_count;
            if(i&1){before[0x53+j]=7;before[0x55+j]=high;before[0x57+j]=low;}
            parse(j,0,&xml,round);check(memcmp(round,before,sizeof round)==0);check(append_count==base_append);
            parse(j,1,&xml,stage);check(append_count==base_append+((i&1)?1u:0u));
            if(i&1)check(last_row[1]==j&&last_row[2]==7&&last_row[3]==low&&last_row[4]==high);
        }
    }
    xml.mask=7;xml.value[0]=6;xml.value[1]=255;xml.value[2]=255;
    memset(round,0xA7,sizeof round);parse(1,0,&xml,round);
    check(round[0x54]==6&&round[0x56]==6&&round[0x58]==6);
    rules[0x14]=4;parse(3,1,&xml,stage);
    check(last_row[0]==4&&last_row[1]==3&&last_row[2]==6&&last_row[3]==6&&last_row[4]==6);
    check(append_count==allocation_count);
    printf("{\"status\":\"%s\",\"checks\":%u,\"xml_attribute_fixtures\":%u,\"rank_action_appends\":%u,\"failures\":%u}\n",
        failures?"FAIL":"PASS_ORIGINAL_X86_CUP_RANK_FIELD_PARSER_AND_5BYTE_RANK_ACTION_WRITER_OWNED_NOT_FM",
        checks,(unsigned)(sizeof rank_cases/sizeof rank_cases[0]),append_count,failures);
    VirtualFree(parser,0,MEM_RELEASE);VirtualFree(writer,0,MEM_RELEASE);return failures?1:0;
}
