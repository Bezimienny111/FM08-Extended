import csv
import json
from pathlib import Path
import unittest
import uuid
import history_receipts as hr
import workbench as wb


class HistoryTests(unittest.TestCase):
    def fixture(self):
        folder=wb.HERE/'runs'/('history-receipt-test-'+uuid.uuid4().hex);folder.mkdir()
        paths={k:folder/(k+('.csv' if k=='review_csv' else '.jsonl' if k=='aggregate_user' else '.json')) for k in hr.KEYS}
        rows=[dict(Pair=i,UID_A=str(1000+i),UID_B=str(2000+i),Name_A='Fixture '+str(i),DOB_A='1984-01-04',DOB_B='1984-01-04',Status='CANDIDATE_NOT_AUTOMATICALLY_CONFIRMED') for i in range(2,131)]
        wb.dump_new(paths['review_json'],rows)
        with paths['review_csv'].open('x',encoding='utf-8-sig',newline='') as stream:
            writer=csv.DictWriter(stream,fieldnames=list(rows[0]));writer.writeheader();writer.writerows(rows)
        quote='Fixture explicit keep A retire B'
        first=dict(Action='RETIRE_FREE_DUPLICATE',UserDecision='ten bez klubu do emerytury',Status='APPROVED_NOT_APPLIED',Pair=1,
                   KeepActiveUID=1001,RetireUID=2001,PhysicalPersonRemoval=False,RetirementDate='2007-01-01')
        bulk=dict(Action='RETIRE_ALL_REVIEW_B_KEEP_ALL_A',Pairs=129,Status='APPROVED_NOT_APPLIED',UserDecision=quote,
                  ReviewSHA256=wb.digest(paths['review_csv']),RetirementDate='2007-01-01')
        paths['aggregate_user'].write_text('\n'.join(json.dumps(x) for x in (first,bulk)),encoding='utf-8')
        wb.dump_new(paths['aggregate_plan'],dict(Status='USER_APPROVED_READY_FOR_TYPED_PREFLIGHT',UserDecision=quote,PhysicalPersonRemoval=False,
            RetirementDate='2007-01-01',ReviewSHA256=bulk['ReviewSHA256'],ReviewJSONSHA256=wb.digest(paths['review_json']),Pairs=rows,
            Pair1=dict(KeepUID=1001,RetireUID=2001),KeepUIDs=list(range(1001,1131)),RetireUIDs=list(range(2001,2131))))
        wb.dump_new(paths['four'],dict(status='ALL_FOUR_EXPLICITLY_APPROVED',decisions=[dict(player='Fixture extra',keep=3000+i,retire=4000+i) for i in range(4)]))
        wb.dump_new(paths['kevin'],dict(UserDecision='A approved2026-11-18',NoFileDeletion=True,RetirementDate='2007-01-01',KeepUid=5001,RetireUid=5002,
            Names=dict(FirstName='Kevin',LastName='Santos Lopes de Macedo',CommonName='Kevin')))
        return folder,paths

    def test_exact_direction_replay_and_normalized_forgery(self):
        folder,paths=self.fixture();output=folder/'normalized.json';r=hr.prepare(paths,output)
        self.assertEqual(len(r['decisions']),135);self.assertEqual(hr.load(output),r['decisions'])
        self.assertEqual(r['decisions'][0]['keep'],1001);self.assertEqual(r['decisions'][1]['retire'],2002)
        r['decisions'][1]['keep'],r['decisions'][1]['retire']=r['decisions'][1]['retire'],r['decisions'][1]['keep']
        tampered=folder/'tampered.json';wb.dump_new(tampered,r)
        with self.assertRaisesRegex(ValueError,'differ from receipts'):hr.load(tampered)

    def test_review_file_changed_or_pair_sets_changed(self):
        folder,paths=self.fixture();output=folder/'normalized.json';hr.prepare(paths,output)
        paths['review_csv'].write_text('changed',encoding='utf-8')
        with self.assertRaisesRegex(ValueError,'input changed'):hr.load(output)
        with self.assertRaisesRegex(ValueError,'CSV does not match'):hr.prepare(paths,folder/'refused.json')
        self.assertFalse((folder/'refused.json').exists())
        folder,paths=self.fixture();p=json.loads(paths['aggregate_plan'].read_text());p['KeepUIDs'][0]=999
        paths['aggregate_plan'].write_text(json.dumps(p),encoding='utf-8')
        with self.assertRaisesRegex(ValueError,'UID sets differ'):hr.prepare(paths,folder/'refused.json')

    def test_unapproved_or_conflicting_decision_refuses(self):
        folder,paths=self.fixture();p=json.loads(paths['aggregate_plan'].read_text());p['Status']='DRAFT'
        paths['aggregate_plan'].write_text(json.dumps(p),encoding='utf-8')
        with self.assertRaisesRegex(ValueError,'not the approved'):hr.prepare(paths,folder/'refused.json')
        folder,paths=self.fixture();p=json.loads(paths['kevin'].read_text());p['RetireUid']=2001
        paths['kevin'].write_text(json.dumps(p),encoding='utf-8')
        with self.assertRaisesRegex(ValueError,'pair overlap'):hr.prepare(paths,folder/'refused.json')

    def test_missing_receipt_or_unbound_report_output(self):
        folder,paths=self.fixture();wrong=dict(paths);wrong.pop('aggregate_user')
        with self.assertRaisesRegex(ValueError,'six historical'):hr.prepare(wrong,folder/'refused.json')
        with self.assertRaisesRegex(ValueError,'Workbench/runs'):hr.prepare(paths,wb.HERE/'forbidden-history.json')
        self.assertFalse((wb.HERE/'forbidden-history.json').exists())


if __name__=='__main__':unittest.main()
