// Reuse the existing explicit MOCK Runtime/owner, exercising the real compiled
// load-end C implementation. No FM process, archive rewrite or remote calls.
#define main owned_existing_modern_load_protocol_main
#include "NativeModernLoadChecks.c"
#undef main

static int ack_case,final_checks;
static void __cdecl racing_yield(void)
{
    // A committed managed decision is immutable. The baseline MOCK helper
    // auto-publishes ACK2 after three polls; never let it overwrite refusal3.
    const fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;
    if(s->phase==7&&s->finish_decision)return;
    yield();
}
static int __cdecl racing_coefficient(unsigned int action)
{
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;
    if(!action){
        coefficient_polls=3;
        // Model a managed ACK arriving AFTER the native loop condition, but
        // BEFORE its ordinary service attests finish_decision==0.
        if(ack_case==0||ack_case==1||ack_case==4)s->finish_decision=2;
        else if(ack_case==3||ack_case==5)s->finish_decision=3;
        return ack_case==4||ack_case==5?1:-1;
    }
    ++final_checks;
    return ack_case==1?0:1;
}

int main(int argc,char **argv)
{
    fm08_uefa_private_load_api api;
    fm08_uefa_private_modern_load_owner owner={NULL,owner_begin,owner_restore,owner_finish,owner_retain};
    fm08_uefa_private_modern_load_state *s=&fm08_uefa_private_modern_load_control;
    FILE *file;int result,expected;
    NEED(argc==3);ack_case=atoi(argv[2]);NEED(ack_case>=0&&ack_case<=5);
    fixture=malloc(sizeof *fixture);NEED(fixture!=NULL);
    file=fopen(argv[1],"rb");NEED(file!=NULL);
    NEED(fread(fixture,1,sizeof *fixture,file)==sizeof *fixture&&fgetc(file)==EOF);
    NEED(fclose(file)==0&&fm08_uefa_world4_validate(fixture,fixture->epoch));
    runtime=fixture->full.phase.status;runtime.configured=1;
    memset(&api,0,sizeof api);api.database=(void *)1;api.token=token;api.date=date;
    api.yield=racing_yield;api.coefficient_load=racing_coefficient;
    NEED(fm08_uefa_modern_load_begin_with_api(0,&api,&owner)==1);
    NEED(fm08_uefa_modern_load_open_with_api(L"OWNED_ACK_RACE.fm",L"rb",(void *)1,&api)==1);
    result=fm08_uefa_modern_load_end_with_api(&api);
    expected=(ack_case==0||ack_case==4)?1:ack_case==5?-227:-229;
    NEED(result==expected);
    if(expected==1){
        NEED(final_checks==1&&retained==1&&!s->active&&s->phase==7);
        NEED(!memcmp(&s->restore.finance,&fixture->finance,sizeof fixture->finance));
    }else{
        NEED(retained==0&&s->active&&s->phase==expected);
        NEED(final_checks==(ack_case==1?1:0));
    }
    printf("{\"Status\":\"PASS_OWNED_REAL_NATIVE_LOAD_ACK_INTERLEAVING_NOT_FM\",\"Case\":%d,\"Checks\":%d,\"FinalChecks\":%d,\"Result\":%d}\n",ack_case,checks,final_checks,result);
    free(fixture);return 0;
}
