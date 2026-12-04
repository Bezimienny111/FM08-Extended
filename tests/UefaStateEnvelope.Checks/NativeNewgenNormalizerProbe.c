#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>

// OWNED x86 arithmetic probe. Map the hash-pinned operator-supplied PE as data,
// NEVER call its entry point/loader/imports. Execute ONLY the known normalizer
// and its closed arithmetic helpers. Player virtual methods and the weight
// container are explicit synthetic fixtures, not a running FM player/world.
// A companion Python driver verifies all source/function/table hashes.
static unsigned char weights[15][80];
static unsigned char player_page[0x400];
static unsigned int player_vt[0x100],person_vt[0x40],vbtable[2],weight_vt[16];
static void *row_ptrs[15];
static unsigned int rows_requested,age_calls,preparation_calls;

__declspec(naked) static void get_ca(void)
{
    __asm {
        movsx eax,word ptr [ecx+14h]
        ret
    }
}
__declspec(naked) static void age_fixture(void)
{
    __asm {
        inc age_calls
        mov eax,18
        ret 4
    }
}
__declspec(naked) static void preparation_fixture(void)
{
    __asm {
        inc preparation_calls
        ret
    }
}
__declspec(naked) static void row_fixture(void)
{
    __asm {
        inc rows_requested
        mov eax,[esp+4]
        cmp eax,15
        jae invalid
        mov eax,row_ptrs[eax*4]
        ret 4
    invalid:
        xor eax,eax
        ret 4
    }
}

static int map_image(const char *path)
{
    FILE *file;long length;unsigned char *raw,*image;
    IMAGE_DOS_HEADER *dos;IMAGE_NT_HEADERS32 *nt;IMAGE_SECTION_HEADER *section;
    unsigned int i;DWORD previous;
    static const unsigned int regions[]={0xA70000,0xAD0000,0xD20000,0xF40000,
        0x1120000,0x1140000,0x1210000,0x1230000,0x1420000,0x1520000,0x1570000,
        0x18C0000,0x1B10000,0x1B20000};
    // Reserve original-address code/data slots BEFORE large file buffers;
    // otherwise the owned host's ordinary allocator can occupy those slots.
    for(i=0;i<sizeof regions/sizeof regions[0];++i){
        if(!VirtualAlloc((void *)regions[i],0x10000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)){
            fprintf(stderr,"Owned region %08x unavailable Win32%lu\n",regions[i],GetLastError());return 0;
        }
    }
    file=fopen(path,"rb");if(!file)return 0;
    if(fseek(file,0,SEEK_END)||((length=ftell(file))<4096)||length>64000000){fclose(file);return 0;}
    rewind(file);raw=malloc((size_t)length);if(!raw){fclose(file);return 0;}
    if(fread(raw,1,(size_t)length,file)!=(size_t)length){fclose(file);free(raw);return 0;}fclose(file);
    dos=(IMAGE_DOS_HEADER *)raw;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<64||dos->e_lfanew>length-4096){free(raw);return 0;}
    nt=(IMAGE_NT_HEADERS32 *)(raw+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_I386
        ||nt->OptionalHeader.ImageBase!=0x400000||nt->OptionalHeader.SizeOfImage>40000000
        ||nt->OptionalHeader.SizeOfHeaders>(unsigned int)length||nt->FileHeader.NumberOfSections>32){free(raw);return 0;}
    image=calloc(1,nt->OptionalHeader.SizeOfImage);
    if(!image){free(raw);return 0;}
    memcpy(image,raw,nt->OptionalHeader.SizeOfHeaders);section=IMAGE_FIRST_SECTION(nt);
    for(i=0;i<nt->FileHeader.NumberOfSections;++i){
        if(section[i].PointerToRawData+(unsigned __int64)section[i].SizeOfRawData>(unsigned int)length
            ||section[i].VirtualAddress+(unsigned __int64)section[i].SizeOfRawData>nt->OptionalHeader.SizeOfImage){free(raw);return 0;}
        memcpy(image+section[i].VirtualAddress,raw+section[i].PointerToRawData,section[i].SizeOfRawData);
    }
    // Avoid reserving the entire original image range across the owned host's
    // heap. Only closed arithmetic/code/table regions are made executable.
    for(i=0;i<sizeof regions/sizeof regions[0];++i){
        void *region;
        if(regions[i]<0x400000||regions[i]-0x400000+0x10000>nt->OptionalHeader.SizeOfImage){free(image);free(raw);return 0;}
        region=(void *)regions[i];
        memcpy(region,image+regions[i]-0x400000,0x10000);
        if(!VirtualProtect(region,0x10000,regions[i]==0x1B10000?PAGE_READWRITE:PAGE_EXECUTE_READ,&previous)){free(image);free(raw);return 0;}
        FlushInstructionCache(GetCurrentProcess(),region,0x10000);
    }
    // Only this synthetic weight-manager slot is mutable in copied game data.
    memset((void *)0x1B1EE84,0,16);*(void **)0x1B1EE84=weight_vt;
    free(image);free(raw);return 1;
}

// MSVC C has no __thiscall function-pointer syntax. These explicit cdecl
// thunks marshal ECX/stack and let each original member clean its own args.
#pragma warning(push)
#pragma warning(disable:4100)
__declspec(naked) static void normalize_owned(void *attributes,void *player)
{
    __asm {
        mov ecx,[esp+4]
        mov eax,[esp+8]
        push 0
        push eax
        mov eax,0A7A860h
        call eax
        ret
    }
}
__declspec(naked) static void weights_owned(void *attributes,double *triplets)
{
    __asm {
        mov ecx,[esp+4]
        mov eax,[esp+8]
        push eax
        mov eax,0D23AE0h
        call eax
        ret
    }
}
#pragma warning(pop)
typedef struct {unsigned short ca,pa;unsigned int label;unsigned char raw[80];} input_row;
typedef struct {
    unsigned int label,status,ca_after,pa_after;
    unsigned char normalized[80],second_pass[80];
    double triplets[80][3];
} output_row;

int main(int argc,char **argv)
{
    FILE *in,*out;unsigned int count,i,j,exception=0;char magic[4];
    unsigned char attributes[0x80],protected_player[sizeof player_page];
    input_row input;output_row output;unsigned int before_rows;
    if(argc!=4||GetFileAttributesA(argv[3])!=INVALID_FILE_ATTRIBUTES)return 2;
    in=fopen(argv[2],"rb");if(!in)return 3;
    if(fread(magic,1,4,in)!=4||memcmp(magic,"NGN1",4)||fread(&count,4,1,in)!=1||count>4096
        ||fread(weights,1,sizeof weights,in)!=sizeof weights){fclose(in);return 4;}
    for(i=0;i<15;++i)row_ptrs[i]=weights[i];
    weight_vt[11]= (unsigned int)row_fixture;
    player_vt[0]=(unsigned int)get_ca;player_vt[0x168/4]=(unsigned int)preparation_fixture;
    person_vt[0x88/4]=(unsigned int)age_fixture;vbtable[1]=0x20;
    if(!map_image(argv[1])){fclose(in);fprintf(stderr,"Owned image mapping unavailable\n");return 5;}
    _controlfp(_PC_53|_RC_NEAR,_MCW_PC|_MCW_RC);
    out=fopen(argv[3],"wb");if(!out){fclose(in);return 6;}
    fwrite("NGO1",1,4,out);fwrite(&count,4,1,out);
    for(i=0;i<count;++i){
        if(fread(&input,1,sizeof input,in)!=sizeof input){fclose(in);fclose(out);return 7;}
        memset(&output,0,sizeof output);output.label=input.label;
        memset(player_page,0xA5,sizeof player_page);memset(attributes,0xA5,sizeof attributes);
        *(void **)player_page=player_vt;*(void **)(player_page+4)=vbtable;
        *(void **)(player_page+0x24)=person_vt;
        *(unsigned short *)(player_page+0x14)=input.ca;*(unsigned short *)(player_page+0x16)=input.pa;
        memcpy(protected_player,player_page,sizeof player_page);memcpy(attributes+0x1C,input.raw,80);
        before_rows=rows_requested;
        __try {
            weights_owned(attributes,&output.triplets[0][0]);
            normalize_owned(attributes,player_page);
            memcpy(output.normalized,attributes+0x1C,80);
            normalize_owned(attributes,player_page);
            memcpy(output.second_pass,attributes+0x1C,80);
        }__except(EXCEPTION_EXECUTE_HANDLER){exception=GetExceptionCode();}
        output.ca_after=*(unsigned short *)(player_page+0x14);output.pa_after=*(unsigned short *)(player_page+0x16);
        output.status=exception?exception:1;
        if(!exception&&(memcmp(player_page,protected_player,sizeof player_page)||rows_requested==before_rows))output.status=0;
        for(j=0;j<0x1C;++j)if(attributes[j]!=0xA5)output.status=0;
        for(j=0x6C;j<sizeof attributes;++j)if(attributes[j]!=0xA5)output.status=0;
        if(fwrite(&output,1,sizeof output,out)!=sizeof output){fclose(in);fclose(out);return 8;}
        if(output.status!=1){fprintf(stderr,"Owned row%u exception%08x status%08x\n",i,exception,output.status);fclose(in);fclose(out);return 9;}
    }
    if(fgetc(in)!=EOF||fclose(in)||fclose(out))return 10;
    printf("{\"Status\":\"PASS_OWNED_ORIGINAL_X86_NORMALIZER_WITH_SYNTHETIC_PLAYER_AND_WEIGHT_CONTAINER_NOT_FM\",\"Rows\":%u,\"WeightLookups\":%u,\"AgeFixtureCalls\":%u,\"PreparationFixtureCalls\":%u,\"InputBytes\":%u,\"OutputBytes\":%u,\"Precision\":53}\n",count,rows_requested,age_calls,preparation_calls,(unsigned int)sizeof input,(unsigned int)sizeof output);
    return 0;
}
