"""Indexed view of verified relation exports. No native database changes."""
import argparse
from contextlib import closing
import json
from pathlib import Path
import sqlite3
import time
import relation_snapshot as rs
import workbench as wb

TABLES=(('players','players.csv','UID','PersonIndex'),
        ('owners','ownership.csv','PersonUID','PersonIndex'),
        ('clubs','clubs.csv','TeamIndex',None),
        ('rosters','rosters.csv','TeamIndex','PersonIndex'),
        ('loans','loans.csv','LoanRecordIndex','PersonIndex'),
        ('futures','future-transfers.csv','RecordIndex','PersonIndex'),
        ('retirements','retirements.csv','PersonUID',None))


def build(export,output):
    export,output=Path(export).resolve(),Path(output).resolve()
    started=time.perf_counter();proof,summary=rs.verify(export)
    if output.exists() or Path(proof['source']) in output.parents:raise ValueError('Expected new index outside native source')
    audit=rs.audit(export)
    output.parent.mkdir(parents=True,exist_ok=True)
    with output.open('xb'):pass
    counts={}
    with closing(sqlite3.connect(output)) as conn,conn:
        conn.execute('PRAGMA journal_mode=MEMORY');conn.execute('PRAGMA temp_store=MEMORY')
        conn.execute('CREATE TABLE metadata(key TEXT PRIMARY KEY,value TEXT NOT NULL)')
        for table,name,key,person in TABLES:
            conn.execute(f'CREATE TABLE {table}(seq INTEGER PRIMARY KEY,entity_key INTEGER NOT NULL,person INTEGER,data TEXT NOT NULL)')
            total=0;batch=[]
            available=name in proof['exports']
            if not available and table!='futures':raise ValueError('Missing relation export: '+name)
            if available:
                for row in rs.records(export,name):
                    batch.append((total,int(row[key]),int(row[person]) if person else None,json.dumps(row,ensure_ascii=False)))
                    total+=1
                    if len(batch)==2000:
                        conn.executemany(f'INSERT INTO {table} VALUES (?,?,?,?)',batch);batch=[]
                conn.executemany(f'INSERT INTO {table} VALUES (?,?,?,?)',batch)
            conn.execute(f'CREATE {"" if table=="rosters" else "UNIQUE "}INDEX {table}_key ON {table}(entity_key)')
            if person:conn.execute(f'CREATE INDEX {table}_person ON {table}(person)')
            counts[table]=total
        after,_=rs.verify(export)
        if after!=proof:raise ValueError('Export provenance changed during indexing')
        conn.executemany('INSERT INTO metadata VALUES (?,?)',[
            ('schema','1'),('status','COMPLETE'),('export',str(export)),
            ('provenance_sha256',wb.digest(export/'provenance.json')),('summary',json.dumps(summary)),('audit',json.dumps(audit))])
    return dict(status='PASS_RELATION_INDEX',counts=counts,seconds=round(time.perf_counter()-started,4),index=str(output),native_writes=0)


def inspect(index,uid,as_of,expected_source_files=None):
    return inspect_many(index,[(uid,as_of)],expected_source_files)[0]


def inspect_many(index,requests,expected_source_files=None):
    """Validate one pinned snapshot once, then read all requested UID/date pairs."""
    requests=list(requests)
    if not requests:raise ValueError('Empty relation batch')
    path=Path(index).resolve()
    with closing(sqlite3.connect(path.as_uri()+'?mode=ro',uri=True)) as conn:
        meta=dict(conn.execute('SELECT key,value FROM metadata'))
        if meta.get('schema')!='1' or meta.get('status')!='COMPLETE':raise ValueError('Unsupported/incomplete relation index')
        export=Path(meta['export'])
        if wb.digest(export/'provenance.json')!=meta['provenance_sha256']:raise ValueError('Relation provenance changed')
        proof,summary=rs.verify(export)
        if expected_source_files is not None and proof['files']!=expected_source_files:raise ValueError('Relation index belongs to another database snapshot')
        def rows(table,column,value):
            return [json.loads(r[0]) for r in conn.execute(f'SELECT data FROM {table} WHERE {column}=? ORDER BY seq',(value,))]
        result=[]
        for uid,as_of in requests:
            if type(uid) is not int or uid<=0:raise ValueError('Explicit integer UID required')
            players,owners=rows('players','entity_key',uid),rows('owners','entity_key',uid)
            if len(players)!=1 or len(owners)!=1:raise ValueError('UID not uniquely indexed in relations')
            player,owner=players[0],owners[0];person=int(player['PersonIndex'])
            roster=rows('rosters','person',person)
            teams={}
            for member in roster:
                team=rows('clubs','entity_key',int(member['TeamIndex']))
                if len(team)!=1:raise ValueError('Roster TEAM missing/ambiguous')
                teams[int(member['TeamIndex'])]=team[0]
            result.append(rs.describe(proof,summary,uid,as_of,player,owner,rows('retirements','entity_key',uid),
                              rows('loans','person',person),rows('futures','person',person),roster,teams))
        return result


def main():
    p=argparse.ArgumentParser(description=__doc__);s=p.add_subparsers(dest='command',required=True)
    a=s.add_parser('build');a.add_argument('--export',required=True);a.add_argument('--output',required=True)
    a=s.add_parser('inspect');a.add_argument('--index',required=True);a.add_argument('--uid',type=int,required=True);a.add_argument('--as-of',required=True)
    a=p.parse_args();r=build(a.export,a.output) if a.command=='build' else inspect(a.index,a.uid,a.as_of)
    print(json.dumps(r,ensure_ascii=False,indent=2))


if __name__=='__main__':main()
