"""Independent relation and complete PEOPLE checks for isolated loan probes."""
import hashlib
import json
from pathlib import Path
import zlib
import relation_snapshot as rs
import workbench as wb


def expanded_hash(path):
    digest=hashlib.sha256();decoder=zlib.decompressobj();total=0
    with Path(path).open('rb') as stream:
        stream.read(9)
        while True:
            chunk=stream.read(65536)
            if not chunk:break
            while chunk:
                block=decoder.decompress(chunk,1024*1024);chunk=decoder.unconsumed_tail
                total+=len(block)
                if total>1024*1024*1024:raise ValueError('Unexpected expanded database size')
                digest.update(block)
        digest.update(decoder.flush())
    if not decoder.eof or decoder.unused_data:raise ValueError('Invalid compressed native input')
    return digest.hexdigest()


def verify(run,source_export):
    run,source_export=Path(run).resolve(),Path(source_export).resolve();output=run/'independent-export'
    plan=json.loads((run/'plan.json').read_text(encoding='utf-8'))
    if plan['purpose']!='TECHNICAL_FIXTURE_NOT_FOR_RELEASE' or plan['operation'] not in ('loan','loan-update','loan-return'):raise ValueError('Not a loan fixture')
    proof,_=rs.verify(source_export);rs.verify(output)
    if proof['files']!=plan['source_pins']:raise ValueError('Wrong source snapshot')
    source=Path(plan['source']);fixture=run/'database-fixture'
    if expanded_hash(source/'people_db.dat')!=expanded_hash(fixture/'people_db.dat'):raise ValueError('PEOPLE changed in loan operation')
    for name in ('players.csv','ownership.csv','clubs.csv','rosters.csv','future-transfers.csv','retirements.csv'):
        if wb.digest(source_export/name)!=wb.digest(output/name):raise ValueError('Unrelated relation changed: '+name)
    people={int(r['UID']):int(r['PersonIndex']) for r in rs.records(source_export,'players.csv')}
    teams={int(r['TeamUID']):int(r['TeamIndex']) for r in rs.records(source_export,'clubs.csv')}
    old=list(rs.records(source_export,'loans.csv'));new=list(rs.records(output,'loans.csv'))
    if plan['operation']=='loan':
        expected=[dict(row) for row in old]
        for a in plan['actions']:
            expected.append(dict(LoanRecordIndex=str(len(expected)),LoanRecordUID=str(a['loan_record_uid']),PersonIndex=str(people[a['uid']]),
                DestinationTeamIndex=str(teams[a['target_uid']]),DestinationTeamUID=str(a['target_uid']),StartDateFM=a['start_date_fm'],EndDateFM=a['end_date_fm'],
                OptionsRaw='4' if a['can_recall'] else '0',SquadNumberRaw=str(a['squad_number']),FeeToBuyRaw=str(a['fee_to_buy_raw']),WageContributionRaw=str(a['wage_contribution'])))
    elif plan['operation']=='loan-update':
        expected=[dict(row) for row in old]
        for a in plan['actions']:
            row=expected[a['expected_loan_record_index']]
            if row['LoanRecordUID']!=str(a['expected_loan_uid']) or row['PersonIndex']!=str(people[a['uid']]):raise ValueError('Update row pre-state differs')
            options=(int(row['OptionsRaw'])&~4)|(4 if a['can_recall'] else 0)
            row.update(DestinationTeamIndex=str(teams[a['target_uid']]),DestinationTeamUID=str(a['target_uid']),StartDateFM=a['start_date_fm'],EndDateFM=a['end_date_fm'],
                       OptionsRaw=str(options),SquadNumberRaw=str(a['squad_number']),FeeToBuyRaw=str(a['fee_to_buy_raw']),WageContributionRaw=str(a['wage_contribution']))
    else:
        removed={a['expected_loan_record_index'] for a in plan['actions']}
        expected=[dict(row) for row in old if int(row['LoanRecordIndex']) not in removed]
        if len(old)-len(expected)!=len(plan['actions']):raise ValueError('Expected removal count differs')
        for i,row in enumerate(expected):row['LoanRecordIndex']=str(i)
    if new!=expected:raise ValueError('Loan table differs from exact planned records/terms')
    if wb.inventory(source)!=plan['source_pins']:raise ValueError('Source changed')
    result=dict(status='PASS_INDEPENDENT_LOAN_FIXTURE_READBACK',operation=plan['operation'],actions=len(plan['actions']),
                complete_people_unchanged=True,owner_contract_and_rosters_unchanged=True,exact_loan_terms_and_delta=True,
                futures_retirements_unchanged=True,source_unchanged=True,SI='PENDING',new_career='PENDING',production_approved=False)
    wb.dump_new(run/'INDEPENDENT_VALIDATION.json',result)
    return result


if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--run',required=True);p.add_argument('--source-export',required=True)
    a=p.parse_args();print(json.dumps(verify(a.run,a.source_export),indent=2))
