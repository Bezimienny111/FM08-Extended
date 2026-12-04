#include "RetainedBoundaryFixtures.c"
static int command_case,command_calls,command_yields;
static int __cdecl command_projection(const fm08_uefa_runtime_full_snapshot *project_source,unsigned int generation)
{
    ++command_calls;
    if(memcmp(project_source,&boundary_source,sizeof *project_source)||generation!=fm08_uefa_annual_boundary_control.generation)return 0;
    if(command_case==2)return 0;if(command_case==3)return -1;if(command_case==4)return 3;
    if(command_case==5)++boundary_token;
    if(command_case==6)++boundary_live.event_sequence;
    if(command_case==7)fm08_uefa_annual_boundary_control.decision=0;
    if(command_case==8)++fm08_uefa_annual_boundary_control.generation;
    return command_case==1?2:1;
}
static void __cdecl command_yield(void)
{
    ++command_yields;
    if(command_yields<=2){if(command_case==11)++fm08_uefa_annual_boundary_control.events;
        fm08_uefa_annual_boundary_control.decision=6;return;}
    boundary_yield();
}
int main(int argc,char **argv)
{
    int result,initial;
    if(argc!=6)return 2;command_case=atoi(argv[1]);initial=atoi(argv[5]);
    CHECK(boundary_read(argv[2],&boundary_source,sizeof boundary_source)&&boundary_read(argv[3],&boundary_next,sizeof boundary_next)
        &&boundary_read(argv[4],&boundary_metadata,sizeof boundary_metadata),"read actual owned Full/next/metadata");
    boundary_reset(0);boundary_initial=initial;fm08_uefa_annual_boundary_control.abi=command_case==9?1:2;
    boundary_api.yield=command_yield;boundary_api.apply_projection=command_case==10?NULL:command_projection;
    result=initial?fm08_uefa_annual_boundary_begin_initial_with_api(1301394,&boundary_source,&boundary_api)
        :fm08_uefa_annual_boundary_begin_with_api(1301394,&boundary_source,&boundary_api);
    if(command_case<2){
        CHECK(result==1&&command_calls==2&&boundary_prepare_calls==1&&boundary_ack_calls==(initial?0:1),"decision6 APPLIED/CACHED accepted then ordinary owner prepare");
        CHECK(!boundary_rng.calls&&boundary_live.event_sequence==boundary_source.event_sequence+1,"projection consumes no RNG or extra World event");
        CHECK(!memcmp(&fm08_uefa_annual_boundary_control.captured,&boundary_source,sizeof boundary_source),"captured Full immutable across projection commands");
    }else{
        CHECK(result<0&&fm08_uefa_annual_boundary_control.active==1&&fm08_uefa_annual_boundary_control.phase==result
            &&fm08_uefa_annual_boundary_control.result==result,"bad projection callback/request sticky annual failure");
        CHECK(!boundary_ack_calls&&!boundary_prepare_calls&&!boundary_rng.calls,"command6 refusal before ACK prepare RNG");
        if(command_case==9||command_case==10||command_case==11)CHECK(!command_calls,"bad ABI/missing callback/stale request before callback");
    }
    printf("PASS %d annual projection command6 case%d initial%d SOURCE_OWNED_NOT_FM\n",checks,command_case,initial);return 0;
}
