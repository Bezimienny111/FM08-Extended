import csv
import json
import sqlite3
import unittest
import uuid
import player_index as pi
import workbench as wb


class IndexTests(unittest.TestCase):
    def fixture(self,duplicate=False):
        folder=wb.HERE/'runs'/('index-test-'+uuid.uuid4().hex)
        source=folder/'native';export=folder/'export'
        source.mkdir(parents=True);export.mkdir()
        (source/'people_db.dat').write_bytes(b'isolated-test-source')
        with (export/'players.csv').open('x',encoding='utf-8',newline='') as stream:
            writer=csv.writer(stream);writer.writerow(pi.FIELDS)
            writer.writerow([123,0,4,'Łukasz','Żółć','Kevin','1984-01-04',147,155,-1,'NATIVE_FIRST_LAST_REFS','CANDIDATE'])
            if duplicate:writer.writerow([123,1,5,'Inny','Gracz','','1980-01-01',100,120,-1,'REVIEW_MISSING_NAME_REFS','CANDIDATE'])
        proof=dict(source=str(source),files=wb.inventory(source),csv_sha256=wb.digest(export/'players.csv'))
        (export/'provenance.json').write_text(json.dumps(proof),encoding='utf-8')
        return source,export,folder/'players.sqlite'

    def test_lookup_and_stale_source(self):
        source,export,index=self.fixture()
        self.assertEqual(pi.build(export,index)['players'],1)
        self.assertEqual(pi.find(index,'lukasz zolc')[0]['uid'],123)
        self.assertEqual(pi.find(index,'123')[0]['common_name'],'Kevin')
        self.assertEqual(pi.find(index,'%'),[])
        with self.assertRaises(ValueError):pi.build(export,index)
        (source/'people_db.dat').write_bytes(b'changed')
        with self.assertRaises(ValueError):pi.find(index,'123')

    def test_csv_tamper(self):
        source,export,index=self.fixture()
        with (export/'players.csv').open('a',encoding='utf-8') as f:f.write('\n')
        with self.assertRaises(ValueError):pi.build(export,index)

    def test_duplicate_rejected(self):
        source,export,index=self.fixture(True)
        with self.assertRaises(sqlite3.IntegrityError):pi.build(export,index)
        with self.assertRaises((ValueError,sqlite3.DatabaseError)):pi.find(index,'123')


if __name__=='__main__':unittest.main()
