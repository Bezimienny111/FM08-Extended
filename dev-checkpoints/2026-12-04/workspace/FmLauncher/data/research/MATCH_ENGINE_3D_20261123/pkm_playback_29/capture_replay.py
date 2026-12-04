"""Read precomputed coordinates from the active FM08 replay, using only RPM."""

import argparse
from collections import Counter
import ctypes
from ctypes import wintypes
import hashlib
import json
import math
from pathlib import Path
import struct
import time


EXE_SHA = '157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
SCREEN_MANAGER = 0x01BC1CB0
SCREEN_CLIENT_ID = 0x01BC1C34
SCREEN_ARRAYS = {0x01672024, 0x01672074, 0x016720B0, 0x016721A4}
MATCH_CLASSES = {0x0150F7C8, 0x015869B8}
TEAM_CLASSES = {0x01510610, 0x0158F0A8}
PLAYER_CLASSES = {0x01510484, 0x0158EF34}
SLOT_BASE = 0x3B0
SLOT_SIZE = 0x58
MAX_SLOTS = 100
MATCH_EVENT_ARRAY = 0x01511E9C
CONTACT_EVENT_IDS = {11, 12, 49, 51, 59, 60, 62, 500, 65, 70, 82, 93, 98, 109, 162, 163, 164, 165, 166, 167, 282, 284,
                     *range(377, 403), 406, 463, 464, 465, 466, 488, 489, 490, 491, 562, 573,
                     574, 579, 585, 679, 713, 714}
INCIDENT_EVENT_IDS = {22, 23, 27, 28, *range(53, 59), *range(168, 186), 191, 192, 194, 429,
                      433, 434, 435, 438, 589, 674, 711, 712, 742, 743}
PITCH_ICON_LIST = 0x01674DC0


class Unavailable(Exception):
    pass


def u32(data, offset=0):
    return struct.unpack_from('<I', data, offset)[0]


def slot_coordinates(data, slot):
    value = struct.unpack_from('<ddd', data, slot * SLOT_SIZE + 8)
    if not all(math.isfinite(d) and -4096.0 <= d <= 4096.0 for d in value):
        raise Unavailable('Invalid display coordinates')
    return value


def decode_slots(data, ball_slot, start, player_count):
    if len(data) % SLOT_SIZE or not 0 <= ball_slot < len(data) // SLOT_SIZE:
        raise Unavailable('Ball slot outside display array')
    if not 0 <= start < start + player_count <= len(data) // SLOT_SIZE:
        raise Unavailable('Player slots outside display array')
    if start <= ball_slot < start + player_count:
        raise Unavailable('Ball shares a player slot')

    players = []
    for slot in range(start, start + player_count):
        offset = slot * SLOT_SIZE + 8
        actor = u32(data, offset + 0x34)
        if actor:
            players.append((slot, actor, slot_coordinates(data, slot), struct.unpack_from('<H', data, offset + 0x30)[0]))
    if len(players) != player_count or len({p[1] for p in players}) != player_count:
        raise Unavailable('Blank or duplicate player slots')
    return slot_coordinates(data, ball_slot), players


def compare_draw_position(previous, current, drawn):
    delta = tuple(b - a for a, b in zip(previous, current))
    axis = max(range(3), key=lambda i: abs(delta[i]))
    if abs(delta[axis]) <= 1e-8:
        same = all(abs(a - b) <= 1e-7 for a, b in zip(current, drawn))
        return ('stationary' if same else 'differs'), None
    fraction = (drawn[axis] - previous[axis]) / delta[axis]
    expected = tuple(a + fraction * diff for a, diff in zip(previous, delta))
    on_line = all(abs(a - b) <= 1e-7 for a, b in zip(expected, drawn))
    if not on_line:
        return 'differs', None
    if -1e-7 <= fraction <= 1 + 1e-7:
        return 'on_segment', fraction
    return 'on_line_outside_segment', fraction


class ReplayMemory:
    def __init__(self, pid):
        self.pid = pid
        handle = wintypes.HANDLE
        pointer = ctypes.c_void_p
        size = ctypes.c_size_t
        self.kernel = ctypes.WinDLL('kernel32', use_last_error=True)
        self.kernel.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
        self.kernel.OpenProcess.restype = handle
        self.kernel.CloseHandle.argtypes = [handle]
        self.kernel.CloseHandle.restype = wintypes.BOOL
        self.kernel.QueryFullProcessImageNameW.argtypes = [
            handle, wintypes.DWORD, wintypes.LPWSTR, ctypes.POINTER(wintypes.DWORD)]
        self.kernel.QueryFullProcessImageNameW.restype = wintypes.BOOL
        self.kernel.GetProcessTimes.argtypes = [handle] + [ctypes.POINTER(wintypes.FILETIME)] * 4
        self.kernel.GetProcessTimes.restype = wintypes.BOOL
        self.kernel.ReadProcessMemory.argtypes = [handle, pointer, pointer, size, ctypes.POINTER(size)]
        self.kernel.ReadProcessMemory.restype = wintypes.BOOL
        self.handle = None
        self.name_match = None
        self.player_names = {}
        self.incident_scan = None
        self.incident_history = {}
        self.live_frame_cache = None
        self.live_cache_until = 0
        self.commentary_text_binding = None

    def __enter__(self):
        self.handle = self.kernel.OpenProcess(0x410, False, self.pid)
        if not self.handle:
            raise ctypes.WinError(ctypes.get_last_error())
        try:
            path_buffer = ctypes.create_unicode_buffer(32768)
            size = wintypes.DWORD(len(path_buffer))
            if not self.kernel.QueryFullProcessImageNameW(self.handle, 0, path_buffer, ctypes.byref(size)):
                raise ctypes.WinError(ctypes.get_last_error())
            image_path = Path(path_buffer.value)
            image = image_path.read_bytes()
            if image_path.name.lower() != 'fm.exe' or hashlib.sha256(image).hexdigest() != EXE_SHA:
                raise Unavailable('Unsupported fm.exe')
            if self.read(0x400000, 64) != image[:64]:
                raise Unavailable('The process image does not match the supported mapping')
            times = [wintypes.FILETIME() for _ in range(4)]
            if not self.kernel.GetProcessTimes(self.handle, *(ctypes.byref(value) for value in times)):
                raise ctypes.WinError(ctypes.get_last_error())
            self.creation = (times[0].dwHighDateTime << 32) | times[0].dwLowDateTime
        except BaseException:
            self.kernel.CloseHandle(self.handle)
            self.handle = None
            raise
        return self

    def __exit__(self, *exception):
        self.kernel.CloseHandle(self.handle)

    def read(self, addr, length):
        if not (0x10000 <= addr and 0 < length <= MAX_SLOTS * SLOT_SIZE and addr + length <= 1 << 32):
            raise Unavailable('Out-of-bounds read')
        data = ctypes.create_string_buffer(length)
        received = ctypes.c_size_t()
        if not self.kernel.ReadProcessMemory(self.handle, addr, data, length, ctypes.byref(received)):
            raise Unavailable(f'ReadProcessMemory failed at 0x{addr:08x}')
        if received.value != length:
            raise Unavailable('Short process read')
        return data.raw

    def ptr(self, addr):
        return u32(self.read(addr, 4))

    def root(self):
        if self.read(0x0191136A, 1)[0] or self.ptr(SCREEN_MANAGER) != 0x01671FE8:
            raise Unavailable('Local screen manager unavailable')
        client_id = self.ptr(SCREEN_CLIENT_ID)
        array = self.ptr(SCREEN_MANAGER + 8)
        vtable, entries, count = struct.unpack('<III', self.read(array, 12))
        if not client_id or vtable not in SCREEN_ARRAYS or not 1 <= count <= 16:
            raise Unavailable('Active screen client unavailable')
        clients = struct.unpack(f'<{count}I', self.read(entries, count * 4))
        active = [client for client in clients if self.ptr(client + 0x40) == client_id]
        if len(active) != 1 or self.ptr(active[0]) != 0x012843A4:
            raise Unavailable('Active screen client unsupported')
        screen = self.ptr(active[0] + 0x44)
        if self.ptr(screen) != 0x0151860C:
            raise Unavailable('The active screen is not the match screen')
        controller = self.ptr(screen + 0x2A0)
        if self.ptr(controller) != 0x01512134 or self.ptr(controller + 0x2700) != screen:
            raise Unavailable('Match controller is not owned by the active screen')
        return screen, controller

    def snapshot(self, *, compare_draw=True, reuse_unchanged=False):
        screen, controller = self.root()
        match = self.ptr(controller + 0x3C)
        pitch_view = self.ptr(controller + 0x3A0)
        if self.ptr(match) not in MATCH_CLASSES or not pitch_view:
            raise Unavailable('Active match or pitch view unavailable')
        if match != self.name_match:
            self.name_match = match
            self.player_names.clear()

        header, clock, slot_header, slots = self.read_frame_data(controller, match)
        if header[0] != 1 or u32(clock, 0x34) == 0:
            raise Unavailable('Match step is not published')
        cache_key = (screen, controller, match, pitch_view, header, clock, slot_header, slots,
                     self.read(controller + 0x2616, 2)) if reuse_unchanged and not compare_draw else None
        if (cache_key is not None and self.live_frame_cache is not None
                and self.live_frame_cache[0] == cache_key and time.monotonic() < self.live_cache_until):
            return self.live_frame_cache[1]
        total, start, player_count, official_start, official_count, ball_slot = struct.unpack('<6h', slot_header)
        ball, players = decode_slots(slots, ball_slot, start, player_count)
        if total != len(slots) // SLOT_SIZE:
            raise Unavailable('Mismatched display array')
        referee_actor = self.ptr(match + 0x5F2C4)
        referee = None
        if (official_count > 0 and start + player_count <= official_start < total
                and u32(slots, official_start * SLOT_SIZE + 0x44) == referee_actor
                and referee_actor and self.ptr(referee_actor) == 0x0151051C):
            referee = {'xyz': slot_coordinates(slots, official_start),
                       'facing_raw': struct.unpack_from('<H', slots, official_start * SLOT_SIZE + 0x38)[0] % 360}
        actor_side = {}
        teams = []
        team_names = []
        score = []
        shootout = []
        for side in range(2):
            team = u32(clock, 0x0C + side * 4)
            if self.ptr(team) not in TEAM_CLASSES:
                raise Unavailable('Unexpected match team class')
            teams.append(team)
            team_names.append(self.match_team_name(team))
            score.append(self.read(team + 0x5A0, 1)[0])
            shootout.append(self.read(team + 0x5A5, 1)[0])
            count = self.read(team + 0x644, 1)[0]
            if not 1 <= count <= 64:
                raise Unavailable('Unexpected match squad count')
            for actor in struct.unpack(f'<{count}I', self.read(team + 0x53C, count * 4)):
                if actor:
                    if actor in actor_side:
                        raise Unavailable('Ambiguous player side')
                    actor_side[actor] = side

        people = []
        pose_guards = []
        for slot, actor, xyz, facing in players:
            if actor not in actor_side:
                raise Unavailable('Display player is missing from the match squads')
            if self.ptr(actor) not in PLAYER_CLASSES:
                raise Unavailable('Unexpected match player class')
            registration = self.read(actor + 4, 12)
            slot_id, _, roster_key = struct.unpack('<IIi', registration)
            if slot_id != struct.unpack_from('<H', slots, slot * SLOT_SIZE)[0]:
                raise Unavailable('Display icon identity changed')
            active_hint = self.read(actor + 0xF68, 1)[0]
            pose_fields = self.read(actor + 0xBB4, 0x54)
            pose_guards.append((actor, pose_fields))
            lineup_state = pose_fields[0]
            goalkeeper = lineup_state == 1 and bool(self.read(actor + 0xA62, 1)[0] & 1)
            person = {'slot': slot, 'actor': actor, 'side': actor_side[actor],
                      'roster_key_raw': roster_key, 'xyz': xyz, 'facing_raw': facing,
                      'active_hint_raw': active_hint, 'lineup_state_raw': lineup_state,
                      'on_pitch': lineup_state == 1, 'goalkeeper': goalkeeper,
                      'hands_state_raw': pose_fields[7],
                      'planned_action_raw': struct.unpack_from('<i', pose_fields, 0x28)[0],
                      'action_raw': struct.unpack_from('<i', pose_fields, 0x50)[0]}
            key = actor, roster_key
            name, number = self.match_player_identity(actor, key)
            if name:
                person['name'] = name
            if 1 <= number <= 99:
                person['shirt_number'] = number
            stats = self.match_player_stats(actor, person['on_pitch'])
            if stats is not None:
                person['stats'] = stats
            people.append(person)

        pitch = u32(clock, 0)
        if self.ptr(pitch) != 0x015105C0:
            raise Unavailable('Unexpected pitch class')
        length, width = struct.unpack('<II', self.read(pitch + 0x10, 8))
        if not 1000 <= length <= 1300 or not 650 <= width <= 1000:
            raise Unavailable('Unexpected pitch dimensions')
        active_tick, absolute_tick = struct.unpack_from('<II', clock, 0x30)
        sample_tick = max(0, absolute_tick - 1)
        commentary = self.commentary_at(controller, sample_tick, teams)
        contacts = self.recent_contacts_at(controller, sample_tick, teams)
        goals = self.match_goals(teams, score)
        club_uids = self.match_club_uids(teams)
        colour_rows = [self.read(team + 0x5B8, 4) for team in teams]
        team_colours = [[row[2] / 255, row[1] / 255, row[0] / 255] for row in colour_rows] if all(row[3] == 255 for row in colour_rows) else None
        ball_owner = self.ptr(match + 0x804)
        if ball_owner and ball_owner not in actor_side:
            raise Unavailable('Unknown ball owner')
        active_ball = self.ptr(match + 0x5F2B4)
        if self.ptr(active_ball) != 0x0158F100:
            raise Unavailable('Unexpected active ball class')
        active_ball_range = self.read(active_ball + 8, 8)
        draw_reference = self.draw_reference(pitch_view, slots, ball_slot, people) if compare_draw else []
        if (self.ptr(controller + 0x3C) != match or self.root() != (screen, controller)
                or self.read_frame_data(controller, match) != (header, clock, slot_header, slots)
                or self.ptr(controller + 0x3A0) != pitch_view
                or self.ptr(match + 0x5F2C4) != referee_actor
                or self.commentary_at(controller, sample_tick, teams) != commentary
                or self.ptr(match + 0x804) != ball_owner
                or self.ptr(match + 0x5F2B4) != active_ball
                or self.read(active_ball + 8, 8) != active_ball_range
                or [self.read(team + 0x5B8, 4) for team in teams] != colour_rows
                or any(self.read(actor + 0xBB4, 0x54) != data for actor, data in pose_guards)
                or [self.match_team_name(team) for team in teams] != team_names
                or any(self.read(actor['actor'] + 0xBB4, 1)[0] != actor['lineup_state_raw']
                       or (actor['on_pitch'] and bool(self.read(actor['actor'] + 0xA62, 1)[0] & 1) != actor['goalkeeper'])
                       for actor in people)
                or [self.read(team + 0x5A0, 1)[0] for team in teams] != score
                or [self.read(team + 0x5A5, 1)[0] for team in teams] != shootout):
            raise Unavailable('Frame changed during read')
        incidents = self.match_incidents(controller, match, sample_tick, teams, contacts)
        displayed_actors = {player['actor'] for player in people}
        for event in ([commentary] if commentary else []) + contacts + incidents:
            for key in ('actor', 'secondary_actor'):
                actor = event.get(key)
                if event['id'] in INCIDENT_EVENT_IDS and actor:
                    try:
                        name, _ = self.match_player_identity(actor)
                        if name:
                            field = 'actor_name' if key == 'actor' else 'secondary_name'
                            event[field] = name
                    except Unavailable:
                        pass
                if actor not in displayed_actors:
                    event.pop(key, None)

        result = {'match': match, 'controller': controller, 'absolute_tick': absolute_tick,
                'requested_display_tick': sample_tick, 'active_tick': active_tick,
                'phase_raw': clock[0x44], 'pitch_width': width, 'pitch_length': length,
                'ball_xyz': ball, 'ball_owner_actor': ball_owner or None,
                'ball_plan_bounds_raw': struct.unpack('<ii', active_ball_range),
                'score': score, 'shootout': shootout if all(value <= 50 for value in shootout) else None,
                'team_names': team_names, 'club_uids': club_uids, 'team_colours': team_colours, 'goals': goals,
                'commentary': commentary, 'players': people,
                'referee': referee, 'recent_contacts': contacts, 'incidents': incidents,
                'draw_reference': draw_reference, 'native_commentary': self.match_commentary_text(screen, controller)}
        if cache_key is not None:
            self.live_frame_cache = cache_key, result
            self.live_cache_until = time.monotonic() + .2
        return result

    def draw_reference(self, pitch, slots, ball_slot, people):
        """Independently sample the native consumer of the controller's XYZ."""
        targets = [('ball', ball_slot, {0x0168F10C})]
        for side in range(2):
            actor = next((p for p in people if p['side'] == side and p['on_pitch']), None)
            if actor:
                targets.append((f'side_{side}', actor['slot'], {0x0168A024, 0x016898E4}))
        try:
            array = self.ptr(pitch + 0xB70)
            if not array:
                return []
            vtable, entries, count = struct.unpack('<IIh', self.read(array, 10))
            if vtable != PITCH_ICON_LIST or not 1 <= count <= MAX_SLOTS:
                return []
            records = []
            for label, slot, classes in targets:
                offset = slot * SLOT_SIZE
                icon_id = struct.unpack_from('<h', slots, offset)[0]
                if not 0 <= icon_id < count:
                    continue
                icon = self.ptr(entries + icon_id * 4)
                if not icon or self.ptr(icon) not in classes:
                    continue
                draw = self.read(icon + 8, 24)
                if draw != self.read(icon + 8, 24):
                    continue
                observed = struct.unpack('<ddd', draw)
                current = struct.unpack_from('<ddd', slots, offset + 8)
                previous = struct.unpack_from('<ddd', slots, offset + 0x20)
                if not all(math.isfinite(v) and abs(v) <= 4096 for v in (*observed, *current, *previous)):
                    continue
                status, fraction = compare_draw_position(previous, current, observed)
                records.append({'kind': label, 'slot': slot, 'status': status, 'fraction': fraction,
                                'xyz': observed, 'previous': previous, 'current': current})
            return records
        except Unavailable:
            return []

    def match_team_name(self, team):
        # AD4810 uses the short name at MATCH_TEAM+1C.
        return self.native_wide_label(team + 0x1C, 64)

    def match_player_identity(self, actor, key=None):
        if key is None:
            key = actor, struct.unpack('<i', self.read(actor + 0xC, 4))[0]
        if key not in self.player_names:
            # B48D80 consumes the cached match surname at PLAYER+94C.
            try:
                name = self.native_wide_label(actor + 0x94C, 80)
            except Unavailable:
                name = None
            self.player_names[key] = name, self.read(actor + 0x9E0, 1)[0]
        return self.player_names[key]

    def match_player_stats(self, actor, on_pitch):
        # B44D80 binds the 0x5C-byte record that AF9770 reads for the 2D columns.
        try:
            address = self.ptr(actor + 0x119C)
            if not address:
                return None
            row = self.read(address, 0x51)
            if not on_pitch and not row[0x2E]:
                return None
            if row[0x13] > 100 or row[0x14] > 100 or row[0x1B] > row[0x1A]:
                return None
            return {'condition': min(100, max(1, ((row[0x13] * 6 + row[0x14]) * 100 // 7 + 50) // 100)),
                    'rating': row[0x3C] if 1 <= row[0x3C] <= 10 else None,
                    'goals': row[0x15], 'shots': row[0x1A], 'on_target': row[0x1B],
                    'fouls': row[0x1E], 'pass_attempts': row[0x4A], 'passes': row[0x4B]}
        except Unavailable:
            return None

    def match_club_uids(self, teams):
        # 6E2110 stores the parent CLUB virtual UID at MATCH_TEAM+7FC.
        try:
            values = [self.ptr(team + 0x7FC) for team in teams]
            return [value if 0 < value < 0x7FFFFFFF else None for value in values]
        except Unavailable:
            return [None, None]

    def match_goals(self, teams, score):
        result = []
        for side, (team, published) in enumerate(zip(teams, score)):
            if not published:
                continue
            try:
                header = self.read(team + 0x7E0, 10)
                vtable, entries, count = struct.unpack('<IIh', header)
                if vtable != 0x0158F064 or not 1 <= count <= 50 or not entries:
                    continue
                records = self.read(entries, min(count, published) * 8)
                if records != self.read(entries, len(records)) or header != self.read(team + 0x7E0, 10):
                    continue
                for scorer, minute, penalty in struct.iter_unpack('<iBB2x', records):
                    if not 1 <= minute <= 125 or penalty not in (0, 1):
                        continue
                    own_goal = -64 < scorer < 0
                    player_team = teams[1 - side] if own_goal else team
                    actor = self.match_roster_actor(player_team, abs(scorer)) if -64 < scorer < 64 else None
                    row = {'side': side, 'minute': minute,
                           'kind': 'own' if own_goal else 'penalty' if penalty else 'goal'}
                    if actor:
                        try:
                            name, number = self.match_player_identity(actor)
                            if name:
                                row['name'] = name
                            elif 1 <= number <= 99:
                                row['shirt_number'] = number
                        except Unavailable:
                            pass
                    result.append(row)
            except Unavailable:
                continue
        return result

    def native_wide_label(self, address, max_length):
        vtable, secondary, text = struct.unpack('<III', self.read(address, 12))
        if (vtable, secondary) != (0x0166A398, 0x0166A38C) or not text:
            return None
        header = self.read(text, 12)
        length, capacity, chars = struct.unpack_from('<HHI', header, 4)
        if not (0 < length <= max_length and length < capacity and chars):
            return None
        raw = self.read(chars, (length + 1) * 2)
        if raw[-2:] != b'\x00\x00':
            return None
        try:
            name = raw[:-2].decode('utf-16-le')
        except UnicodeDecodeError:
            return None
        return name if name.strip() and name.isprintable() else None

    def match_commentary_text(self, screen, controller):
        # 6EA160 publishes cmtx through the screen's native property interface.
        # Keep the displayed caption independent of contact-event timing.
        try:
            cursor = self.read(controller + 0x2616, 4)
            mapping = self.ptr(screen + 0x3C)
            header = self.read(mapping, 12)
            vtable, entries, count = struct.unpack('<III', header)
            if vtable != 0x0166A12C or not entries or not 0 < count <= 512:
                return None
            key = screen, mapping, entries
            cached = self.commentary_text_binding
            address = cached[1] if cached and cached[0] == key else None
            record = self.read(address, 12) if address else None
            if record is None or u32(record, 8) != 0x636D7478:
                address = None
                rows = struct.unpack(f'<{count}I', self.read(entries, count * 4))
                for row in rows:
                    if row:
                        candidate = self.read(row, 12)
                        if u32(candidate, 8) == 0x636D7478:
                            address, record = row, candidate
                            break
                if address is None:
                    self.commentary_text_binding = None
                    return None
                self.commentary_text_binding = key, address
            # The variant stores the descriptor interface at singleton +4 (F5BC70).
            if u32(record, 4) != self.ptr(0x01B24238) + 4:
                return None
            text = self.native_wide_label(u32(record), 1200)
            if (text is None or self.ptr(screen + 0x3C) != mapping or self.read(mapping, 12) != header
                    or self.read(address, 12) != record or self.read(controller + 0x2616, 4) != cursor):
                return None
            index, fragment = struct.unpack_from('<hB', cursor)
            return {'text': text, 'cursor': index, 'fragment': fragment, 'source': 'native-cmtx'}
        except Unavailable:
            self.commentary_text_binding = None
            return None

    def event_table(self, controller):
        array = self.ptr(controller + 0x27D4)
        if not array:
            return None
        vtable, entries, count = struct.unpack('<IIh', self.read(array, 10))
        if vtable != MATCH_EVENT_ARRAY or not 0 < count <= 32767:
            return None
        return entries, count

    def commentary_at(self, controller, sample_tick, teams):
        cursor = struct.unpack('<h', self.read(controller + 0x2616, 2))[0]
        table = self.event_table(controller)
        if table is None or not 0 <= cursor < table[1]:
            return None
        address = self.ptr(table[0] + 4 * cursor)
        if not address:
            return None
        return self.decode_event(self.read(address, 0x20), cursor, sample_tick, teams)

    def recent_contacts_at(self, controller, sample_tick, teams):
        table = self.event_table(controller)
        if table is None:
            return []
        cursor = max(0, struct.unpack('<h', self.read(controller + 0x2616, 2))[0])
        entries, count = table
        first, end = max(0, cursor - 12), min(count, cursor + 17)
        if end <= first:
            return []
        contacts = []
        addresses = struct.unpack(f'<{end-first}I', self.read(entries + first * 4, (end-first) * 4))
        for index, address in enumerate(addresses, first):
            if not address:
                continue
            record = self.read(address, 0x20)
            code, _, tick = struct.unpack_from('<HHi', record)
            event_id = code - 8000
            if (event_id in CONTACT_EVENT_IDS or event_id in INCIDENT_EVENT_IDS) and max(0, sample_tick - 12) <= tick <= sample_tick:
                event = self.decode_event(record, index, sample_tick, teams)
                if event and ('actor' in event or event_id in INCIDENT_EVENT_IDS):
                    contacts.append(event)
        return contacts

    def match_incidents(self, controller, match, sample_tick, teams, recent):
        try:
            table = self.event_table(controller)
            if table is None:
                return []
            entries, count = table
            cursor = min(count, max(0, struct.unpack('<h', self.read(controller + 0x2616, 2))[0]))
            key = match, controller, entries
            previous = self.incident_scan
            if (previous is None or key != previous[0] or sample_tick < previous[1] or
                    cursor < previous[2] or cursor > previous[2] + 28):
                self.incident_history.clear()
                end = max(0, cursor - 12)
            else:
                end = previous[3]
            for event in recent:
                if event['id'] in INCIDENT_EVENT_IDS:
                    self.incident_history[event['index']] = dict(event)
            if end and len(self.incident_history) < 32:
                first = max(0, end - 32)
                addresses = struct.unpack(f'<{end - first}I', self.read(entries + first * 4, (end - first) * 4))
                for index, address in enumerate(addresses, first):
                    if not address:
                        continue
                    record = self.read(address, 0x20)
                    if struct.unpack_from('<H', record)[0] - 8000 not in INCIDENT_EVENT_IDS:
                        continue
                    event = self.decode_event(record, index, sample_tick, teams)
                    if event:
                        self.incident_history[index] = event
                end = first
            self.incident_scan = key, sample_tick, cursor, end
            latest = sorted(self.incident_history.values(), key=lambda event: (event['tick'], event['index']))[-32:]
            self.incident_history = {event['index']: event for event in latest}
            return [dict(event) for event in latest if event['tick'] <= sample_tick]
        except Unavailable:
            return []

    def decode_event(self, record, cursor, sample_tick, teams):
        code, _, tick = struct.unpack_from('<HHi', record)
        if not (8000 <= code <= 9005 and 0 <= tick <= sample_tick):
            return None
        event = {'index': cursor, 'id': code - 8000, 'tick': tick,
                 'side_raw': record[0x0D], 'flags_raw': list(record[0x1C:0x1E])}
        active_tick = u32(record, 8)
        if active_tick <= 60_000:
            event['active_tick'] = active_tick
        # B03010 resolves these roster indices through MATCH_TEAM+5E8.
        for name, offset in (('actor', 0x0C), ('secondary_actor', 0x0E)):
            participant, side = record[offset:offset + 2]
            if side not in (0, 1):
                continue
            actor = self.match_roster_actor(teams[side], participant)
            if actor:
                event[name] = actor
        return event

    def match_roster_actor(self, team, index):
        if 0 <= index < min(64, self.read(team + 0x644, 1)[0]):
            actor = self.ptr(team + 0x5E8 + 4 * index)
            if actor and self.ptr(actor) in PLAYER_CLASSES:
                return actor
        return None

    def read_frame_data(self, controller, match):
        step_done = self.read(match + 0x5F22C, 1)
        clock = self.read(match + 0x5F2C8, 0x48)
        slot_header = self.read(controller + 0x260A, 12)
        count = struct.unpack_from('<h', slot_header)[0]
        if not 1 <= count <= MAX_SLOTS:
            raise Unavailable('No populated display array')
        # The native icon ID is eight bytes before the triple of doubles.
        slot_data = self.read(controller + SLOT_BASE - 8, count * SLOT_SIZE)
        return step_done, clock, slot_header, slot_data


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--pid', type=int, required=True)
    cli.add_argument('--seconds', type=float, default=12)
    cli.add_argument('--output', type=Path)
    args = cli.parse_args()
    if not 0 < args.seconds <= 120:
        cli.error('--seconds must be in (0, 120]')
    frames = []
    rejected = Counter()
    with ReplayMemory(args.pid) as memory:
        now = time.monotonic()
        deadline = now + args.seconds
        while time.monotonic() < deadline:
            try:
                frame = memory.snapshot()
            except Unavailable as error:
                rejected[str(error)] += 1
            else:
                if not frames or frame != {k: v for k, v in frames[-1].items() if k != 'capture_ms'}:
                    frame['capture_ms'] = round(1000 * (time.monotonic() - now), 2)
                    frames.append(frame)
            time.sleep(0.02)
        bundle = {'format': 'fm08-display-capture-v2', 'scope': 'observed-display-state',
                  'exe_sha256': EXE_SHA, 'pid': args.pid, 'creation': memory.creation,
                  'frame_count': len(frames), 'rejected': dict(rejected), 'frames': frames,
                  'draw_reference_counts': dict(Counter(
                      f"{entry['kind']}:{entry['status']}"
                      for frame in frames for entry in frame['draw_reference']))}
    if args.output and frames:
        inventory = Path(__file__).resolve().parents[1] / 'commentary_event_inventory.json'
        labels = {record['id']: record['symbol']
                  for record in json.loads(inventory.read_text(encoding='utf-8-sig'))['events']}
        for frame in frames:
            event = frame['commentary']
            if event and event['id'] in labels:
                event['symbol'] = labels[event['id']]
    print(json.dumps({k: v for k, v in bundle.items() if k != 'frames'}))
    if frames and args.output:
        with args.output.open('x', encoding='utf-8') as file:
            json.dump(bundle, file, ensure_ascii=True, allow_nan=False, separators=(',', ':'))


if __name__ == '__main__':
    main()
