"""Verify the three actual weekly save journals and hash-bound companions."""
from datetime import datetime,timedelta,timezone
import base64
import hashlib
import json
from pathlib import Path
import shutil
import struct

ROOT=Path(__file__).resolve().parents[3]
BASE=ROOT/'FmLauncher/data/research/UEFA_LAUNCHER_INTEGRATION_20261124'
PACKAGE=ROOT/'Launcher_UEFA_PORTABLE_DEV_20261125_102716_014653/AutosaveFix_X50_20261126_145904_429385'
CAPTURE=BASE/'autosave-recovery-load-20261126T151306630200Z'
def load(p):return json.loads(p.read_text(encoding='utf-8-sig'))
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
native=load(CAPTURE/'authenticated/RESULT.json')
assert native['Status']=='AUTHENTICATED_MODERN_SAVE_FINANCE_QUALIFIERS_CARDS_EXACT_TO_PASSIVE_CAPTURE'
journals=[(p,load(p)) for p in (PACKAGE/'journals').rglob('*.pending')]
closes=sorted([(p,d) for p,d in journals if d['Kind']=='native-close-observed'],key=lambda v:v[1]['Request']['RequestId'])
assert len(closes)==3
results=[]
for file,d in closes:
    request,receipt,fingerprint=d['Request'],d['Receipt'],d['Fingerprint']
    matches=[(p,x) for p,x in journals if x['Kind']=='prepared' and x['Request']==request]
    assert len(matches)==1
    prepared=matches[0][1]
    assert prepared['Envelope']==d['Envelope']
    assert receipt['RuntimeEpoch']==request['RuntimeEpoch'] and receipt['NativeToken']==request['NativeToken'] and receipt['PackedDate']==request['PackedDate']
    assert Path(receipt['FullPath']).stem==request['SaveName']
    companion=ROOT/'Dane/games/.fm08-uefa'/(fingerprint['Sha256']+'.uefa')
    raw=companion.read_bytes()
    assert raw[:8]==b'FMUEFAC1' and struct.unpack_from('<I',raw,8)[0]==1
    assert struct.unpack_from('<q',raw,12)[0]==fingerprint['Length']
    assert raw[20:52].hex()==fingerprint['Sha256']
    assert hashlib.sha256(raw[:-32]).digest()==raw[-32:]
    envelope=base64.b64decode(d['Envelope'],validate=True)
    assert struct.unpack_from('<I',raw,52)[0]==len(envelope)
    assert len(raw)==56+len(envelope)+32 and raw[56:-32]==envelope
    date=(datetime(request['PackedDate']>>16,1,1)+timedelta(days=request['PackedDate']&65535)).strftime('%Y-%m-%d')
    results.append(dict(RequestId=request['RequestId'],Date=date,EventWatermark=request['EventWatermark'],
        NativeFileSHA256=fingerprint['Sha256'],NativeFileBytes=fingerprint['Length'],NativeCloseJournal=str(file),
        Companion=str(companion),CompanionBytes=len(raw),ExactFrozenEnvelope=True,
        SourceName=request['SaveName'],PhysicalOldNativeFile='Only latest path bytes remain; prior exact fingerprints and completed-close witnesses retained'))
assert [r['Date'] for r in results]==['2008-07-06','2008-07-13','2008-07-20']
latest=ROOT/'Dane/games/UEFA_X50_RECOVERED_B.fm'
assert sha(latest)==results[-1]['NativeFileSHA256']==native['SaveSha256']
assert latest.stat().st_size==results[-1]['NativeFileBytes']
original=ROOT/'Dane/games/UEFA_X50_RECOVERED_A.fm'
assert sha(original)=='1330affd19b02062051f4dbcbb5047487cecc1b1eb780acd16712d144834092f'
old_finance=BASE/'autosave-recovery-load-20261126T150409787164Z/finance.bin'
assert (CAPTURE/'finance.bin').read_bytes()==old_finance.read_bytes()
proof=dict(UTC=datetime.now(timezone.utc).isoformat(),Status='PASS_THREE_REAL_WEEKLY_SAVES_COMMITTED_AND_LATEST_MATCHES_LIVE_CORE',
    Saves=results,CurrentDate='2008-07-20',LatestPhysicalNativeVerified=True,
    LatestLiveFinanceQualifiersCardsMatch=str(CAPTURE/'authenticated/RESULT.json'),
    WholeOldFinanceArchiveExact=True,PreservedCredits=504,FinancialEvents=515,
    OriginalJune29PointPreservedAs=str(original),
    AutosaveBehaviour='Weekly saves overwrite the current RECOVERED_B filename; A remains the untouched original return point',
    NarrowLiteralScope='These loaded-career requests use the named wide string UEFA_X50_RECOVERED_B. This is real weekly-save regression proof, not a new runtime execution of the previously failing first unnamed-career ASCII literal; that exact case remains actual-trace replay plus owned26-check proof.',
    ReloadLatestWeekly='Not requested; initial recovered B reload was already runtime verified',
    GameMemoryWrites=0,NativeCalls=0,SourceSaveWrites=0,DatabaseWrites=0,NoFilesDeleted=True)
with (CAPTURE/'WEEKLY_SAVES_VERIFIED.json').open('x',encoding='utf-8') as f:json.dump(proof,f,indent=2)
addition='''

## 26 November 2026: three real weekly saves verified after managed fix

The user enabled weekly saves and continued to20July2008. Under managed7b572a1f,
three saves completed on6,13,20July; journals show durable prepare followed by
same-epoch/world/date native close and physical companion commit. All three
bound .uefa headers, full SHA256 checksums and envelope bytes match their exact
prepared/close journals. Earlier native B bytes were subsequently overwritten
by FM; do not claim fresh independent hashing of those historical native files.
Their exact fingerprints and completed-close witnesses remain retained.

The current B file independently hashes to
ccc1afa2c86785d5559bd487c46e2f06b9a1c0621de0d3a797cba2e1e1fb6088,
222,949,850 bytes. Its authenticated .uefa is753,906 bytes. Passive FM5252
capture matches the latest saved Finance2, qualifying and card images exactly.
Whole8,163,136-byte finance archive also matches the recovered29June baseline:
504 credits/515 financial events, no repeated retained payment. Event watermark
is982 after qualifying matches. Latest weekly save reload is not newly claimed;
the initial recovered B load was separately confirmed earlier.

These weekly saves use the loaded career's wide name UEFA_X50_RECOVERED_B.
They prove real weekly-save regression success, not a fresh runtime occurrence
of the specific ASCII `auto save` literal in a first unnamed career. That exact
failure has actual original trace reproduction and26 owned corrected/negative
checks; keep the scopes distinct. No broader filename-validation bypass.

FM overwrote B during weekly autosaves; the original29June point remains
byte-identical as UEFA_X50_RECOVERED_A.fm (1330affd...). This is user/game save
behaviour, not an agent overwrite. All tools here are read-only toward saves,
databases and live process memory. Further long holiday to1August2010 remains
available for valuation/renewal testing. Those long-term results are not proved
by these three successful weekly saves.

Evidence: UEFA_LAUNCHER_INTEGRATION_20261124/autosave-recovery-load-20261126T151306630200Z/
WEEKLY_SAVES_VERIFIED.json and authenticated/RESULT.json; package journals/loads.
'''
for name in ['ENGINE_MAP.md','UEFA_LAUNCHER_INTEGRATION.md','09_FINANCES_REPUTATION_SPONSORS.md']:
    path=ROOT/'FmLauncher/documentation'/name
    with path.open('a',encoding='utf-8') as f:f.write(addition)
    mirror=ROOT/'documentation'/name
    shutil.copy2(path,mirror)
    assert sha(path)==sha(mirror)
with (ROOT/'FmLauncher/data/research/PLAYER_MARKET_AND_RENEWALS_20261116/CHECKPOINT.md').open('a',encoding='utf-8') as f:f.write(addition)
resume=ROOT/'wznowienie.md';old=resume.read_text(encoding='utf-8-sig')
resume.write_text('LATEST 26NOV_THREE_WEEKLY_SAVES6_13_20JUL2008_REAL_CLOSE_COMPANIONS_PASS; CURRENT_B_CCC1AFA2_AUTH_LIVE_FINANCE_QUALIFIERS_CARDS_EXACT_504CREDITS_NO_REPAY; ORIGINAL_JUNE29_PRESERVED_A; FIRST_UNNAMED_ASCII_LITERAL_RUNTIME_STILL_DISTINCT_FROM_WIDE_NAMED_WEEKLY_REGRESSION; LONG_HOLIDAY_VALUATIONS_TO2010_PENDING; UEFA_LAUNCHER_INTEGRATION_20261124/autosave-recovery-load-20261126T151306630200Z/WEEKLY_SAVES_VERIFIED.json\n\n'+old,encoding='utf-8')
print(json.dumps({'Status':proof['Status'],'Dates':[r['Date'] for r in results],'PreservedCredits':504,'OriginalReturnPoint':original.name},ensure_ascii=True))
