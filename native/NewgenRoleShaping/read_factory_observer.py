"""Read a hash-pinned PRIVATE diagnostic ring; no writes, calls or attachment.

Run only after a fresh diagnostic launch. Counts with any drop/overwrite are
explicitly incomplete; unknown callers are retained rather than made eligible.
"""
import argparse
from collections import Counter
from datetime import datetime, timezone
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent.parent/'UefaModern'))
from private_readonly_process import PrivateReadOnly
from read_annual_inputs import DATABASE, DATE, GET_ITEM

HEADER = 32
CAPACITY = 4096
EVENT_BYTES = {1: 156, 2: 156, 3: 168, 4: 172}
REGISTERED_SITES = {0x883F0A: 0x883F26, 0x8840BA: 0x8840D5, 0x8843B4: 0x8843CD}
COUNTER_BYTES = 12


def layout(header):
    abi, size = struct.unpack_from('<2I', header)
    event_size = EVENT_BYTES.get(abi)
    footer = COUNTER_BYTES if abi >= 3 else 0
    if event_size is None or size != HEADER + event_size*CAPACITY + footer:
        raise ValueError('Invalid observer layout')
    return abi, size, event_size, footer


def decode(raw):
    abi, size, event_size, footer = layout(raw)
    if len(raw) != size:
        raise ValueError('Invalid observer size')
    enabled,lock,count,overwritten,busy,invalid = struct.unpack_from('<6I',raw,8)
    if enabled != 1 or lock != 0 or count > 0x7FFFFFFF:
        raise ValueError('Observer not configured, busy or invalid')
    rows = []
    for sequence in range(max(1,count-CAPACITY+1),count+1):
        at = HEADER+((sequence-1)%CAPACITY)*event_size
        fields = struct.unpack_from('<17I2h2H80B',raw,at)
        if fields[0] != sequence:
            raise ValueError('Non-atomic or mismatched ring sequence')
        if abi >= 2 and fields[20] not in (0, 1):
            raise ValueError('Invalid donor flag')
        rows.append(dict(Sequence=fields[0],Thread=fields[1],PackedDate=fields[2],Player=fields[3],
            Person=fields[4],UID=fields[5],PersonIndex=fields[6],Caller=fields[7],Family=fields[8],Flags=fields[9],
            Arguments=list(fields[10:17]),CA=fields[17],PA=fields[18],X87Control=fields[19],
            DonorPresent=bool(fields[20]) if abi >= 2 else None, Attributes=list(fields[21:])))
        if abi >= 3:
            site, club_uid, flags = struct.unpack_from('<3I',raw,at+EVENT_BYTES[2])
            profile_hash = struct.unpack_from('<I',raw,at+EVENT_BYTES[3])[0] if abi == 4 else 0
            if site:
                if REGISTERED_SITES.get(fields[7]) != site or not 1 <= club_uid <= 0x7FFFFFFF or flags > (63 if abi == 4 else 7):
                    raise ValueError('Invalid registration observation')
                rows[-1]['Registration'] = dict(Site=site, ClubUID=club_uid, FullContract=bool(flags&1),
                    SameAbility=bool(flags&2), SameProfile=bool(flags&4))
                if abi == 4:
                    checked, applied, refused = (bool(flags&bit) for bit in (8, 16, 32))
                    if ((applied or refused) and not checked or applied and refused or
                            checked and (flags&7!=7 or fields[20] or fields[9]!=7) or
                            profile_hash and not applied):
                        raise ValueError('Invalid trial receipt')
                    rows[-1]['Registration'].update(TrialChecked=checked,TrialApplied=applied,
                        TrialRefused=refused,AppliedProfileHash=profile_hash if applied else None)
            elif club_uid or flags or profile_hash:
                raise ValueError('Registration observation has no site')
    if overwritten != max(0,count-CAPACITY):
        raise ValueError('Ring overwrite accounting differs')
    registration = None
    if abi >= 3:
        seen, matched, unmatched = struct.unpack_from('<3I',raw,size-footer)
        retained = [row['Registration'] for row in rows if 'Registration' in row]
        if seen != matched+unmatched or not len(retained) <= matched <= len(retained)+overwritten:
            raise ValueError('Registration accounting differs or is in flight')
        registration = dict(Seen=seen,Matched=matched,Unmatched=unmatched,Retained=len(retained),
            WithFullContract=sum(r['FullContract'] for r in retained),
            SameAbility=sum(r['SameAbility'] for r in retained),SameProfile=sum(r['SameProfile'] for r in retained))
        if abi == 4:
            registration.update(TrialChecked=sum(r['TrialChecked'] for r in retained),
                TrialApplied=sum(r['TrialApplied'] for r in retained),TrialRefused=sum(r['TrialRefused'] for r in retained))
    status = ('PASSIVE_READOUT_OF_PRIVATE_ATTRIBUTE_TRIAL' if abi == 4
              else 'PASSIVE_DIAGNOSTIC_NOT_ATTRIBUTE_MUTATION')
    return dict(Status=status,ABI=abi,Count=count,Retained=len(rows),
        Overwritten=overwritten,BusyDrops=busy,InvalidReads=invalid,
        CaptureComplete=(overwritten==busy==invalid==0),
        Families=dict(Counter(str(r['Family']) for r in rows)),
        DonorPresentByCaller=dict(sorted(Counter(
            f"{r['Caller']:08X}:{int(r['DonorPresent'])}" for r in rows
            if r['DonorPresent'] is not None).items())),
        UnknownCallers=sorted({r['Caller'] for r in rows if r['Family']==0}),
        Registration=registration,MutationEligibilityProved=False,Events=rows)


def profile_hash(values):
    digest = 2166136261
    for value in values:
        digest = ((digest ^ value) * 16777619) & 0xFFFFFFFF
    return digest


def read_profiles(reader, events):
    # Mirror both typed branches of PERSON-by-index at 0xC21650.
    manager = reader.u32(DATABASE+0x38)
    registry_addresses = (manager+0x10, reader.u32(manager+4))
    headers = [reader.read(address,16) for address in registry_addresses]
    registries = []
    for header in headers:
        vtable, data, count, capacity = struct.unpack('<4I',header)
        getter = reader.u32(vtable+0x2C)
        if not 0 <= count <= capacity <= 1_000_000 or reader.read(getter,len(GET_ITEM)) != GET_ITEM:
            raise ValueError('Unexpected native PERSON registry')
        registries.append((data,count))
    rows = []
    uids = set()
    for event in events:
        if 'Registration' not in event:
            continue
        uid, index = event['UID'], event['PersonIndex']
        if uid in uids:
            raise ValueError(f'Duplicate observed registration UID {uid}')
        uids.add(uid)
        data, count = registries[0] if index < registries[0][1] else registries[1]
        row = dict(UID=uid, PersonIndex=index)
        rows.append(row)
        if not index < count:
            row['Missing'] = 'Index outside registry'
            continue
        person = reader.u32(data+index*4)
        if not person:
            row['Missing'] = 'Null PERSON'
            continue
        identity = reader.read(person-4,0x20)
        displacement,vtable = struct.unpack_from('<iI',identity)
        if (displacement != 0 or vtable != 0x015AB12C or
                struct.unpack_from('<2I',identity,0x18) != (uid,index)):
            row['Missing'] = 'PERSON pointer type, UID or index differs'
            continue
        player = person-0xEC
        block = reader.read(player,0xD0)
        if struct.unpack_from('<2I',block) != (0x015AB414,0x015AB66C):
            row['Missing'] = 'PLAYER type differs'
            continue
        ca,pa = struct.unpack_from('<2h',block,0x14)
        attrs = list(reader.read(struct.unpack_from('<I',block,0xCC)[0]+0x1C,80))
        original = event['Attributes']
        receipt = event['Registration']
        expected = receipt['AppliedProfileHash'] if receipt['TrialApplied'] else profile_hash(original)
        row.update(ClubUID=receipt['ClubUID'],TrialApplied=receipt['TrialApplied'],CA=ca,PA=pa,
            SameAbility=(ca,pa)==(event['CA'],event['PA']),
            SameProtected=attrs[:25]==original[:25] and attrs[50:52]==original[50:52],
            ExpectedHash=expected, ProfileHash=profile_hash(attrs), Attributes=attrs)
        row['MatchesReceipt'] = row['ProfileHash']==expected
    if (reader.u32(DATABASE+0x38)!=manager or reader.u32(manager+4)!=registry_addresses[1] or
            [reader.read(address,16) for address in registry_addresses]!=headers):
        raise ValueError('PERSON registry changed during read; pause FM and retry')
    return rows


def main():
    p=argparse.ArgumentParser()
    p.add_argument('--pid',type=int,required=True)
    p.add_argument('--build',type=Path,required=True)
    p.add_argument('--module',type=Path,help='Path of the loaded DLL when launched from a packaged copy')
    p.add_argument('--output',type=Path,required=True)
    p.add_argument('--profiles',action='store_true',help='Also verify registered ABI 4 player profiles by UID on a paused career')
    args=p.parse_args()
    if args.output.exists():
        raise ValueError('Use a new output directory')
    proof=json.loads((args.build/'RESULT.json').read_text(encoding='utf-8-sig'))
    if proof['Status']=='PASS_STANDALONE_NEWGEN_NATIVE_COMPONENT_NOT_GAME_INTEGRATED':
        dll_name, dll_hash = 'Fm08Newgen.dll', proof['NativeDllSHA256']
    elif proof['Status']=='PRIVATE_OBSERVER_DLL_BUILT_PREFLIGHT_PASS_NOT_DEPLOYED_NO_FM_RUNTIME':
        dll_name, dll_hash = 'Fm08UefaDraw.dll', proof['DllSha256']
    else:
        raise ValueError('Unexpected diagnostic build proof')
    module = args.module or args.build / dll_name
    r=PrivateReadOnly(args.pid,module,dll_hash)
    try:
        packed_date=r.u32(DATE)
        address=r.exports['fm08_newgen_factory_events']
        header=r.read(address,HEADER)
        _, size, _, footer = layout(header)
        raw=r.large(address,size)
        if raw[:HEADER]!=header or header!=r.read(address,HEADER) or (
                footer and raw[-footer:]!=r.read(address+size-footer,footer)):
            raise ValueError('Observer changed during capture; pause game and retry')
        decoded=decode(raw)
        profiles = None
        if args.profiles:
            if decoded['ABI'] != 4 or (packed_date >> 16) < 1901 or not decoded['Registration']['Retained']:
                raise ValueError('Wait for a paused ABI 4 career with registered players')
            profiles = read_profiles(r,decoded['Events'])
            if header!=r.read(address,HEADER) or raw[-footer:]!=r.read(address+size-footer,footer):
                raise ValueError('Observer changed while reading registered player profiles')
            decoded['ProfileReadback'] = dict(Paired=len(profiles),Missing=sum('Missing' in row for row in profiles),
                SameAbility=sum(row.get('SameAbility',False) for row in profiles),
                SameProtected=sum(row.get('SameProtected',False) for row in profiles),
                AppliedExact=sum(row.get('TrialApplied',False) and row.get('MatchesReceipt',False) for row in profiles),
                UnchangedExact=sum(not row.get('TrialApplied',False) and row.get('MatchesReceipt',False) for row in profiles))
        if r.u32(DATE) != packed_date:
            raise ValueError('Game date changed during capture; pause game and retry')
        decoded.update(PID=args.pid,ModuleSHA256=dll_hash,PackedGameDate=packed_date,
            UTC=datetime.now(timezone.utc).isoformat(),RemoteWrites=0,RemoteCalls=0)
    finally:
        r.close()
    args.output.mkdir(parents=True)
    (args.output/'observer.bin').write_bytes(raw)
    (args.output/'RESULT.json').write_text(json.dumps(decoded,indent=2)+'\n',encoding='utf-8')
    if profiles is not None:
        (args.output/'PROFILE_READBACK.json').write_text(json.dumps(profiles,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({k:v for k,v in decoded.items() if k!='Events'}))


if __name__=='__main__':
    main()
