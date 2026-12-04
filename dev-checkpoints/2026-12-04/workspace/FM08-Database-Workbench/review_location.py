"""Adopt a USER-copied SI review in the normal db folder; never copies/edits DBs."""
import argparse
import copy
import json
from pathlib import Path
import conversion_finalize as cf
import database_inspect as intake
import ext_profile as ep
import workbench as wb

STATUS='USER_REQUESTED_NORMAL_DB_SI_COPY_NOT_SI_ACCEPTANCE'


def normal_root():return (wb.ROOT/'Dane/db').resolve()


def need(ok,why):
    if not ok:raise ValueError(why)


def validate(review_path,r):
    record=r.get('si_location_copy');need(isinstance(record,dict)and record.get('status')==STATUS,'Explicit SI-copy location provenance required')
    origin=Path(record['origin_review']).resolve()
    need((wb.HERE/'runs').resolve()in origin.parents and wb.digest(origin)==record['origin_review_sha256'],'Original private SI review changed')
    old=ep.read_json(origin);target=Path(r['database']).resolve();original_db=Path(old['database']).resolve()
    need(old['status']=='PREPARED_ISOLATED_SI_REVIEW_NATIVE_IDENTITY_NOT_SI_OR_RUNTIME_ADMITTED'
        and original_db.parent==origin.parent/'database','Original isolated SI review required')
    need(target==normal_root()/original_db.name and target!=original_db,'Only the exact USER-requested normal-db copy is admitted')
    need(isinstance(record.get('user_statement'),str)and record['user_statement'].strip(),'Actual USER copy request required;not an editor-save declaration')
    expected=copy.deepcopy(old);expected['database']=str(target);expected['builder_sha256']=wb.digest(Path(cf.__file__));expected['si_location_copy']=record
    need(r==expected,'Only review location/provenance may change;source/seed/inventory policy must stay exact')
    need(Path(review_path).resolve()!=origin,'Original review must stay immutable')
    return old


def prepare(review,database,user_statement,output):
    review,database,output=map(lambda p:Path(p).resolve(),(review,database,output))
    need(not output.exists() and (wb.HERE/'runs').resolve()in output.parents,'New owned location review report required')
    old=ep.read_json(review);original=Path(old['database']).resolve()
    need(original.parent==review.parent/'database'and database==normal_root()/original.name,'Keep the exact original folder name in the normal database root')
    need(database.is_dir()and database!=original,'USER copy is not present at the requested destination')
    # Revalidate the original native/seed/controller evidence, never rewrite its pins.
    cf.checked_stage(old['stage'],old['baseline_export'])
    copy_proof=ep.read_json(Path(old['stage'])/'COPY_PROOF.json');profile=ep.check(old['structural_profile'])
    cf.checked_seed(old['seed_report'],copy_proof,profile);cf.checked_consumer(old['consumer_report'])
    for path,h in old['input_pins'].items():need(wb.digest(Path(path))==h,'Original review input changed')
    need(wb.inventory(original)==old['pre_si_files'],'Original private review database changed')
    observed=wb.inventory(database)
    need(set(observed)==set(old['pre_si_files']),'Copied SI database file set differs;review added/removed files explicitly')
    props=intake.metadata(database/(database.name+'.xml'))
    need(props.get('name')==database.name and props.get('required_version')=='8.0.2','Copied native metadata/folder identity differs')
    new=copy.deepcopy(old);new['database']=str(database);new['builder_sha256']=wb.digest(Path(cf.__file__))
    new['si_location_copy']=dict(status=STATUS,origin_review=str(review),origin_review_sha256=wb.digest(review),
        user_statement=user_statement,observed_files_at_adoption=observed,byte_exact_copy_observed=observed==old['pre_si_files'],
        observation_scope='USER-copied location only;SI open/save/close confirmation and post-SI native readback still required')
    validate(output/'REVIEW.json',new)
    output.mkdir(parents=True,exist_ok=False)
    wb.dump_new(output/'REVIEW.json',new)
    with (output/'SI_REQUEST.txt').open('x',encoding='utf-8')as stream:
        stream.write('SI review is now the USER copy at:\n'+str(database)+'\nOpen/save/close SI and confirm. Do not start a career on this technical copy. Original private review and sources remain protected.\n')
    return new


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for key in ('review','database','user-statement','output'):p.add_argument('--'+key,required=True)
    a=p.parse_args();r=prepare(a.review,a.database,a.user_statement,a.output)
    print(json.dumps(dict(status=STATUS,database=r['database'],byte_exact_copy_observed=r['si_location_copy']['byte_exact_copy_observed'],SI='AWAITING_USER_CONFIRMATION',database_writes=0)))
