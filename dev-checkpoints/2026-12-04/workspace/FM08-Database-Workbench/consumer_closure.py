"""Fresh backend-producer closure for an unchanged private source-era controller."""
import argparse
import json
from pathlib import Path
import subprocess
import era_consumer as compiler
import source_era_seed as seed
import ext_profile as ep
import workbench as wb

STATUS='PASS_SOURCE_ERA_SEED_BUILDER_PRESTART_BINDING_AND_COMPATIBILITY_NOT_DEPLOYED_OR_FM'
SOURCES={'source_era_seed.py','test_source_era_seed.py','managed/SourceEraSeedChecks.cs','era_consumer.py',
    'managed/SourceEraReaderChecks.cs','runtime/SourceEra/UefaInitialDomesticResults.cs',
    'runtime/SourceEra/UefaNativeQualifyingImage.cs','runtime/SourceEra/UefaPrivateProgram.cs','runtime/SourceEra/UefaSourceEraBinding.cs'}
PRODUCERS={'source_era_seed.py','test_source_era_seed.py'}


def need(ok,why):
    if not ok:raise ValueError(why)


def unchanged_runtime(origin):
    need(origin.get('status')==STATUS and set(origin.get('source_pins',{}))==SOURCES,'Exact original source-era consumer evidence required')
    changed=[]
    for name,old in origin['source_pins'].items():
        if wb.digest(wb.HERE/name)!=old:
            need(name in PRODUCERS,'Runtime/checker source changed; cannot refresh old controller proof: '+name)
            changed.append(name)
    return changed


def seed_matrix(rows):
    expected={(v,y)for v in ('CLASSIC','EXT')for y in (2006,2007)}
    need(isinstance(rows,list)and len(rows)==4 and {(r['variant'],r['native_season'])for r in rows}==expected,
        'Both source branches and both explicit initial native seasons required')


def prepare(original,guarded,output):
    original,guarded,output=map(lambda p:Path(p).resolve(),(original,guarded,output))
    need(not output.exists() and (wb.HERE/'runs').resolve()in output.parents,'New owned closure under Workbench/runs required')
    origin=ep.read_json(original);changed=unchanged_runtime(origin);delivery=ep.read_json(guarded)
    need(delivery.get('status')=='PASS_BOTH_EXT_INPUT_COMPILERS_FOUR_SEEDS_C06_SOURCE_GATES_NOT_SI_OR_RUNTIME_ADMISSION',
        'Actual guarded source/seed delivery required')
    for name,h in delivery['code_pins'].items():need(wb.digest(wb.HERE/name)==h,'Guarded producer changed: '+name)
    need(delivery['final_checks']['unit_exit_code']==0 and delivery['final_checks']['unit_tests']>=84,'Guarded producer checks did not pass')
    seeds=delivery['seeds']['seeds'];seed_matrix(seeds)
    controller=compiler.build()
    need(wb.digest(controller)==origin['controller_sha256'],'Compiled runtime changed; do not rebind the old consumer evidence')
    check=Path(delivery['final_checks']['checker']);check_hash=delivery['final_checks']['checker_sha256']
    need(wb.digest(check)==check_hash and wb.digest(check.parent/'FmLauncher.dll')==wb.digest(controller),'Seed checker does not use the exact controller')
    source_check=ep.read_json(check.parent/'build.json')
    need(source_check['source_sha256']==wb.digest(wb.HERE/'managed/SourceEraSeedChecks.cs'),'Seed checker source differs')
    # Finish input validation before creating even the report directory.
    candidates={}
    for row in seeds:
        path=Path(row['result']);need(wb.digest(path)==row['result_sha256'],'Guarded seed report changed')
        r=ep.read_json(path);need(r['builder_sha256']==wb.digest(Path(seed.__file__)),'Seed producer changed')
        inputs=[Path(p)for p in r['input_pins']];need(len(inputs)==3,'Exact seed producer inputs required')
        for p in inputs:need(wb.digest(p)==r['input_pins'][str(p)],'Seed input changed')
        if inputs[0]not in candidates:candidates[inputs[0]]=seed.verify_candidate(inputs[0])[0]
        need(r['native_coefficient_season']==row['native_season'] and r['source_files']==candidates[inputs[0]]['source_files'],'Seed/source season differs')
        for name,h in r['output_pins'].items():need(wb.digest(path.parent/name)==h,'Seed output changed')
    output.mkdir(parents=True,exist_ok=False);fresh=[]
    for row in seeds:
        path=Path(row['result']);r=ep.read_json(path);inputs=[Path(p)for p in r['input_pins']]
        result=output/(row['variant']+'-'+str(row['native_season'])+'.json')
        args=[str(compiler.DOTNET),str(check),str(path.parent),str(inputs[0].parent),str(inputs[1]),str(result)]
        run=subprocess.run(args,capture_output=True,encoding='utf-8',timeout=90)
        result.with_suffix('.log').write_text(run.stdout+run.stderr,encoding='utf-8')
        need(run.returncode==0,'Fresh seed/controller check failed: '+run.stderr)
        measured=ep.read_json(result)
        need(measured['Checks']==245 and measured['NegativeCases']==15 and measured['GameStarted']is False and measured['ProcessMemoryAccess']is False,'Unexpected seed/controller check scope')
        fresh.append(dict(variant=row['variant'],native_season=row['native_season'],seed_report=str(path),seed_report_sha256=wb.digest(path),
            result=str(result),result_sha256=wb.digest(result),checks=245,negative_cases=15))
    prior=wb.HERE/origin['regression']['evidence'];prior_data=ep.read_json(prior)
    need(prior_data['controller_sha256']==wb.digest(controller),'Historical regression is for another controller')
    for case in prior_data['cases']:
        binary=prior.parent/(case['case']+'-checker/FmLauncher.Tests.dll')
        need(wb.digest(binary)==case['checker_sha256'] and wb.digest(binary.parent/'FmLauncher.dll')==wb.digest(controller),'Unchanged regression checker/controller hash differs')
    result=dict(schema=2,status=STATUS,proof_kind='CURRENT_BACKEND_PRODUCERS_WITH_UNCHANGED_FULL_CONTROLLER_FRESH_SEEDS',
        source_pins={name:wb.digest(wb.HERE/name)for name in sorted(SOURCES|{'consumer_closure.py'})},
        controller=str(controller),controller_sha256=wb.digest(controller),build_receipt=str((controller.parent/'build.json').relative_to(wb.HERE)),
        origin=str(original),origin_sha256=wb.digest(original),guarded_delivery=str(guarded),guarded_delivery_sha256=wb.digest(guarded),
        changed_backend_producers=changed,fresh_seed_checks=fresh,checker=str(check),checker_sha256=check_hash,
        historical_regression=dict(path=str(prior),sha256=wb.digest(prior),scope='HASH_VERIFIED_REUSED_UNCHANGED_CONTROLLER_EVIDENCE_NOT_A_NEW_SAVE_TEST'),
        controller_reused_unmodified=True,game_started=False,process_memory_access=False,source_save_writes=0,source_database_writes=0,
        deployed_package_writes=0,conversion_ready=False,producer_sha256=wb.digest(Path(__file__)))
    wb.dump_new(output/'RESULT.json',result)
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for key in ('original','guarded','output'):p.add_argument('--'+key,required=True)
    a=p.parse_args();r=prepare(a.original,a.guarded,a.output)
    print(json.dumps(dict(status=r['status'],fresh_seed_checks=len(r['fresh_seed_checks']),controller_reused_unmodified=True,conversion_ready=False)))
