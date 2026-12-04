"""Run checked manager plans through the shared isolated native executor."""
import argparse
import json
from pathlib import Path
import manager_delta as delta
import manager_plan as mp
import relation_snapshot as rs
import transfer_fixture as tf
import workbench as wb


def execute(plan_path,exports,output):
    plan_path=Path(plan_path).resolve();plan=mp.check(plan_path);pin=wb.digest(plan_path);output=Path(output).resolve()
    if set(exports)!={'CLASSIC','EXT'} or output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('Both own exports and new Workbench/runs output required')
    # Reject wrong source/retirement evidence for BOTH branches before either write.
    for v,b in plan['branches'].items():
        proof,_=rs.verify(exports[v])
        if Path(proof['source']).resolve()!=Path(b['source']).resolve() or proof['files']!=b['source_files']:raise ValueError('Manager export/source mismatch')
        retired={int(r['PersonUID']) for r in rs.records(exports[v],'retirements.csv')}
        if any(a['uid'] in retired or a['expected_target_manager_uid'] in retired for a in plan['actions']):raise ValueError('Retired incoming/incumbent manager requires decision')
    output.mkdir(parents=True);wb.dump_new(output/'PACKAGE_PLAN.json',plan);results={}
    try:
        for v,b in plan['branches'].items():
            tf.run_preflighted(b['source'],b['source_files'],plan['actions'],output/v,'manager')
            results[v]=delta.verify(output/v,b,plan['actions'],exports[v])
        if wb.digest(plan_path)!=pin:raise ValueError('Manager package plan changed')
        result=dict(status='PASS_PAIRED_MANAGER_NATIVE_SHARED_EXECUTOR_AND_INDEPENDENT_WHOLE_DELTA',
                    plan_sha256=pin,variants=results,SI='PENDING',new_career='PENDING',production_approved=False,mixed_operation_composition='PENDING')
        wb.dump_new(output/'RESULT.json',result);return result
    except Exception as error:
        wb.dump_new(output/'FAILED.json',dict(status='FAILED_MANAGER_PAIR_NOT_ADMITTED',completed=results,error=str(error)));raise


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('plan','classic-export','ext-export','output'):p.add_argument('--'+name,required=True)
    a=p.parse_args();print(json.dumps(execute(a.plan,{'CLASSIC':a.classic_export,'EXT':a.ext_export},a.output),indent=2))
