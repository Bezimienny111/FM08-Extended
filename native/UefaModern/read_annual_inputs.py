"""Read-only FM08 annual-input evidence; no remote calls, injection or writes.

This captures observed structures, not a ready annual allocation. Incomplete
domestic seasons remain explicit; COMP completion callbacks are never invoked.
Output is a NEW evidence directory, preserving all earlier snapshots.
"""
import argparse
import ctypes as c
import hashlib
import json
import math
import struct
from datetime import datetime
from pathlib import Path

EXE_SHA = '157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
DATABASE = 0x01B1ECD0  # inline global DATABASE; +14/+68 are container POINTERS
DATE = 0x01B1EE14
GET_ITEM = bytes.fromhex('8b44240485c07c0e3b41087d098b49048b0481c20400')
GET_SHORT_ITEM = bytes.fromhex('668b4424046685c07c12663b41087d0c8b49040fbfc08b0481c20400')
GET_BYTE_ITEM = bytes.fromhex('8a44240484c07c113a41087d0c8b49040fbec08b0481c20400')
GET_COEFFICIENT_RING = bytes.fromhex('8a54240484d27c223a51087d1d0fbe410c0fbed203c283f8057c0383e8058b49040fbec08b0481c20400')
NATION_VTABLE = 0x015AA73C
COUNTRY_GROUP_VTABLE = 0x015F4AD4  # ARRAY<ACTUAL_COMP*,char>, NOT NATION
COMP_HISTORY_VTABLE = 0x0159579C


def native_senior_gate(team_type):
    # D47BD0 (league rows) and E26A30 (cup winner/runner-up) independently
    # require this DWORD to be zero. CLUB's first list position is insufficient.
    return team_type == 0


def latest_history(records, comp_uid, min_year, max_year):
    """Choose only within caller's explicit sporting-season window.

    Conflicting records for the latest year are an error, never an arbitrary
    list-order decision. An old/defunct cup does not acquire a current winner.
    """
    if not 1900 <= min_year <= max_year <= 2200:
        raise ValueError('Explicit valid history season window required')
    candidates = [r for r in records if r['CompetitionUid'] == comp_uid
                  and min_year <= r['Season'] <= max_year and r['WinnerTeamUid']]
    if not candidates:
        return None
    year = max(r['Season'] for r in candidates)
    latest = [r for r in candidates if r['Season'] == year]
    if len({(r['WinnerTeamUid'], r['RunnerUpTeamUid']) for r in latest}) != 1:
        raise ValueError('Conflicting latest competition history')
    return latest[0]


def native_class_bases(reader, vtable):
    """Bounded MSVC PE32 RTTI, inspected only inside the pinned image.

    COMP+0C is a secondary vptr, not its nation. A plain database COMP must
    never be decoded using the larger ACTUAL_COMP tail layout.
    """
    def image_read(address, size):
        if not 0x00400000 <= address < address + size <= 0x01C04000:
            raise ValueError('RTTI outside pinned FM08 image')
        return reader.read(address, size)

    def image_u32(address):
        return struct.unpack('<I', image_read(address, 4))[0]

    locator = image_u32(vtable - 4)
    if image_u32(locator) != 0:
        raise ValueError('Unsupported MSVC RTTI locator')
    hierarchy = image_u32(locator + 0x10)
    if image_u32(hierarchy) != 0:
        raise ValueError('Unsupported MSVC RTTI hierarchy')
    count, array = image_u32(hierarchy + 8), image_u32(hierarchy + 12)
    if not 1 <= count <= 64:
        raise ValueError('Invalid RTTI base count')
    names = []
    for index in range(count):
        descriptor = image_u32(array + index * 4)
        type_descriptor = image_u32(descriptor)
        raw = image_read(type_descriptor + 8, 160)
        if b'\0' not in raw:
            raise ValueError('Unterminated RTTI type name')
        names.append(raw.split(b'\0', 1)[0].decode('ascii'))
    return names


class Reader:
    def __init__(self, pid):
        self.k = c.WinDLL('kernel32', use_last_error=True)
        self.k.OpenProcess.argtypes = [c.c_ulong, c.c_int, c.c_ulong]
        self.k.OpenProcess.restype = c.c_void_p
        self.k.ReadProcessMemory.argtypes = [c.c_void_p, c.c_void_p, c.c_void_p, c.c_size_t, c.POINTER(c.c_size_t)]
        self.k.QueryFullProcessImageNameW.argtypes = [c.c_void_p, c.c_ulong, c.c_wchar_p, c.POINTER(c.c_ulong)]
        self.k.CloseHandle.argtypes = [c.c_void_p]
        self.handle = self.k.OpenProcess(0x1010, False, pid)
        if not self.handle:
            raise c.WinError(c.get_last_error())
        length = c.c_ulong(32768)
        path = c.create_unicode_buffer(length.value)
        if not self.k.QueryFullProcessImageNameW(self.handle, 0, path, c.byref(length)):
            raise c.WinError(c.get_last_error())
        self.path = Path(path.value)
        if hashlib.sha256(self.path.read_bytes()).hexdigest() != EXE_SHA:
            raise ValueError('Unverified FM08 executable')
        resolver = bytes.fromhex('8b44240483f8ff740c894424048b4914e92b')
        if self.read(0xC21500, len(resolver)) != resolver:
            raise ValueError('Unexpected COMP resolver; no snapshot taken')

    def read(self, address, size):
        if address < 0x10000 or size < 1 or size > 4_000_000:
            raise ValueError('Unbounded or invalid memory read')
        raw, count = c.create_string_buffer(size), c.c_size_t()
        if not self.k.ReadProcessMemory(self.handle, address, raw, size, c.byref(count)) or count.value != size:
            raise c.WinError(c.get_last_error())
        return raw.raw

    def u32(self, address):
        return struct.unpack('<I', self.read(address, 4))[0]

    def pointer_list(self, address, bound, short_count=False, byte_count=False):
        head = self.read(address, 16)
        vt, data = struct.unpack_from('<II', head)
        unit = '<b' if byte_count else '<h' if short_count else '<i'
        count = struct.unpack_from(unit, head, 8)[0]
        # This manager's fixed BYTE-count list has no verified capacity at+C;
        # D9BED0 and its checked getter both use the byte count at+8 only.
        capacity = count if byte_count else struct.unpack_from(unit, head, 12)[0]
        if not 0 <= count <= capacity <= bound:
            raise ValueError(f'Invalid pointer list at {address:08x}')
        getter = self.u32(vt + 0x2C)
        signature = GET_BYTE_ITEM if byte_count else GET_SHORT_ITEM if short_count else GET_ITEM
        if self.read(getter, len(signature)) != signature:
            raise ValueError(f'Unsupported pointer-list getter {getter:08x}')
        items = list(struct.unpack(f'<{count}I', self.read(data, count * 4))) if count else []
        if any(p < 0x10000 for p in items) or len(set(items)) != count:
            raise ValueError('Null or duplicate canonical container entry')
        return items, {'Address': address, 'Vtable': vt, 'Data': data, 'Count': count,
                       'Capacity': None if byte_count else capacity}

    def container(self, offset, bound):
        container = self.u32(DATABASE + offset)
        items, head = self.pointer_list(self.u32(container + 4), bound)
        return items, {'Container': container, **head}

    def close(self):
        self.k.CloseHandle(self.handle)


def read_seeding(reader):
    # E1B440 may leave its global cache null until the first caller. Resolve
    # the already-existing object as D9BED0 does; never call either function.
    wrappers, header = reader.pointer_list(0x01B1FAB0 + 0x0C, 127, byte_count=True)
    candidates = []
    for wrapper in wrappers:
        if reader.read(wrapper + 0x2D, 1)[0] == 5:
            states = reader.u32(wrapper + 0x28)
            if states:
                seed = reader.u32(states + 0x60)
                if seed and reader.u32(seed) == 0x0160E5E4:
                    candidates.append(seed)
    if len(candidates) != 1:
        raise ValueError('No unique existing EUR_SEEDING; never initialize one during observation')
    seed = candidates[0]
    if reader.u32(seed + 0x54) != 0x0160E568:
        raise ValueError('Unexpected EURO_NATION list type')
    rows, row_header = reader.pointer_list(seed + 0x54, 64, True)
    ranking = []
    for index, row in enumerate(rows):
        raw = reader.read(row, 0x2C)
        nation = struct.unpack_from('<I', raw)[0]
        uid = reader.u32(nation + 0x14)
        coefficient, previous = struct.unpack_from('<f', raw, 0x10)[0], struct.unpack_from('<f', raw, 0x1C)[0]
        # E20E20 sums NATION+1BC's first five FLOATs into row+10. This differs
        # from FM07's +190; retain the actual history and raw score inputs.
        history = reader.read(nation + 0x1BC, 16)
        data = struct.unpack_from('<I', history, 4)[0]
        count = history[8]
        float_getter = bytes.fromhex('8a4424043a4108730c8b49040fb6c0d90481c20400')
        history_vt = struct.unpack_from('<I', history)[0]
        if history_vt != 0x015A9FB4 or reader.read(reader.u32(history_vt + 0x2C), len(float_getter)) != float_getter:
            raise ValueError('Unsupported NATION float-history getter')
        # ARRAY<float,BYTE> has count at+8 and no capacity at+C; the following
        # NATION field +1C8 is a FLOAT floor, not an array capacity.
        if not 0 <= count <= 32:
            raise ValueError('Invalid NATION coefficient history bounds')
        values = list(struct.unpack(f'<{count}f', reader.read(data, count * 4))) if count else []
        if uid <= 0 or not all(math.isfinite(x) and x >= 0 for x in [coefficient, previous, *values]):
            raise ValueError('Invalid association identity or coefficient')
        ranking.append({'Rank': index + 1, 'NationUid': uid, 'NationPointer': nation, 'RowPointer': row,
                        'Coefficient': coefficient, 'PreviousRowCoefficient': previous, 'RowBytes': raw.hex(),
                        'HistoryVtable': history_vt, 'History': values,
                        'CurrentPointsHalfUnits': struct.unpack_from('<h', raw, 0x14)[0],
                        'CurrentClubCount': raw[0x16]})
    if len({r['NationUid'] for r in ranking}) != len(ranking):
        raise ValueError('Duplicate association ranking row')
    if any(a['Coefficient'] < b['Coefficient'] for a, b in zip(ranking, ranking[1:])):
        raise ValueError('Association table is not in frozen coefficient order')
    if row_header != reader.pointer_list(seed + 0x54, 64, True)[1]:
        raise ValueError('Association list changed during snapshot')
    return {'Address': seed, 'CachePointer': reader.u32(0x01B202E0), 'HeaderBytes': reader.read(seed, 0xA0).hex(),
            'RowsHeader': row_header, 'ManagerHeader': header, 'Ranking': ranking,
            'CurrentPointsMeaning': 'STATIC_E20E20_divides_half_units_by_2_times_club_count; modern_scoring_not_yet_connected'}


def read_club_coefficient(reader, club):
    # STATIC C600B0: existing CLUB+1B4 only; never call its creating getter.
    # RUNTIME verified C69760 is a FIVE-slot ring, not the ordinary pointer
    # array getter. Logical index adds signed head cursor then wraps by5.
    block = reader.u32(club + 0x1B4)
    if not block:
        return {'Status': 'MISSING_EXISTING_BLOCK_NO_CREATION'}
    raw = reader.read(block, 0x1C)
    vt, data = struct.unpack_from('<II', raw, 4)
    count, cursor = struct.unpack_from('<b', raw, 12)[0], struct.unpack_from('<b', raw, 16)[0]
    if vt != 0x01599454 or not 0 <= count <= 5 or not 0 <= cursor < 5:
        raise ValueError('Unsupported coefficient history ring header')
    getter = reader.u32(vt + 0x2C)
    if getter != 0x00C69760 or reader.read(getter, len(GET_COEFFICIENT_RING)) != GET_COEFFICIENT_RING:
        raise ValueError('Unsupported coefficient ring getter')
    values = []
    for i in range(count):
        item = reader.u32(data + ((cursor + i) % 5) * 4)
        if item < 0x10000:
            raise ValueError('Invalid coefficient entry pointer')
        values.append(struct.unpack('<i', reader.read(item, 4))[0])
    points = struct.unpack_from('<f', raw)[0]
    milli = struct.unpack_from('<i', raw, 0x14)[0]
    if not math.isfinite(points) or points < 0 or milli < 0 or any(v < 0 for v in values):
        raise ValueError('Invalid coefficient source values')
    if raw != reader.read(block, 0x1C) or block != reader.u32(club + 0x1B4):
        raise ValueError('Coefficient source changed during snapshot')
    return {'Status': 'EXISTING_NATIVE_SOURCE_READ', 'Block': block, 'Raw': raw.hex(),
            'Getter': getter, 'HistoryVtable': vt, 'HistoryCount': count, 'HistoryHead': cursor,
            'SeasonEntriesOldestFirstMilli': values, 'RecentSeasonMilli': list(reversed(values))[:8],
            'NativeCoefficientPoints': points, 'NativeCoefficientMilli': milli,
            'MuScoreTenths': int(c.c_float(points * 10.0).value),
            'ScaledFloatTruncated': int(points * 1000.0),
            'ScaledMatchesStored': int(points * 1000.0) == milli}


def read_club_first_teams(reader, teams, comp_uids):
    clubs = []
    for team in teams:
        # C7C7F0 distinguishes club-backed TEAM from a national TEAM at+40.
        if reader.read(team + 0x40, 1)[0] != 0:
            continue
        club = reader.u32(team + 0x38)
        if not club:
            continue
        vt = reader.u32(club)
        association_getter = reader.u32(vt + 0x6C)
        if reader.read(association_getter, 7) != bytes.fromhex('8b81dc000000c3'):
            raise ValueError('Unsupported CLUB competition-association getter')
        members, header = reader.pointer_list(club + 0x64, 127, byte_count=True)
        if not members or members[0] != team:
            continue  # CLUB's first TEAM; separate B-club eligibility still needs filtering
        uid, club_uid = reader.u32(team + 0x14), reader.u32(club + 0x14)
        nation = reader.u32(club + 0xDC)
        nation_uid = reader.u32(nation + 0x14) if nation else None
        # C5E980's explicit Vaduz-style special case returns Liechtenstein.
        if club_uid == 0x5747C2:
            nation_uid = 778
        division = reader.u32(team + 0x54)
        team_type = reader.u32(team + 0x3C)
        clubs.append({'TeamUid': uid, 'ClubUid': club_uid, 'TeamPointer': team, 'ClubPointer': club,
                      'ClubFirstTeamList': header, 'AssociationNationUid': nation_uid,
                      'DivisionUid': comp_uids.get(division), 'DivisionPointer': division,
                      # C61060 returns this first TEAM short, otherwise1500.
                      # Earlier retained snapshots labelled it unbound; that
                      # caution is superseded by the pinned getter evidence.
                      'Reputation': struct.unpack('<H', reader.read(team + 0x70, 2))[0],
                      'ReputationSource': 'STATIC_C61060_CLUB_first_TEAM_plus70',
                      'TeamType': team_type,
                      'SeniorEligible': native_senior_gate(team_type),
                      'SeniorEligibilitySource': 'STATIC_D47BD0_E26A30_TEAM_DWORD_plus3C_equals0',
                      'SeniorEligibilityStatus': 'NATIVE_SENIOR_TYPE_ZERO' if native_senior_gate(team_type)
                                                 else 'EXCLUDED_NATIVE_NONZERO_TEAM_TYPE',
                      'Coefficient': read_club_coefficient(reader, club)})
    if len({x['TeamUid'] for x in clubs}) != len(clubs):
        raise ValueError('Duplicate club first-team candidate')
    return clubs


def read_retained_results(reader, comp_uids, team_uids):
    # C1AEE0 / D36AD0: DATABASE+8C is DATABASE_TABLE<COMP_HISTORY>.
    # DB88A0 assigns the latest year from this table to COMP+2C. The table,
    # rather than COMP+E4 alone, remains useful after a new season starts.
    records, header = reader.container(0x8C, 1_000_000)
    team_by_pointer = {pointer: uid for uid, pointer in team_uids.items()}
    results = []
    for record in records:
        raw = reader.read(record, 0x3C)
        if struct.unpack_from('<I', raw)[0] != COMP_HISTORY_VTABLE:
            raise ValueError('Unsupported COMP_HISTORY record type')
        comp = struct.unpack_from('<I', raw, 0x1C)[0]
        if not comp:
            continue  # Native history fixup also treats null-comp rows as orphaned.
        if comp not in comp_uids:
            raise ValueError('Noncanonical COMP_HISTORY competition')
        year = struct.unpack_from('<h', raw, 0x20)[0]
        winner, runner = struct.unpack_from('<II', raw, 0x24)
        if not 1900 <= year <= 2200:
            continue  # Preserve no invented season for historical sentinel rows.
        if any(pointer and pointer not in team_by_pointer for pointer in [winner, runner]):
            raise ValueError('Noncanonical COMP_HISTORY team')
        results.append({'RecordPointer': record, 'CompetitionPointer': comp,
                        'CompetitionUid': comp_uids[comp], 'Season': year,
                        'WinnerTeamUid': team_by_pointer.get(winner),
                        'RunnerUpTeamUid': team_by_pointer.get(runner), 'RawBytes': raw.hex(),
                        'Source': 'NATIVE_COMP_HISTORY_DATABASE_plus8C'})
    if header != reader.container(0x8C, 1_000_000)[1]:
        raise ValueError('Competition history changed during snapshot')
    return {'Header': header, 'Records': results,
            'SelectionPolicy': 'Caller must supply explicit min/max sporting-season window; latest_history refuses conflicts',
            'FullLeagueTables': 'NOT_STORED_HERE; retain complete qualification rows before native rollover'}


def read_domestic_roles(reader, ranking, competitions):
    by_pointer = {row['Address']: row for row in competitions}
    roles = []
    for association in ranking:
        nation = association['NationPointer']
        if reader.u32(nation) != NATION_VTABLE or reader.u32(NATION_VTABLE + 0x78) != 0x00CA5890:
            raise ValueError('Unsupported NATION type/group getter')
        # CA5890 can fall back to a continent when this pointer is NULL.
        # Resolve only an existing country-owned group; never call it.
        group = reader.u32(nation + 0x1CC)
        result = {'NationUid': association['NationUid'], 'NationPointer': nation, 'GroupPointer': group,
                  'Source': 'STATIC_D69200_NATION_plus1CC_D64D50_KIND_0_2_3',
                  'RoleMappingProven': False, 'UsesCurrentSportingResults': False}
        if not group:
            roles.append({**result, 'Status': 'NO_EXISTING_COUNTRY_GROUP_ROLES_UNAVAILABLE'})
            continue
        if reader.u32(group) != COUNTRY_GROUP_VTABLE or reader.u32(group + 0x0C) != nation:
            raise ValueError('Country-group type/ownership mismatch')
        items, header = reader.pointer_list(group, 127, byte_count=True)
        if any(item not in by_pointer or '.?AVACTUAL_COMP@@' not in by_pointer[item]['ClassBases'] for item in items):
            raise ValueError('Country-group contains noncanonical/non-actual COMP')
        result.update({'ActiveFlag': reader.read(group + 0x14, 1)[0],
                       'Season': struct.unpack('<H', reader.read(group + 0x3C, 2))[0], 'Header': header})
        for label, kind in [('League', 0), ('MainCup', 2), ('LeagueCup', 3)]:
            # D64D50 returns the FIRST matching COMP in this exact list.
            matches = [by_pointer[item] for item in items if by_pointer[item]['Kind'] == kind]
            if any(row['NationPointer'] != nation for row in matches):
                raise ValueError('Domestic-role competition belongs to another nation')
            result[label + 'Uid'] = matches[0]['Uid'] if matches else None
            result[label + 'CandidatesInNativeOrder'] = [row['Uid'] for row in matches]
        if header != reader.pointer_list(group, 127, byte_count=True)[1]:
            raise ValueError('Country-group changed during snapshot')
        result['Status'] = 'EXISTING_ACTIVE_COUNTRY_GROUP' if result['ActiveFlag'] else 'INACTIVE_COUNTRY_GROUP'
        # D64D50 does not gate its list scan on group+14. A populated inactive
        # group can prove role UIDs without proving any current table/result.
        # Inactive empty lists, observed in all29 such groups on31Dec2008,
        # prove no mapping; null roles here do not prove that a cup is absent.
        result['RoleMappingProven'] = any(result[label + 'Uid'] is not None
                                          for label in ['League', 'MainCup', 'LeagueCup'])
        result['RoleMappingStatus'] = ('NATIVE_EXISTING_ROLE_LIST' if result['RoleMappingProven']
                                       else 'UNAVAILABLE_EMPTY_OR_NO_DOMESTIC_ROLE_LIST')
        roles.append(result)
    return roles


def capture(reader, pid):
    date = reader.u32(DATE)
    comps, comp_head = reader.container(0x14, 10000)
    teams, team_head = reader.container(0x68, 100000)
    team_uids = {}
    for team in teams:
        uid = reader.u32(team + 0x14)
        if uid <= 0 or uid in team_uids:
            raise ValueError('Duplicate canonical TEAM UID')
        team_uids[uid] = team
    observed, complete, class_cache = [], [], {}
    for comp in comps:
        raw = reader.read(comp, 0x70)
        vt = struct.unpack_from('<I', raw)[0]
        if vt not in class_cache:
            class_cache[vt] = native_class_bases(reader, vt)
        bases = class_cache[vt]
        if '.?AVCOMP@@' not in bases:
            raise ValueError('COMP database contains a different native class')
        uid, nation = struct.unpack_from('<i', raw, 0x14)[0], struct.unpack_from('<I', raw, 0x64)[0]
        info = {'Uid': uid, 'Address': comp, 'Vtable': vt, 'ClassBases': bases,
                'SecondaryVptr0C': struct.unpack_from('<I', raw, 0x0C)[0],
                'NationPointer': nation, 'LatestHistoryPointer': struct.unpack_from('<I', raw, 0x2C)[0]}
        observed.append(info)
        if '.?AVACTUAL_COMP@@' not in bases:
            info['RuntimeStatus'] = 'PLAIN_DATABASE_COMP_NO_ACTUAL_TAIL_READ'
            continue
        raw = reader.read(comp, 0x140)
        season = struct.unpack_from('<H', raw, 0xD8)[0]
        info.update({'RuntimeStatus': 'RTTI_ACTUAL_COMP', 'Season': season,
                     'Kind': raw[0xE9], 'CompletedFlag': raw[0xE4],
                     'StatsPointer': struct.unpack_from('<I', raw, 0xE0)[0]})
        # D7FFC0 is the known read-only COMP_STATS getter, not D70770.
        if info['Kind'] != 0 or info['CompletedFlag'] != 1 or not 1900 <= season <= 2200:
            continue
        if reader.u32(vt + 0x308) != 0xD7FFC0:
            info['TableStatus'] = 'UNSUPPORTED_STATS_GETTER'
            continue
        stats = info['StatsPointer']
        if not stats:
            info['TableStatus'] = 'NO_STATS'
            continue
        if reader.u32(stats) != 0x015F040C or reader.u32(stats + 8) != comp:
            raise ValueError('COMP_STATS ownership/vtable mismatch')
        if reader.u32(stats + 0x2C) != 0x015F0310:
            raise ValueError('COMP_STATS row-list type mismatch')
        rows, header = reader.pointer_list(stats + 0x2C, 128, True)
        results = []
        for row in rows:
            team = reader.u32(row)
            team_uid = reader.u32(team + 0x14)
            key = struct.unpack('<b', reader.read(row + 0x1A, 1))[0]
            if team_uids.get(team_uid) != team or not 0 <= key <= len(rows):
                raise ValueError('Invalid qualification row or noncanonical TEAM')
            results.append({'TeamUid': team_uid, 'QualificationKey': key, 'RowPointer': row})
        if len({r['TeamUid'] for r in results}) != len(results):
            raise ValueError('Duplicate completed-table club')
        info['TableStatus'] = 'READ_ONLY_COMPLETE'
        complete.append({**info, 'Rows': sorted(results, key=lambda r: (r['QualificationKey'], r['TeamUid'])),
                         'RowsHeader': header})
    seeding = read_seeding(reader)
    comp_uids = {row['Address']: row['Uid'] for row in observed}
    if len(set(comp_uids.values())) != len(comp_uids):
        raise ValueError('Duplicate canonical COMP UID')
    first_teams = read_club_first_teams(reader, teams, comp_uids)
    retained = read_retained_results(reader, comp_uids, team_uids)
    domestic_roles = read_domestic_roles(reader, seeding['Ranking'], observed)
    if date != reader.u32(DATE) or comp_head != reader.container(0x14, 10000)[1] or team_head != reader.container(0x68, 100000)[1]:
        raise ValueError('World/date changed during snapshot; no stable evidence')
    return {'Status': 'READ_ONLY_RUNTIME_SNAPSHOT_NOT_ALLOCATION', 'Pid': pid,
            'Executable': str(reader.path), 'ExecutableSha256': EXE_SHA, 'PackedDate': date,
            'Year': date >> 16, 'Day': date & 0xFFFF, 'CompContainer': comp_head, 'TeamContainer': team_head,
            'Seeding': seeding, 'Competitions': observed, 'ClubFirstTeams': first_teams,
            'ClubFirstTeamsEligibility': 'CLUB first TEAM plus independent native TEAM DWORD+3C==0 gate; no name-based inference; eligibility is a source rule, not certification of imported team-type data',
            'CompletedDomesticTables': complete, 'DomesticRoles': domestic_roles,
            'RetainedCompetitionResults': retained, 'RemoteWrites': False, 'RemoteCalls': False}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--pid', type=int, required=True)
    parser.add_argument('--output-root', type=Path, required=True)
    args = parser.parse_args()
    reader = Reader(args.pid)
    try:
        result = capture(reader, args.pid)
    finally:
        reader.close()
    folder = args.output_root / ('annual-input-read-' + datetime.now().strftime('%Y%m%d-%H%M%S%f'))
    folder.mkdir(parents=True, exist_ok=False)
    (folder / 'SNAPSHOT.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
    (folder / 'READER_SHA256.txt').write_text(hashlib.sha256(Path(__file__).read_bytes()).hexdigest(), encoding='ascii')
    print(json.dumps({'Evidence': str(folder), 'Date': [result['Year'], result['Day']],
                      'Competitions': len(result['Competitions']), 'Teams': result['TeamContainer']['Count'],
                      'CompletedTables': len(result['CompletedDomesticTables']),
                      'ClubFirstTeams': len(result['ClubFirstTeams']),
                      'RankedAssociations': len(result['Seeding']['Ranking'])}))


if __name__ == '__main__':
    main()
