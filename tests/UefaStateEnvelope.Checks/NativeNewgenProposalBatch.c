#include "../../native/NewgenRoleShaping/PositionalShaping.h"
#include <stdio.h>
#include <string.h>

static uint32_t words[4096],count,cursor;
static int next_word(void *ctx,uint32_t *value)
{
    (void)ctx;if(cursor>=count)return 0;*value=words[cursor++];return 1;
}
int main(int argc,char **argv)
{
    FILE *input,*output;uint32_t magic,rows,i,natural_count;uint16_t ca,pa,cw=0x027F;
    unsigned char matrix[15][80],positions[15],natural[25],importance[80],raw[80],before[80],proposed[80];
    fm08_newgen_shaping_result result;
#define READ(p,n) do {if(fread((p),1,(n),input)!=(n))return 3;} while(0)
    if(argc!=3)return 2;
    input=fopen(argv[1],"rb");if(!input)return 2;
    output=fopen(argv[2],"wb");if(!output)return 2;
    __asm { fldcw cw }
    READ(&magic,4);READ(&rows,4);if(magic!=0x3150474E || rows>1000)return 3;
    READ(matrix,sizeof matrix);READ(positions,sizeof positions);
    fwrite(&magic,1,4,output);fwrite(&rows,1,4,output);
    for(i=0;i<rows;++i){
        READ(&ca,2);READ(&pa,2);READ(&natural_count,4);READ(natural,25);READ(importance,80);READ(raw,80);
        READ(&count,4);if(count>4096)return 3;READ(words,count*4);cursor=0;
        memcpy(before,raw,80);
        fm08_newgen_propose(raw,ca,pa,matrix,positions,importance,natural,natural_count,next_word,NULL,proposed,&result);
        if(memcmp(before,raw,80))return 4;
        if(result.status!=FM08_SHAPE_PROPOSED && memcmp(proposed,raw,80))return 5;
        fwrite(&result,1,sizeof result,output);fwrite(proposed,1,80,output);fwrite(&cursor,1,4,output);
    }
    if(fgetc(input)!=EOF || fclose(input) || fclose(output))return 6;
    printf("PASS %u owned C proposals; unchanged input and full rollback guards; no FM access\n",rows);
    return 0;
}
