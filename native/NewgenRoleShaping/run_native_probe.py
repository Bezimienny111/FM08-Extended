"""Compare bounded shaping proposals with original x86 arithmetic in an OWNED
fixture. No FM process access, game writes, cleanup/deletion or hook install.
"""
import argparse
from collections import Counter
from datetime import datetime
import hashlib
import json
from pathlib import Path
import random
import struct
import subprocess

from policy_model import PolicyModel

EXE_SHA = '157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--workspace', type=Path, default=Path('J:/FM08dev'))
    parser.add_argument('--probe', type=Path, required=True)
    args = parser.parse_args()
    root = args.workspace.resolve()
    game = root/'fm.exe'
    if sha(game) != EXE_SHA:
        raise ValueError('Original arithmetic source hash differs')
    policy = PolicyModel(root)
    base = root/'FmLauncher/data/research/NEWGEN_POSITIONAL_SHAPING_20261125'
    out = base/('comparison-'+datetime.now().strftime('%Y%m%d_%H%M%S%f'))
    out.mkdir()
    matrix = b''.join(bytes(row) for row in policy.matrix)
    probe = args.probe.resolve()
    used = {}

    def execute(name, rows):
        source, target = out/(name+'-input.bin'), out/(name+'-output.bin')
        source.write_bytes(b'NGN1'+struct.pack('<I', len(rows))+matrix+b''.join(
            struct.pack('<HHI80B', ca, pa, label, *raw) for label, raw, ca, pa in rows))
        attempts = []
        for attempt in range(8):
            result = subprocess.run([str(probe), str(game), str(source), str(target)],
                                    capture_output=True, creationflags=0x08000000)
            (out/(name+f'.attempt{attempt}.out.log')).write_bytes(result.stdout)
            (out/(name+f'.attempt{attempt}.err.log')).write_bytes(result.stderr)
            attempts.append({'Exit': result.returncode, 'ResourceConflict':
                             result.returncode == 5 and b'Owned region ' in result.stderr})
            if result.returncode == 5 and b'Owned region ' in result.stderr and not target.exists():
                # Only an owned host-address resource collision is retryable.
                # Never retry semantic failures or a partially written result.
                continue
            break
        if result.returncode:
            raise RuntimeError(f'Owned native probe refused ({result.returncode}); evidence preserved at {out}')
        data = target.read_bytes()
        if data[:4] != b'NGO1' or struct.unpack_from('<I', data, 4)[0] != len(rows) or len(data) != 8+2096*len(rows):
            raise ValueError('Unexpected bounded probe output layout')
        answers = []
        for index, (label, raw, ca, pa) in enumerate(rows):
            row = data[8+2096*index:8+2096*(index+1)]
            header = struct.unpack_from('<4I', row)
            assert header == (label, 1, ca, pa), 'Native arithmetic changed the protected fake player or failed'
            native_weights = [struct.unpack_from('<3d', row, 176+j*24) for j in range(80)]
            w, v = policy.budget.weights(policy.matrix, policy.positions, raw)
            error = max(abs(native_weights[j][0]-w[j]) for j in range(80))
            cost_error = max(abs(native_weights[j][1]-v[j]) for j in range(80))
            assert error < 1e-10 and cost_error < 1e-10, 'Recovered weights differ from executed native mixer'
            answers.append({'label': label, 'first': list(row[16:96]), 'second': list(row[96:176]),
                            'max_weight_error': error, 'max_cost_error': cost_error})
        used[name] = {'InputSha256': sha(source), 'OutputSha256': sha(target),
                      'NativeSummary': json.loads(result.stdout), 'Attempts': attempts}
        return answers

    roles = [('GK', 0), ('SW', 1), ('DC', 3), ('DL_DR', 2), ('WBL_WBR', 13), ('DM', 5),
             ('MC', 7), ('AMC', 10), ('ML_MR_AML_AMR', 9), ('FS', 12), ('TS', 12)]
    fixtures = []
    for role, row_index in roles:
        for number in range(32):
            rng = random.Random(number+1000*row_index)
            raw = [1]*25+[rng.randint(25, 80) for _ in range(55)]
            raw[policy.positions[row_index]] = 20
            if number % 2:
                raw[policy.positions[(row_index+2) % 15]] = 15
            raw[50], raw[51] = 100, 55
            ca = 40+(number % 6)*25
            fixtures.append({'role': role, 'seed': number, 'raw': raw, 'ca': ca, 'pa': min(200, ca+40)})
    initial = execute('initial-normalization', [(i, f['raw'], f['ca'], f['pa']) for i, f in enumerate(fixtures)])
    candidates, proposal_rows = [], []
    for i, (fixture, initial_row) in enumerate(zip(fixtures, initial)):
        original = initial_row['second']
        seed = hashlib.sha256(f"NEWGEN_MODEL_V1:{fixture['role']}:{fixture['seed']}".encode()).digest()
        candidate, proposal = policy.reshape(original, fixture['ca'], fixture['pa'], fixture['role'], seed)
        repeat, _ = policy.reshape(original, fixture['ca'], fixture['pa'], fixture['role'], seed)
        assert candidate == repeat and candidate[:25] == original[:25] and candidate[50:52] == original[50:52]
        assert all(1 <= x <= 100 for x in candidate[25:])
        if proposal['status'] != 'ACCEPTED_MODEL_ONLY':
            assert candidate == original
        proposal_rows.append((2*i, original, fixture['ca'], fixture['pa']))
        proposal_rows.append((2*i+1, candidate, fixture['ca'], fixture['pa']))
        candidates.append({'role': fixture['role'], 'seed': fixture['seed'], 'ca': fixture['ca'], 'pa': fixture['pa'],
                           'original': original, 'proposed': candidate, 'proposal': proposal})
    checked = execute('proposal-recalculation', proposal_rows)
    outcomes = Counter()
    for i, case in enumerate(candidates):
        before, after = checked[2*i], checked[2*i+1]
        accepted = case['proposal']['status'] == 'ACCEPTED_MODEL_ONLY'
        unchanged_native = after['first'] == after['second'] == case['proposed']
        baseline_stable = before['first'] == before['second'] == case['original']
        key_survived = accepted and all(after['second'][j] > before['second'][j] for j in case['proposal']['selected'])
        case.update(native_original=before['second'], native_proposed=after['second'],
                    original_stable=baseline_stable, proposal_native_unchanged=unchanged_native,
                    selected_bonus_survived=key_survived)
        case['outcome'] = ('UNCHANGED_MODEL_REJECTED' if not accepted else
                           'ACCEPTED_UNCHANGED_AFTER_NATIVE_ITERATOR' if unchanged_native and baseline_stable else
                           'NATIVE_RECALCULATION_CHANGED_PROFILE_REQUIRES_REVIEW')
        outcomes[case['outcome']] += 1
    report = {'Status': 'OWNED_ORIGINAL_X86_ARITHMETIC_DIFFERENTIAL_NOT_LIVE_FM_NEWGEN_ACCEPTANCE',
              'Cases': len(candidates), 'Outcomes': dict(outcomes), 'Runs': used, 'ExeSha256': EXE_SHA,
              'ProbeSha256': sha(probe), 'PolicySourceSha256': sha(Path(__file__).with_name('policy_model.py')),
              'DriverSha256': sha(Path(__file__)),
              'Limits': ['Synthetic player age/preparation virtuals, captured native weight table in a synthetic container.',
                         'Original native D23AE0/A7A860 arithmetic and helpers run at their source addresses in an owned fixture.',
                         'Explicit x87 precision53/nearest; actual in-game thread control word not observed.',
                         'This does not prove factory eligibility, once-only lifetime, real native side effects or save/load.',
                         'Proposal limits4 donors/-10raw/.01Q are experimental settings, not new user-approved numeric requirements.'],
              'RemoteWrites': 0, 'RemoteCalls': 0, 'InstalledHooks': 0}
    (out/'RESULT.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    (out/'cases.json').write_text(json.dumps(candidates, indent=2), encoding='utf-8')
    (base/'CURRENT_NATIVE_COMPARISON.txt').write_text(str(out), encoding='utf-8')
    print(json.dumps(report, indent=2))
    print(out)


if __name__ == '__main__':
    main()
