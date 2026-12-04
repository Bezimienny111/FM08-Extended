"""Serve the passive FM08 match view on this computer."""

import argparse
import ctypes
from ctypes import wintypes
from http.server import BaseHTTPRequestHandler, HTTPServer
import json
import os
import re
from pathlib import Path
import secrets
import time
import xml.etree.ElementTree as ET

from capture_replay import EXE_SHA, ReplayMemory, Unavailable


class ProcessEntry(ctypes.Structure):
    _fields_ = [
        ('size', wintypes.DWORD), ('usage', wintypes.DWORD), ('pid', wintypes.DWORD),
        ('heap', ctypes.c_size_t), ('module', wintypes.DWORD), ('threads', wintypes.DWORD),
        ('parent', wintypes.DWORD), ('priority', wintypes.LONG), ('flags', wintypes.DWORD),
        ('name', wintypes.WCHAR * 260),
    ]


def game_process_ids():
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    snapshot = kernel.CreateToolhelp32Snapshot
    snapshot.argtypes = [wintypes.DWORD, wintypes.DWORD]
    snapshot.restype = wintypes.HANDLE
    handle = snapshot(2, 0)
    if not handle or handle == ctypes.c_void_p(-1).value:
        return []
    close = kernel.CloseHandle
    close.argtypes = [wintypes.HANDLE]
    first = kernel.Process32FirstW
    next_entry = kernel.Process32NextW
    for read in (first, next_entry):
        read.argtypes = [wintypes.HANDLE, ctypes.POINTER(ProcessEntry)]
        read.restype = wintypes.BOOL
    try:
        entry = ProcessEntry()
        entry.size = ctypes.sizeof(entry)
        found = []
        more = first(handle, ctypes.byref(entry))
        while more:
            if entry.name.lower() == 'fm.exe':
                found.append(entry.pid)
            more = next_entry(handle, ctypes.byref(entry))
        return found
    finally:
        close(handle)


def game_window_supported(pid, allow_borderless):
    user = ctypes.WinDLL('user32', use_last_error=True)
    callback_type = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    user.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    user.GetWindowLongW.argtypes = [wintypes.HWND, ctypes.c_int]
    user.GetWindowLongW.restype = wintypes.LONG
    user.IsWindowVisible.argtypes = [wintypes.HWND]
    user.GetWindow.argtypes = [wintypes.HWND, wintypes.UINT]
    user.GetWindow.restype = wintypes.HWND
    styles = []
    def visit(window, parameter):
        owner = wintypes.DWORD()
        user.GetWindowThreadProcessId(window, ctypes.byref(owner))
        if owner.value == pid and user.IsWindowVisible(window) and not user.GetWindow(window, 4):
            styles.append(user.GetWindowLongW(window, -16) & 0xffffffff)
        return True
    visit_callback = callback_type(visit)
    user.EnumWindows.argtypes = [callback_type, wintypes.LPARAM]
    if not user.EnumWindows(visit_callback, 0):
        return False
    return any(style & 0x00c00000 == 0x00c00000 or
               (allow_borderless and style & 0x80000000 and not style & 0x00c00000) for style in styles)


class GameBinding:
    def __init__(self, pid, allow_borderless=False):
        self.initial_pid = pid
        self.allow_borderless = allow_borderless
        self.next_window_check = 0
        self.window_supported = False
        self.memory = None
        self.next_scan = 0
        self.detail = 'Waiting for FM08 process'
        self.identity = None

    def __enter__(self):
        return self

    def __exit__(self, *exception):
        self.detach()

    def detach(self):
        if self.memory is not None:
            self.memory.__exit__(None, None, None)
            self.memory = None

    def release_finished_game(self):
        if self.memory is not None:
            code = wintypes.DWORD()
            if not self.exit_code(self.memory.handle, ctypes.byref(code)) or code.value != 259:
                self.detach()
                self.next_scan = 0

    def snapshot(self, *, compare_draw):
        self.release_finished_game()
        now = time.monotonic()
        if self.memory is None and now >= self.next_scan:
            self.next_scan = now + 1
            candidates = [self.initial_pid] if self.initial_pid else game_process_ids()
            self.initial_pid = None
            self.detail = 'Waiting for FM08 process'
            if len(candidates) > 1:
                self.detail = 'Multiple FM08 processes'
            elif len(candidates) == 1:
                try:
                    memory = ReplayMemory(candidates[0]).__enter__()
                except (OSError, Unavailable):
                    self.detail = 'FM08 process unavailable or unsupported'
                else:
                    self.memory = memory
                    self.identity = (memory.pid, memory.creation)
                    self.exit_code = memory.kernel.GetExitCodeProcess
                    self.exit_code.argtypes = [wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD)]
                    self.exit_code.restype = wintypes.BOOL

        if self.memory is None:
            raise Unavailable(self.detail)
        if now >= self.next_window_check:
            self.next_window_check = now + 1
            self.window_supported = game_window_supported(self.memory.pid, self.allow_borderless)
        if not self.window_supported:
            raise Unavailable('Windowed or verified borderless mode required')
        return self.memory.snapshot(compare_draw=compare_draw, reuse_unchanged=not compare_draw)


class LiveView:
    def __init__(self, memory, commentary):
        self.memory = memory
        self.commentary = commentary
        self.last_read = -float('inf')
        self.last_frame = None
        self.last_identity = None
        self.match_key = None
        self.stream_number = 0
        self.stream_prefix = secrets.token_hex(8)
        self.packet = None
        self.revision = 0
        self.failed_until = 0
        self.failure_count = 0
        self.last_failure = None

    def sample(self):
        if time.monotonic() < self.failed_until:
            return self.packet
        try:
            return self._sample()
        except Exception as error:
            self.failure_count += 1
            self.last_failure = type(error).__name__ + ": " + str(error)[:200]
            # This process owns no FM write handle. Faults stop only this view.
            self.failed_until = time.monotonic() + 1
            self.last_frame = None
            self.packet = {'state': 'error', 'detail': 'Viewer reader failure', 'error_type': type(error).__name__, 'failures': self.failure_count}
            return self.packet

    def _sample(self):
        now = time.monotonic()
        if now - self.last_read < 0.05 and self.packet is not None:
            return self.packet
        self.last_read = now
        for attempt in range(3):
            try:
                raw = self.memory.snapshot(compare_draw=False)
                break
            except Unavailable as error:
                detail = str(error)
                if attempt < 2 and detail in ('Frame changed during read', 'Match step is not published'):
                    time.sleep(0.003)
                    continue
                self.last_frame = None
                self.packet = {'state': 'waiting', 'detail': detail}
                return self.packet

        frame = {key: raw[key] for key in ('absolute_tick', 'requested_display_tick',
                 'active_tick', 'pitch_width', 'pitch_length', 'ball_xyz', 'score', 'team_names', 'referee')}
        frame.update({'match': 0, 'controller': 0, 'capture_ms': 0})
        for field in ('club_uids', 'team_colours', 'goals', 'shootout', 'native_commentary'):
            if field in raw:
                frame[field] = raw[field]
        frame['players'] = [
            {'actor': player['slot'] + 1, 'side': player['side'], 'xyz': player['xyz'],
             'on_pitch': player['on_pitch'], 'lineup_state_raw': player['lineup_state_raw'],
             'facing_raw': player['facing_raw'] % 360, 'goalkeeper': player['goalkeeper'],
             **{key: player[key] for key in ('name', 'shirt_number', 'stats', 'hands_state_raw', 'planned_action_raw', 'action_raw') if key in player}}
            for player in raw['players']
        ]
        actor_ids = {p['actor']: p['slot'] + 1 for p in raw['players']}

        def display_event(event):
            event = dict(event)
            for key in ('actor', 'secondary_actor'):
                native = event.pop(key, None)
                if native in actor_ids:
                    event[key] = actor_ids[native]
            if event['id'] in self.commentary:
                event['symbol'] = self.commentary[event['id']]
            return event

        frame['commentary'] = display_event(raw['commentary']) if raw['commentary'] else None
        frame['recent_contacts'] = [display_event(event) for event in raw['recent_contacts']]
        if 'incidents' in raw:
            frame['incidents'] = [display_event(event) for event in raw['incidents']]
        frame['ball_holder'] = actor_ids.get(raw['ball_owner_actor'])
        match_key = self.memory.identity, raw['match'], raw['controller']
        if match_key != self.match_key:
            self.match_key = match_key
            self.stream_number += 1
            self.last_frame = None
        if frame != self.last_frame or self.memory.identity != self.last_identity:
            self.revision += 1
            self.last_frame = frame
            self.last_identity = self.memory.identity
            self.packet = {'state': 'live', 'revision': self.revision,
                           'stream': f'{self.stream_prefix}:{self.stream_number}',
                           'capture': {'format': 'fm08-display-capture-v2',
                                       'exe_sha256': EXE_SHA, 'frame_count': 1, 'frames': [frame]}}
        return self.packet


class ClubLogos:
    def __init__(self, root):
        self.root = root.resolve() if root else None
        self.paths = None

    def read(self, uid):
        if not self.root or not self.root.is_dir():
            return None
        if self.paths is None:
            self.paths = {}
            configs = sorted(self.root.rglob('config.xml'),
                             key=lambda path: ('old_form' in path.relative_to(self.root).parts, str(path).casefold()))
            for config in configs:
                try:
                    if config.stat().st_size > 2_000_000 or not config.resolve().is_relative_to(self.root):
                        continue
                    records = ET.fromstring(config.read_bytes()).iter('record')
                    for record in records:
                        target = re.fullmatch(r'graphics/pictures/club/([1-9][0-9]{0,9})/logo', record.get('to', ''))
                        source = record.get('from', '')
                        if target and re.fullmatch(r'[\w .-]+', source) and source not in ('.', '..'):
                            club = int(target[1])
                            image = config.parent / (source if source.lower().endswith('.png') else source + '.png')
                            if club not in self.paths and image.is_file() and image.resolve().is_relative_to(self.root):
                                self.paths[club] = image
                except (ET.ParseError, OSError, ValueError):
                    continue
        image = self.paths.get(uid)
        try:
            if image is not None and image.resolve().is_relative_to(self.root) and image.stat().st_size <= 1_000_000:
                data = image.read_bytes()
                if len(data) <= 1_000_000 and data.startswith(b'\x89PNG\r\n\x1a\n'):
                    return data
        except OSError:
            pass
        return None


def viewer_language(preference=None):
    preference = preference or (Path(os.environ.get('APPDATA', '')) / 'Sports Interactive' /
                                 'Football Manager 2008/settings/Version 800/current_language.xml')
    try:
        data = preference.read_bytes()
        if len(data) > 65536 or b'<!DOCTYPE' in data.replace(b'\x00', b'').upper():
            return 'en'
        xml = ET.fromstring(data)
        values = [node.get('value', '').strip() for node in xml.findall('string') if node.get('id') == 'valu']
        return 'pl' if xml.tag == 'record' and len(values) == 1 and values[0].lower() == 'polish' else 'en'
    except (OSError, ET.ParseError, ValueError):
        return 'en'


class LiveServer(HTTPServer):
    def __init__(self, view, *, port=0, token=None, logo_root=None, ui_language=None):
        super().__init__(('127.0.0.1', port), LiveHandler)
        self.timeout = 0.4
        self.view = view
        self.logos = ClubLogos(logo_root)
        self.route = '/' + (token if token is not None else secrets.token_urlsafe(20)) + '/'
        self.host = f'127.0.0.1:{self.server_port}'
        language = ui_language or viewer_language()
        self.page = Path(__file__).with_name('replay_3d.html').read_bytes().replace(
            b'<html lang="pl">', ('<html lang="' + language + '">').encode('ascii'), 1).replace(
            b'<body>', b'<body data-live="true">', 1)
        self.renderer = Path(__file__).with_name('match_webgl.js').read_bytes()
        self.skeletal_renderer = Path(__file__).with_name('match_skeletal.js').read_bytes()
        self.ui_script = Path(__file__).with_name('viewer_ui.js').read_bytes()
        self.asset_root = Path(__file__).with_name('skeletal-contact-preview').resolve()

    def service_actions(self):
        self.view.memory.release_finished_game()


class LiveHandler(BaseHTTPRequestHandler):
    def setup(self):
        self.request.settimeout(0.5)
        super().setup()

    def do_GET(self):
        if self.headers.get('Host') != self.server.host:
            self.send_error(404)
            return
        if self.path == self.server.route:
            self.respond('text/html; charset=utf-8', self.server.page)
        elif self.path == self.server.route + 'match_webgl.js':
            self.respond('text/javascript; charset=utf-8', self.server.renderer)
        elif self.path == self.server.route + 'viewer_ui.js':
            self.respond('text/javascript; charset=utf-8', self.server.ui_script)
        elif self.path == self.server.route + 'match_skeletal.js':
            self.respond('text/javascript; charset=utf-8', self.server.skeletal_renderer)
        elif self.path.startswith(self.server.route + 'skeletal-contact-preview/'):
            relative = self.path[len(self.server.route + 'skeletal-contact-preview/'):]
            allowed = {
                'cmu-kicks.js', 'cmu-shot.json',
                'three/build/three.module.js', 'three/build/three.core.js',
                'three/examples/jsm/loaders/GLTFLoader.js',
                'three/examples/jsm/utils/BufferGeometryUtils.js',
                'assets/tpose_sculpted.glb', 'assets/clips.glb',
                'assets/LICENSE', 'assets/THIRD_PARTY_NOTICES.md', 'three/LICENSE',
                *('assets/alternatives/cmu-soccer-kicks/' + name + '.bvh'
                  for name in ('10_01','10_02','10_03','10_05','10_06','11_01'))
            }
            if relative not in allowed:
                self.send_error(404)
                return
            path = (self.server.asset_root / relative).resolve()
            if not path.is_relative_to(self.server.asset_root) or not path.is_file():
                self.send_error(404)
                return
            kind = ('text/javascript; charset=utf-8' if path.suffix == '.js'
                    else 'application/json' if path.suffix == '.json'
                    else 'model/gltf-binary' if path.suffix == '.glb'
                    else 'text/plain; charset=utf-8')
            self.respond(kind, path.read_bytes())
        elif self.path == self.server.route + 'frame':
            packet = self.server.view.sample()
            body = json.dumps(packet, allow_nan=False, separators=(',', ':')).encode('utf-8')
            self.respond('application/json; charset=utf-8', body)
        else:
            crest = re.fullmatch(re.escape(self.server.route) + r'crest/([1-9][0-9]{0,9})\.png', self.path)
            if crest:
                uid = int(crest[1])
                packet = self.server.view.packet or {}
                frames = packet.get('capture', {}).get('frames', ())
                if frames and uid in frames[0].get('club_uids', ()):
                    data = self.server.logos.read(uid)
                    if data:
                        self.respond('image/png', data)
                        return
            self.send_error(404)

    def respond(self, kind, body):
        self.send_response(200)
        self.send_header('Content-Type', kind)
        self.send_header('Content-Length', str(len(body)))
        self.send_header('Cache-Control', 'no-store')
        self.send_header('Referrer-Policy', 'no-referrer')
        self.send_header('X-Content-Type-Options', 'nosniff')
        self.end_headers()
        try:
            self.wfile.write(body)
        except (ConnectionError, TimeoutError):
            pass

    def log_message(self, *args):
        pass


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--allow-borderless', action='store_true', help='Approved launcher-verified borderless window.')
    parser.add_argument('--ui-language', choices=('pl', 'en'))
    parser.add_argument('--pid', type=int, help='Prefer this game process for the initial attachment.')
    parser.add_argument('--port', type=int, default=0)
    parser.add_argument('--token', help='Reuse a previous local viewer address.')
    parser.add_argument('--club-logos', type=Path, help='Local FM club logo configuration directory.')
    options = parser.parse_args()
    if options.pid is not None and options.pid <= 0:
        parser.error('--pid must be positive')
    if options.port != 0 and not 1024 <= options.port <= 65535:
        parser.error('--port must be zero or between 1024 and 65535')
    if options.token is not None and not re.fullmatch(r'[A-Za-z0-9_-]{24,64}', options.token):
        parser.error('--token must be a valid session token')
    inventory = Path(__file__).resolve().parents[1] / 'commentary_event_inventory.json'
    labels = {row['id']: row['symbol']
              for row in json.loads(inventory.read_text(encoding='utf-8-sig'))['events']}

    with GameBinding(options.pid, options.allow_borderless) as memory, LiveServer(
            LiveView(memory, labels), port=options.port, token=options.token, logo_root=options.club_logos, ui_language=options.ui_language) as server:
        print(f'http://{server.host}{server.route}', flush=True)
        try:
            server.serve_forever(poll_interval=0.25)
        except KeyboardInterrupt:
            pass


if __name__ == '__main__':
    main()
