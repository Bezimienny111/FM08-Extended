"""Inspect the existing reviewed GUI entry point; no alternate controller build."""
import argparse
import json
from pathlib import Path
import subprocess
import era_consumer as ec
import ext_profile as ep
import conversion_finalize as cf
import workbench as wb


def need(ok,why):
    if not ok:raise ValueError(why)


def build():
    flags,*_=ec.recipe()
    need(flags.count('/main:FmLauncher.Program')==1 and '/target:winexe'in flags,'Reviewed GUI entry recipe required')
    return ec.build()


def prepare(consumer,output):
    consumer,output=Path(consumer).resolve(),Path(output).resolve()
    need(not output.exists() and (wb.HERE/'runs').resolve()in output.parents,'New GUI metadata report under Workbench/runs required')
    declared=cf.checked_consumer(consumer);controller=build()
    need(wb.digest(controller)==declared['controller_sha256'],'Inspected GUI differs from reviewed consumer')
    output.mkdir(parents=True,exist_ok=False);source=wb.HERE/'managed/GuiEntryChecks.cs'
    checker=ec.build_check(source,output/'checker',controller);result=output/'metadata.json'
    run=subprocess.run([str(ec.DOTNET),str(checker),str(result)],capture_output=True,encoding='utf-8')
    (output/'metadata.log').write_text(run.stdout+run.stderr,encoding='utf-8');need(run.returncode==0,'GUI metadata check failed: '+run.stderr)
    report=dict(schema=1,status='PASS_EXISTING_REVIEWED_GUI_ENTRYPOINT_METADATA_NOT_LAUNCH_OR_FM',
        source_pins={name:wb.digest(wb.HERE/name)for name in ('source_era_gui.py','managed/GuiEntryChecks.cs')},
        controller=str(controller),controller_sha256=wb.digest(controller),entry_point='FmLauncher.Program',metadata=ep.read_json(result),
        controller_rebuilt=False,gui_opened=False,game_started=False,process_memory_access=False,conversion_ready=False)
    wb.dump_new(output/'RESULT.json',report);return report


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--consumer',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    r=prepare(a.consumer,a.output);print(json.dumps(dict(status=r['status'],controller_sha256=r['controller_sha256'],entry_point=r['entry_point'],game_started=False)))
