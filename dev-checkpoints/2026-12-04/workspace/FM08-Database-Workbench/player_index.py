"""Hash-bound player lookup. No native database writes or identity merging."""
import argparse
import csv
from contextlib import closing
import json
from pathlib import Path
import sqlite3
import time
import unicodedata
import workbench as wb

FIELDS = ('UID','PlayerIndex','PersonIndex','FirstName','LastName','CommonName',
          'BirthDateFM','CA','PA','ClubIndexCandidate','NameStatus','RelationStatus')


def normalize(value):
    value=value.casefold().replace('ł','l').replace('ı','i')
    return ''.join(c for c in unicodedata.normalize('NFKD',value)
                   if not unicodedata.combining(c))


def verify_source(proof):
    if wb.inventory(Path(proof['source']))!=proof['files']:
        raise ValueError('Index/export source changed; regenerate from current database')


def build(export,output):
    export,output=Path(export).resolve(),Path(output).resolve()
    proof=json.loads((export/'provenance.json').read_text(encoding='utf-8'))
    verify_source(proof)
    if wb.digest(export/'players.csv')!=proof['csv_sha256']:
        raise ValueError('Export CSV differs from provenance')
    if output.exists() or Path(proof['source']) in output.parents:
        raise ValueError('Index must be new and outside native source')
    output.parent.mkdir(parents=True,exist_ok=True)
    with output.open('xb'):pass
    started=time.perf_counter()
    with closing(sqlite3.connect(output)) as conn, conn:
        # In-memory journal/temp avoid SQLite deleting filesystem journals.
        conn.execute('PRAGMA journal_mode=MEMORY')
        conn.execute('PRAGMA temp_store=MEMORY')
        conn.execute('CREATE TABLE metadata(key TEXT PRIMARY KEY,value TEXT NOT NULL)')
        conn.execute('CREATE TABLE players(uid INTEGER PRIMARY KEY,player_index INTEGER UNIQUE NOT NULL,person_index INTEGER UNIQUE NOT NULL,first_name TEXT,last_name TEXT,common_name TEXT,birth_date_fm TEXT,ca INTEGER,pa INTEGER,club_index_candidate INTEGER,name_status TEXT,relation_status TEXT,search TEXT)')
        count=0
        with (export/'players.csv').open(encoding='utf-8-sig',newline='') as stream:
            reader=csv.DictReader(stream)
            if tuple(reader.fieldnames or [])!=FIELDS:raise ValueError('Unsupported player export schema')
            batch=[]
            for row in reader:
                if None in row or any(x is None for x in row.values()):raise ValueError('Malformed export row')
                uid,player,person=(int(row[x]) for x in FIELDS[:3])
                if not 0<uid<2147483647 or min(player,person)<0:raise ValueError('Invalid identity')
                search=normalize(' '.join(row[k] for k in ('FirstName','LastName','CommonName')))
                batch.append((uid,player,person,row['FirstName'],row['LastName'],row['CommonName'],row['BirthDateFM'],int(row['CA']),int(row['PA']),int(row['ClubIndexCandidate']),row['NameStatus'],row['RelationStatus'],search))
                count+=1
                if len(batch)>=2000:
                    conn.executemany('INSERT INTO players VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)',batch);batch=[]
            conn.executemany('INSERT INTO players VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)',batch)
        if count==0:raise ValueError('Empty player index')
        verify_source(proof)
        if wb.digest(export/'players.csv')!=proof['csv_sha256']:raise ValueError('Export changed during indexing')
        conn.executemany('INSERT INTO metadata VALUES (?,?)',[
            ('schema','2'),('status','COMPLETE'),('provenance',json.dumps(proof)),
            ('coverage','Parsed PLAYER identities only; staff/global completeness not proved')])
    return dict(status='PASS_HASH_BOUND_PLAYER_INDEX',players=count,seconds=round(time.perf_counter()-started,4),index=str(output))


def find(index,query,limit=20):
    if not 1<=limit<=100:raise ValueError('Limit must be 1..100')
    path=Path(index).resolve()
    with closing(sqlite3.connect(path.as_uri()+'?mode=ro',uri=True)) as conn:
        conn.row_factory=sqlite3.Row
        metadata=dict(conn.execute('SELECT key,value FROM metadata'))
        if metadata.get('status')!='COMPLETE' or metadata.get('schema')!='2':raise ValueError('Index incomplete or unsupported')
        verify_source(json.loads(metadata['provenance']))
        if query.isdecimal():
            rows=conn.execute('SELECT * FROM players WHERE uid=?',(int(query),)).fetchall()
        else:
            words=normalize(query).split()
            if not words:raise ValueError('Enter a name or UID')
            terms=['%'+word.replace('\\','\\\\').replace('%','\\%').replace('_','\\_')+'%' for word in words]
            rows=conn.execute('SELECT * FROM players WHERE '+' AND '.join("search LIKE ? ESCAPE '\\'" for _ in words)+' ORDER BY uid LIMIT ?',terms+[limit]).fetchall()
        return [dict(row) for row in rows]


def main():
    p=argparse.ArgumentParser(description=__doc__)
    sub=p.add_subparsers(dest='command',required=True)
    b=sub.add_parser('build');b.add_argument('--export',required=True);b.add_argument('--output',required=True)
    s=sub.add_parser('find');s.add_argument('--index',required=True);s.add_argument('--query',required=True);s.add_argument('--limit',type=int,default=20)
    a=p.parse_args()
    result=build(a.export,a.output) if a.command=='build' else find(a.index,a.query,a.limit)
    print(json.dumps(result,ensure_ascii=False,indent=2))


if __name__=='__main__':main()
