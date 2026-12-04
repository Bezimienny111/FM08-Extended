"""Execute a checked paired mixed technical plan; partial pairs never pass."""
import argparse
import json
from pathlib import Path
import batch_plan as bp
import transfer_fixture as tf
import verify_mixed_fixture as vm
import workbench as wb
import transfer_team_gate as tg


def execute(plan_path,new_run):
    plan_path,new_run=Path(plan_path).resolve(),Path(new_run).resolve()
    plan=bp.check(plan_path);plan_hash=wb.digest(plan_path)
    if (wb.HERE/'runs').resolve() not in new_run.parents or new_run.exists() or any(new_run==Path(b['source']) or Path(b['source']) in new_run.parents for b in plan['branches'].values()):raise ValueError('Expected new paired fixture under Workbench/runs outside sources')
    new_run.mkdir(parents=True)
    wb.dump_new(new_run/'PACKAGE_PLAN.json',plan)
    results={}
    try:
        for variant in ('CLASSIC','EXT'):
            b=plan['branches'][variant]
            kwargs={'name_plan':b['name_plan']} if 'name_plan' in b else {}
            if 'club_name_plan' in b:kwargs['club_name_plan']=b['club_name_plan']
            if 'manager_plan' in b:kwargs['manager_plan']=b['manager_plan']
            if tg.destinations(plan['actions']):kwargs['source_team_plan']=tg.restore(b.get('destination_team_plan'),b['source'],b['source_pins'],plan['actions'])
            tf.run_preflighted(Path(b['source']),b['source_pins'],plan['actions'],new_run/variant,'mixed',**kwargs)
            results[variant]=vm.verify(new_run/variant,b['export'],b['manager_plan']) if 'manager_plan' in b else vm.verify(new_run/variant,b['export'])
        if wb.digest(plan_path)!=plan_hash:raise ValueError('Original package plan changed during execution')
        for b in plan['branches'].values():
            if wb.inventory(Path(b['source']))!=b['source_pins']:raise ValueError('Paired protected source changed')
        result=dict(status='PASS_PAIRED_MIXED_NATIVE_FIXTURES',batch_id=plan['batch_id'],plan_sha256=plan_hash,variants=results,
                    SI='PENDING',new_career='PENDING',production_approved=False)
        wb.dump_new(new_run/'RESULT.json',result);return result
    except Exception as e:
        wb.dump_new(new_run/'FAILED.json',dict(status='FAILED_PAIR_NOT_ADMITTED',batch_id=plan['batch_id'],plan_sha256=plan_hash,completed_variants=results,error=str(e),production_approved=False))
        raise


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--plan',required=True);p.add_argument('--output',required=True)
    a=p.parse_args();print(json.dumps(execute(a.plan,a.output),indent=2))
