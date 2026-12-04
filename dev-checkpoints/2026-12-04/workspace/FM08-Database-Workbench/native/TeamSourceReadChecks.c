/* Owned x86 fixture: original TEAM_BASE read instructions, mocked byte/int IO.
   No FM process, database, string reader, object publication or runtime call. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "TeamBaseReadBytes.h"

typedef unsigned char byte;
typedef struct {byte bytes[16];int at,length,fail_at,calls,ints;} input;
typedef unsigned char (__fastcall *read_fn)(void *,void *,input *,int,void *,int,int,int);
static int checks;
static void need(int ok,const char *why){if(!ok){fprintf(stderr,"FAIL %s\n",why);ExitProcess(1);}checks++;}
static unsigned char __fastcall read_byte(input *in,void *unused,byte *out){
 (void)unused;in->calls++;
 if(in->calls==in->fail_at||in->at>=in->length)return 0;
 *out=in->bytes[in->at++];return 1;
}
static unsigned char __fastcall read_int(input *in,void *unused,void *out){
 (void)unused;in->ints++;need(in->at+4<=in->length,"mock int extent");memcpy(out,in->bytes+in->at,4);in->at+=4;
 return 0; /* Stop through the real native error return before string/publication calls. */
}
static void jump(byte *site,const void *destination){site[0]=0xE9;*(int *)(site+1)=(int)((const byte *)destination-site-5);}
static void region(DWORD address){need(VirtualAlloc((void *)address,65536,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE)==(void *)address,"owned fixed region");}
int main(void){
 byte object[128],before[128],version[512];input in;int kind,era,family=19330,i;unsigned char result;
 need(sizeof(void *)==4,"x86 fixture");region(0x00C70000);region(0x00F40000);
 memcpy((void *)0x00C7D4A0,team_base_read_bytes,sizeof(team_base_read_bytes));
 jump((byte *)0x00F44CE0,(const void *)read_byte);jump((byte *)0x00F44D30,(const void *)read_int);
 need(FlushInstructionCache(GetCurrentProcess(),0,0)!=0,"owned instruction cache");
 for(era=0;era<2;era++)for(kind=0;kind<256;kind++){
  memset(object,0xCC,sizeof(object));memcpy(before,object,sizeof(object));memset(version,0,sizeof(version));*(unsigned short *)(version+0x116)=(unsigned short)(era?0x459:0x458);
  memset(&in,0,sizeof(in));in.bytes[0]=(byte)kind;in.bytes[1]=0;in.bytes[2]=17;in.at=0;
  if(era){in.bytes[3]=19;memcpy(in.bytes+4,&family,4);in.length=8;}else{memcpy(in.bytes+3,&family,4);in.length=7;}
  result=((read_fn)0x00C7D4A0)(object,0,&in,0,version,0,0,0);
  need(result==0&&in.ints==1&&in.at==in.length,"real reader controlled stop and stack ABI");
  need(*(int *)(object+0x3C)==(int)(signed char)kind,"real byte sign extension into TEAM+3C");
  need(object[0x40]==0&&object[0x41]==17&&object[0x43]==(byte)(era?19:255),"real type/discriminator/versioned flag fields");
  need(*(int *)(object+0x38)==family,"real raw FAMILY index destination");
  for(i=0;i<128;i++)if(!((i>=0x38&&i<=0x41)||i==0x43))need(object[i]==before[i],"unrelated object bytes preserved");
 }
 printf("PASS %d actual TEAM_BASE x86 read checks; IO mocked; no FM world or first-team admission\n",checks);return 0;
}
