"""Technical pointer-free finance archive, bound to an exact opaque native snapshot.

This is not an installed FM save channel: the game-thread/save barrier and native
snapshot producer must still prove that native cash and returned flags are paired.
"""
import argparse
import base64
import hashlib
import json
from pathlib import Path
import struct
import workbench as wb

YEAR_BYTES=4832
MAX_YEARS=512
KIND='WORKBENCH_SUPERLEAGUE_FINANCE_TECHNICAL_ARCHIVE'


def sha(raw):return hashlib.sha256(raw).hexdigest()


def decode_year(raw,world,policy,schedule):
    if len(raw)!=YEAR_BYTES:raise ValueError('Exact pointer-free finance year size required')
    magic,abi,size,season,competition=struct.unpack_from('<5I',raw)
    if (magic,abi,size)!=(0x53475931,1,YEAR_BYTES) or not 1900<=season<=2200 or not 0<competition<2147483647:
        raise ValueError('Unknown finance year ABI/identity')
    if any(len(pin)!=64 or bytes.fromhex(pin)==bytes(32) for pin in [world,policy,schedule]):
        raise ValueError('Nonzero explicit world/policy/schedule fingerprints required')
    if raw[20:116]!=bytes.fromhex(world+policy+schedule):raise ValueError('Saved world or policy differs')
    teams=struct.unpack_from('<20i',raw,116)
    if list(teams)!=sorted(set(teams)) or any(uid<=0 for uid in teams):raise ValueError('Sorted unique20TEAM field required')
    frozen,returned=struct.unpack_from('<2I',raw,196)
    if frozen&~8191:raise ValueError('Unknown frozen group flags')
    paid=0;total=0;groups=[]
    from datetime import date
    for g in range(13):
        due=struct.unpack_from('<I',raw,204+4*g)[0]
        facts=raw[256+32*g:288+32*g]
        block=raw[672+320*g:992+320*g]
        if not frozen&(1<<g):
            if due or facts!=bytes(32) or block!=bytes(320):raise ValueError('Unfrozen group retains amounts/receipts')
            continue
        if facts==bytes(32):raise ValueError('Frozen group missing authenticated-facts fingerprint')
        try:day=date(due//10000,due//100%100,due%100)
        except ValueError as error:raise ValueError('Invalid obligation date') from error
        if g<12:
            if day!=date(season+int(g>=6),(6+g)%12+1,1):raise ValueError('Monthly obligation date differs')
        elif not date(season,7,1)<=day<=date(season+1,6,30):raise ValueError('Final obligation outside season')
        rows=[dict(zip(['team_uid','gbp','native_base','paid'],struct.unpack_from('<4i',block,16*i))) for i in range(20)]
        if ([r['team_uid'] for r in rows]!=list(teams) or any(not 0<r['native_base']<=1000000000 or r['paid'] not in (0,1) for r in rows)):
            raise ValueError('Invalid quote/paid flag or wrong club order')
        expected=[8867084 if g<4 else 8867083]*20 if g<12 else [3760000*i for i in range(1,21)]
        if sorted(r['gbp'] for r in rows)!=expected:raise ValueError('Amounts do not match approved monthly/final model')
        paid+=sum(r['paid'] for r in rows);total+=sum(r['gbp'] for r in rows if r['paid'])
        groups.append(dict(group=g,due=day.isoformat(),facts_sha256=facts.hex(),rows=rows))
    if paid!=returned:raise ValueError('Returned-credit counter differs from receipts')
    return dict(season=season,competition_uid=competition,team_uids=list(teams),frozen=frozen,returned_credits=returned,
                paid_gbp=total,complete=frozen==8191 and returned==260,groups=groups)


def native_pin(path):
    path=Path(path).resolve()
    if not path.is_file() or path.is_symlink():raise ValueError('Stable native snapshot file required')
    before=path.stat();digest=wb.digest(path);after=path.stat()
    if (before.st_size,before.st_mtime_ns)!=(after.st_size,after.st_mtime_ns):raise ValueError('Native snapshot changed during hashing')
    return dict(bytes=after.st_size,sha256=digest)


def envelope(native,raw_years,world,policy,schedule):
    if not 1<=len(raw_years)<=MAX_YEARS:raise ValueError('Bounded nonempty complete year history required')
    parsed=[decode_year(raw,world,policy,schedule) for raw in raw_years]
    keys=[(row['season'],row['competition_uid']) for row in parsed]
    if keys!=sorted(set(keys)):raise ValueError('Duplicate or unordered season history')
    if len({row['competition_uid'] for row in parsed})!=1:raise ValueError('First pilot archive supports exactly one league')
    if any(not row['complete'] for row in parsed[:-1]):raise ValueError('Prior year incomplete; do not silently discard or reset it')
    return dict(schema=1,kind=KIND,native_snapshot=native,world=world,policy=policy,schedule=schedule,
        years=[dict(sha256=sha(raw),data_base64=base64.b64encode(raw).decode('ascii')) for raw in raw_years],
        returned_credits=sum(row['returned_credits'] for row in parsed),native_game_verified=False,
        save_barrier_integrated=False,installed=False)


def validate(data,native,world,policy,schedule):
    if data.get('schema')!=1 or data.get('kind')!=KIND or data.get('native_snapshot')!=native:
        raise ValueError('Archive schema or exact paired native snapshot differs')
    if (data.get('world'),data.get('policy'),data.get('schedule'))!=(world,policy,schedule):raise ValueError('Archive binding differs')
    years=data.get('years',[])
    if not 1<=len(years)<=MAX_YEARS:raise ValueError('Bounded nonempty year list required')
    raws=[]
    for row in years:
        encoded=row.get('data_base64','')
        if not isinstance(encoded,str) or len(encoded)>7000:raise ValueError('Bounded finance block required')
        raw=base64.b64decode(encoded,validate=True)
        if sha(raw)!=row.get('sha256'):raise ValueError('Finance block checksum differs')
        raws.append(raw)
    rebuilt=envelope(native,raws,world,policy,schedule)
    if data!=rebuilt:raise ValueError('Archive metadata or field set differs from canonical form')
    return [decode_year(raw,world,policy,schedule) for raw in raws]


def stage(native,years,output,world,policy,schedule):
    native=Path(native).resolve();output=Path(output).resolve()
    if (wb.HERE/'runs').resolve() not in output.parents or output.exists():raise ValueError('New output under Workbench/runs required')
    paths=[Path(p).resolve() for p in years]
    if any(p.stat().st_size!=YEAR_BYTES or p.is_symlink() for p in paths):raise ValueError('Exact regular finance blocks required')
    raws=[p.read_bytes() for p in paths];pin=native_pin(native)
    data=envelope(pin,raws,world,policy,schedule)
    validated=validate(data,pin,world,policy,schedule)
    output.mkdir(parents=True,exist_ok=False);wb.dump_new(output/'ARCHIVE.json',data)
    readback=json.loads((output/'ARCHIVE.json').read_text(encoding='utf-8'))
    if native_pin(native)!=pin or any(p.read_bytes()!=raw for p,raw in zip(paths,raws)):raise ValueError('Source changed during staging')
    assert validate(readback,pin,world,policy,schedule)==validated
    result=dict(schema=1,status='PASS_TECHNICAL_ARCHIVE_FILE_ROUNDTRIP_NOT_FM_SAVE_CHANNEL',
        archive_sha256=wb.digest(output/'ARCHIVE.json'),native_snapshot=str(native),native_pin=pin,
        years=len(raws),returned_credits=data['returned_credits'],
        source_year_pins={str(p):sha(raw) for p,raw in zip(paths,raws)},builder_sha256=wb.digest(Path(__file__)),
        game_accessed=False,runtime_ready=False,native_game_credits=0)
    wb.dump_new(output/'RESULT.json',result);return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--native',required=True);p.add_argument('--year',action='append',required=True)
    for key in ['world','policy','schedule','output']:p.add_argument('--'+key,required=True)
    a=p.parse_args();r=stage(a.native,a.year,a.output,a.world,a.policy,a.schedule)
    print(json.dumps(dict(status=r['status'],years=r['years'],returned_credits=r['returned_credits'],runtime_ready=False)))
