#include "Fm08UefaAllocationView.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int checks;
static void need(int value,const char *message)
{++checks;if(!value){fprintf(stderr,"FAIL %s\n",message);exit(1);}}
static void read_exact(const char *path,void *data,size_t bytes)
{
    FILE *f=fopen(path,"rb");need(f!=NULL,"fixture open");
    need(fread(data,1,bytes,f)==bytes&&fgetc(f)==EOF,"fixture exact size");fclose(f);
}
int main(int argc,char **argv)
{
    fm08_uefa_qualifying_state *s,*before;
    fm08_uefa_qualifier_metadata *m,*mbefore;
    fm08_uefa_allocation_view v,sentinel;
    fm08_uefa_allocation_row row,untouched;
    FILE *f;int nation,values[6],i,j,count=0,sum=0;
    need(argc==4,"arguments");
    s=malloc(sizeof *s);before=malloc(sizeof *before);m=malloc(sizeof *m);mbefore=malloc(sizeof *mbefore);
    need(s&&before&&m&&mbefore,"owned fixture memory");
    read_exact(argv[1],s,sizeof *s);read_exact(argv[2],m,sizeof *m);
    *before=*s;*mbefore=*m;
    need(fm08_uefa_allocation_project(s,m,&v)==1,"actual native allocation projection");
    need(v.season==2008&&v.count==53&&v.total==233,"actual expected cohort");
    f=fopen(argv[3],"r");need(f!=NULL,"managed expectation open");
    while(fscanf(f,"%d %d %d %d %d %d %d",&nation,&values[0],&values[1],&values[2],&values[3],&values[4],&values[5])==7){
        need(fm08_uefa_allocation_find(&v,nation,&row)==1,"actual association available");
        for(i=0;i<3;++i)for(j=0;j<2;++j){
            need(row.places[i][j]==values[i*2+j],"native/managed actual counts exact");sum+=values[i*2+j];
        }
        need(row.places[2][0]==0,"Conference qualifying seed zero is not direct phase");++count;
    }
    need(feof(f)&&count==53&&sum==233,"all countries/entrants compared");fclose(f);
    need(!memcmp(s,before,sizeof *s)&&!memcmp(m,mbefore,sizeof *m),"projection changed source state");
    memset(&row,0xA5,sizeof row);untouched=row;
    need(!fm08_uefa_allocation_find(&v,99999999,&row)&&!memcmp(&row,&untouched,sizeof row),"missing country must not become zero count");
    memset(&v,0xA5,sizeof v);sentinel=v;m->season++;
    need(!fm08_uefa_allocation_project(s,m,&v)&&!memcmp(&v,&sentinel,sizeof v),"wrong season publishes nothing");*m=*mbefore;
    m->clubs[0].nation=0;
    need(!fm08_uefa_allocation_project(s,m,&v)&&!memcmp(&v,&sentinel,sizeof v),"invalid association publishes nothing");*m=*mbefore;
    m->clubs[1].uid=m->clubs[0].uid;
    need(!fm08_uefa_allocation_project(s,m,&v)&&!memcmp(&v,&sentinel,sizeof v),"duplicate metadata publishes nothing");*m=*mbefore;
    s->direct[0][0]=-1;
    need(!fm08_uefa_allocation_project(s,m,&v)&&!memcmp(&v,&sentinel,sizeof v),"unresolved token is not an initial entrant");*s=*before;
    need(!fm08_uefa_allocation_project(s,m,NULL),"null output rejected");
    printf("PASS %d checks; actual233 entrants/53 associations; managed/native exact; no FM process access\n",checks);
    return 0;
}
