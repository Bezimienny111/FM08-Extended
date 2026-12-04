import csv
import json
import unittest
from unittest.mock import patch
import test_player_index as fixtures
import relation_index as ri
import relation_snapshot as rs
import workbench as wb


class RelationIndexTests(unittest.TestCase):
    def fixture(self):
        source,export,_=fixtures.IndexTests().fixture()
        def write(name,rows):
            with (export/name).open('x',encoding='utf-8',newline='') as f:
                w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
        write('ownership.csv',[dict(PersonUID=123,PersonIndex=4,Status='TYPED_OWNER_ONE_CONTRACT',OwnerTeamIndex=565,OwnerFamilyReference=439,OwnerTeamUIDVerified=654)])
        write('clubs.csv',[dict(TeamIndex=565,TeamUID=654),dict(TeamIndex=126,TeamUID=1139)])
        write('rosters.csv',[dict(TeamIndex=565,TeamUID=654,PersonIndex=4)])
        write('loans.csv',[dict(LoanRecordIndex=0,PersonIndex=4,DestinationTeamIndex=126,StartDateFM='2007-07-01',EndDateFM='2008-06-30')])
        write('future-transfers.csv',[dict(RecordIndex=0,PersonIndex=4,DestinationTeamIndex=126,EffectiveDateFM='2008-07-01')])
        write('retirements.csv',[dict(PersonUID=123,RetirementDateFM='2009-01-01')])
        wb.dump_new(export/'relation-result.json',dict(NativeWrites=0,FutureTransfers='SUPPORTED'))
        proof=json.loads((export/'provenance.json').read_text(encoding='utf-8'))
        proof['exports']={p.name:wb.digest(p) for p in export.iterdir() if p.name!='provenance.json'}
        (export/'provenance.json').write_text(json.dumps(proof),encoding='utf-8')
        return source,export,export.parent/'relations.sqlite'

    def test_index_equals_csv_preview(self):
        source,export,index=self.fixture();ri.build(export,index)
        for when in ['2007-07-01','2008-07-01','2009-02-01']:
            self.assertEqual(ri.inspect(index,123,when),rs.inspect(export,123,when))
        self.assertEqual(len(ri.inspect(index,123,'2007-07-01')['active_loans']),1)
        with self.assertRaises(ValueError):ri.inspect(index,123,'2007-07-01',{'foreign':'snapshot'})
        with self.assertRaises(ValueError):ri.build(export,index)

    def test_modified_export_and_source_refused(self):
        source,export,index=self.fixture();ri.build(export,index)
        (source/'people_db.dat').write_bytes(b'changed')
        with self.assertRaises(ValueError):ri.inspect(index,123,'2007-07-01')
        source,export,index=self.fixture();ri.build(export,index)
        with (export/'loans.csv').open('a',encoding='utf-8') as f:f.write('\n')
        with self.assertRaises(ValueError):ri.inspect(index,123,'2007-07-01')

    def test_batched_lookup_validates_snapshot_once(self):
        _,export,index=self.fixture();ri.build(export,index)
        requests=[(123,'2007-07-01'),(123,'2008-07-01'),(123,'2009-02-01')]
        expected=[ri.inspect(index,*request) for request in requests]
        with patch.object(rs,'verify',wraps=rs.verify) as verified:
            self.assertEqual(ri.inspect_many(index,requests),expected)
            self.assertEqual(verified.call_count,1)
        with self.assertRaises(ValueError):ri.inspect_many(index,[])
        with self.assertRaises(ValueError):ri.inspect_many(index,[(True,'2007-07-01')])


if __name__=='__main__':unittest.main()
