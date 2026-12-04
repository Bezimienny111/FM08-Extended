"""Replay explicit legacy PLAYER decisions from their unchanged review and approval files."""
import csv
import argparse
import json
from pathlib import Path
import workbench as wb

KEYS={'four','aggregate_plan','aggregate_user','review_csv','review_json','kevin'}
STATUS='HISTORICAL_PLAYER_DECISIONS_FROM_VERIFIED_RECEIPTS'


def decode(paths):
    if set(paths)!=KEYS:raise ValueError('All six historical receipt inputs required')
    read=lambda key:json.loads(Path(paths[key]).read_text(encoding='utf-8-sig'))
    four=read('four');plan=read('aggregate_plan');kevin=read('kevin')
    if four.get('status')!='ALL_FOUR_EXPLICITLY_APPROVED' or len(four['decisions'])!=4:
        raise ValueError('Expected original four-pair approval')
    users=[json.loads(line) for line in Path(paths['aggregate_user']).read_text(encoding='utf-8-sig').splitlines() if line.strip()]
    if len(users)!=2:raise ValueError('Expected separate Biedrzycki and 129-pair user receipts')
    first,bulk=users
    if (first.get('Action')!='RETIRE_FREE_DUPLICATE' or first.get('UserDecision')!='ten bez klubu do emerytury'
        or first.get('Status')!='APPROVED_NOT_APPLIED' or first.get('Pair')!=1):
        raise ValueError('Biedrzycki user approval differs')
    if (bulk.get('Action')!='RETIRE_ALL_REVIEW_B_KEEP_ALL_A' or bulk.get('Pairs')!=129
        or bulk.get('Status')!='APPROVED_NOT_APPLIED' or not bulk.get('UserDecision')):
        raise ValueError('Bulk user approval differs')
    if plan.get('Status')!='USER_APPROVED_READY_FOR_TYPED_PREFLIGHT' or plan.get('UserDecision')!=bulk['UserDecision']:
        raise ValueError('Bulk plan is not the approved user decision')
    if plan.get('PhysicalPersonRemoval') is not False or first.get('PhysicalPersonRemoval') is not False:
        raise ValueError('Physical removal was not approved')
    if not all(x.get('RetirementDate')=='2007-01-01' for x in (plan,first,bulk,kevin)):
        raise ValueError('Historical retirement dates differ')
    if wb.digest(Path(paths['review_csv']))!=plan.get('ReviewSHA256') or bulk.get('ReviewSHA256')!=plan['ReviewSHA256']:
        raise ValueError('CSV does not match the reviewed user approval')
    if wb.digest(Path(paths['review_json']))!=plan.get('ReviewJSONSHA256'):
        raise ValueError('JSON does not match the reviewed user approval')
    rows=read('review_json')
    with Path(paths['review_csv']).open(encoding='utf-8-sig',newline='') as stream:
        csvrows=list(csv.DictReader(stream))
    for row in csvrows:row['Pair']=int(row['Pair'])
    if len(rows)!=129 or rows!=csvrows or rows!=plan.get('Pairs') or [r['Pair'] for r in rows]!=list(range(2,131)):
        raise ValueError('The exact reviewed 129 pairs changed')
    if plan.get('Pair1')!={'KeepUID':first['KeepActiveUID'],'RetireUID':first['RetireUID']}:
        raise ValueError('Separate first pair differs from its approval')
    pairs=[dict(player='Wiktor Biedrzycki',keep=first['KeepActiveUID'],retire=first['RetireUID'],receipt='aggregate_user:pair1')]
    pairs.extend(dict(player=r['Name_A'],keep=int(r['UID_A']),retire=int(r['UID_B']),receipt='aggregate_user:129',pair=r['Pair'],
                      expected_birth_dates_fm={str(int(r['UID_A'])):r['DOB_A'],str(int(r['UID_B'])):r['DOB_B']}) for r in rows)
    if sorted(p['keep'] for p in pairs)!=sorted(plan['KeepUIDs']) or sorted(p['retire'] for p in pairs)!=sorted(plan['RetireUIDs']):
        raise ValueError('Aggregate UID sets differ from approved pair directions')
    pairs.extend(dict(p,receipt='four') for p in four['decisions'])
    if kevin.get('UserDecision')!='A approved2026-11-18' or kevin.get('NoFileDeletion') is not True:
        raise ValueError('Kevin explicit approval differs')
    if kevin.get('Names')!={'FirstName':'Kevin','LastName':'Santos Lopes de Macedo','CommonName':'Kevin'}:
        raise ValueError('Kevin identity correction differs')
    pairs.append(dict(player='Kevin',keep=kevin['KeepUid'],retire=kevin['RetireUid'],receipt='kevin',
                      expected_retained_names={k:kevin['Names'][v] for k,v in (('first_name','FirstName'),('last_name','LastName'),('common_name','CommonName'))}))
    seen=set()
    for pair in pairs:
        for key in ('keep','retire'):
            uid=pair[key]
            if type(uid) is not int or not 0<uid<2147483647 or uid in seen:
                raise ValueError('Historical pair overlap or invalid UID; review required')
            seen.add(uid)
    return pairs


def prepare(paths,output):
    output=Path(output).resolve()
    if (wb.HERE/'runs').resolve() not in output.parents:
        raise ValueError('Historical receipt reports must use a new Workbench/runs path')
    inputs={k:dict(path=str(Path(v).resolve()),sha256=wb.digest(Path(v))) for k,v in paths.items()}
    pairs=decode(paths)
    if any(wb.digest(Path(v['path']))!=v['sha256'] for v in inputs.values()):raise ValueError('Receipt changed during replay')
    report=dict(schema=1,status=STATUS,inputs=inputs,adapter_sha256=wb.digest(Path(__file__)),decisions=pairs,
                scope='EXPLICIT_PLAYER_UID_DECISIONS_NO_EXTERNAL_ID_MAPPING_OR_DATABASE_EDITS',native_writes=0)
    wb.dump_new(Path(output),report);return report


def load(path):
    report=json.loads(Path(path).read_text(encoding='utf-8-sig'))
    if report.get('schema')!=1 or report.get('status')!=STATUS or report.get('adapter_sha256')!=wb.digest(Path(__file__)):
        raise ValueError('Unsupported/stale historical receipt adapter')
    inputs=report['inputs']
    if set(inputs)!=KEYS or any(wb.digest(Path(v['path']))!=v['sha256'] for v in inputs.values()):
        raise ValueError('Pinned historical approval input changed')
    pairs=decode({k:v['path'] for k,v in inputs.items()})
    if any(wb.digest(Path(v['path']))!=v['sha256'] for v in inputs.values()):
        raise ValueError('Pinned historical approval input changed during replay')
    if pairs!=report['decisions']:raise ValueError('Normalized historical decisions differ from receipts')
    return pairs


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for key in sorted(KEYS):parser.add_argument('--'+key.replace('_','-'),required=True)
    parser.add_argument('--output',required=True);args=vars(parser.parse_args())
    output=args.pop('output');report=prepare(args,output)
    print(json.dumps(dict(status=report['status'],pairs=len(report['decisions']),native_writes=0)))


if __name__=='__main__':main()
