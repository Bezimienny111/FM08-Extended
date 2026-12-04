#define main old_calendar_main
#include "NativeCalendarReaderChecks.c"
#undef main
int main(int argc,char **argv)
{
    FILE *f;int i,y,c;
    CHECK(argc==3,"actualinitialActiveFull andnewCalendarOutput");
    f=fopen(argv[1],"rb");CHECK(f&&fread(&original,sizeof original,1,f)==1&&fgetc(f)==EOF&&fclose(f)==0,"actualRuntimeinitial7 source");
    CHECK(original.annual_flags==7&&original.phase_season==2007,"firstseason fullqualifications active7 notmasqueraded3");reset();
    for(y=0;y<2;y++)*(short *)(managers[y]+0x5CA)=(short)(2007+y);
    for(c=0;c<3;c++)*(short *)(comps[c]+0xD8)=2007;
    *(short *)(fixtures[number+2]+0x4C)=2006; // keep unrelated older-season row excluded
    for(i=0;i<396;i++){*(short *)(fixtures[i]+0x3E)=(short)(2007+fy[i]);*(short *)(fixtures[i]+0x4C)=2007;}
    CHECK(fm08_uefa_read_phase_calendar(&source,&api,&output,sizeof output)==1&&output.count==396&&output.season==2007,
        "actualearnedinitial7 fields produce396nativefixturecalendar records");
    for(i=0;i<396;i++)CHECK(output.records[i].season==2007,"allinitialrecordsretainactualcompetitionseason");
    f=fopen(argv[2],"wbx");CHECK(f&&fwrite(&output,sizeof output,1,f)==1&&fclose(f)==0,"retainactualreaderinitial7calendarpacket");
    printf("PASS %d initial7 calendar controls OWNED ONLY noFM\n",checks);return 0;
}
