#include "Fm08UefaSummaryImage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned int checks;
static void need(int ok,const char *message){++checks;if(!ok){fprintf(stderr,"FAIL %s\n",message);exit(1);}}
int main(int argc,char **argv)
{
    FILE *f;unsigned char *data,*copy;long length=0;unsigned int i;int expected[10],lines=0;
    fm08_uefa_summary_view view={0},untouched={0},bad;fm08_uefa_summary_country country;
    const fm08_uefa_summary_entry *entries;const fm08_uefa_summary_notice *notices;
    need(argc==3,"summary fixture and expected rows");f=fopen(argv[1],"rb");need(f!=NULL,"binary fixture opened");
    need(!fseek(f,0,SEEK_END)&&(length=ftell(f))>=32&&(unsigned long)length<=FM08_UEFA_SUMMARY_MAX_BYTES,"bounded binary fixture");rewind(f);
    data=malloc((size_t)length);copy=malloc((size_t)length);need(data&&copy,"owned buffers");
    need(fread(data,1,(size_t)length,f)==(size_t)length,"complete fixture read");fclose(f);memcpy(copy,data,(size_t)length);
    need(fm08_uefa_summary_open(data,(unsigned int)length,&view),"actual authenticated multi-season image validated");
    need(view.header->seasons==3&&view.header->countries==159&&view.header->entries==700,"all3 actual frozen seasons retained");
    f=fopen(argv[2],"r");need(f!=NULL,"independent managed expected counts opened");
    while(fscanf(f,"%d %d %d %d %d %d %d %d %d %d",&expected[0],&expected[1],&expected[2],&expected[3],&expected[4],
        &expected[5],&expected[6],&expected[7],&expected[8],&expected[9])==10){
        int n,j,eps=0,total=0;
        need(fm08_uefa_summary_country_at(&view,expected[0],expected[1],&country),"exact requested country/year exists");
        need(country.cl_direct==expected[2]&&country.cl_qualifying==expected[3]&&country.el_direct==expected[4]
            &&country.el_qualifying==expected[5]&&country.cf_direct==expected[6]&&country.cf_qualifying==expected[7]
            &&country.eps_rank==expected[8]&&country.eps_access_rank==expected[9],"native view agrees with managed frozen allocation");
        for(j=2;j<8;++j)total+=expected[j];
        n=fm08_uefa_summary_entries_at(&view,expected[0],expected[1],&entries);need(n==total,"one actual entry per club, transfers not recounted");
        for(j=0;j<n;++j)need(entries[j].season==expected[0]&&entries[j].nation==expected[1],"entry scope does not leak other seasons/countries");
        n=fm08_uefa_summary_notices_at(&view,expected[0],expected[1],&notices);need(n>=0,"notice lookup succeeds for empty/nonempty lists");
        for(j=0;j<n;++j){need(notices[j].season==expected[0]&&notices[j].nation==expected[1],"notice scope exact");if(notices[j].kind==1)++eps;}
        need(eps==(expected[8]?1:0),"one explicit EPS explanation only for recipients");++lines;
    }
    fclose(f);need(lines==159,"all53 associations for all3seasons checked");
    need(fm08_uefa_summary_country_at(&view,2008,771,&country)&&country.eps_rank==2&&country.eps_access_rank==4
        &&country.eps_points_low==22000&&!country.eps_points_high&&country.cl_direct==5,"Germany EPS2 is distinct from access rank4 and5CL");
    memset(&country,0x5A,sizeof country);
    need(!fm08_uefa_summary_country_at(&view,2009,771,&country)&&(unsigned int)country.season==0x5A5A5A5Au,"missing season does not fall back or overwrite output");
    need(fm08_uefa_summary_entries_at(&view,2009,771,&entries)==-1&&fm08_uefa_summary_notices_at(&view,2008,999999,&notices)==-1,"missing scopes refuse instead of zero forecast");
    need(!memcmp(data,copy,(size_t)length),"all queries leave source image byte-exact unchanged");
    for(i=0;i<8;++i){unsigned int saved=((unsigned int *)data)[i];((unsigned int *)data)[i]=0xFFFFFFFFu;bad=untouched;
        need(!fm08_uefa_summary_open(data,(unsigned int)length,&bad)&&!memcmp(&bad,&untouched,sizeof bad),"malformed/overflow header refused before view publication");((unsigned int *)data)[i]=saved;}
    for(i=0;i<32;++i)need(!fm08_uefa_summary_open(data,i,&bad),"truncated header refused");
    need(!fm08_uefa_summary_open(data,(unsigned int)length-1,&bad),"truncated data refused");
    {
        fm08_uefa_summary_country *row=(fm08_uefa_summary_country *)(copy+32+view.header->seasons*4);
        int saved=row->cf_direct;row->cf_direct=1;need(!fm08_uefa_summary_open(copy,(unsigned int)length,&bad),"Conference Q4 cannot become direct phase");row->cf_direct=saved;
        saved=row->cl_direct;++row->cl_direct;need(!fm08_uefa_summary_open(copy,(unsigned int)length,&bad),"declared counts must match actual club rows");row->cl_direct=saved;
        saved=row->reserved;row->reserved=1;need(!fm08_uefa_summary_open(copy,(unsigned int)length,&bad),"unknown row extension refuses");row->reserved=saved;
        need(fm08_uefa_summary_open(copy,(unsigned int)length,&bad),"independent copy remains valid after malformed tests");
    }
    printf("PASS %u summary image checks; actual159country-years,700entrants,EPS/holders/moves/BYEs,exact season,malformed input,no mutation; OWNED_X86_NOT_FM\n",checks);return 0;
}
