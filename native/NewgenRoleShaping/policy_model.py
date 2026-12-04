"""Bounded, offline positional-shaping prototype; never opens a process.

User approved 25 Nov: 1-2 random key attributes +1/+2 visible, compensate other
attributes, keep CA/PA, reject the whole proposal when balance fails. Numerical
donor limits/tolerance below remain explicit experimental tuning parameters.
Native execution validation is separate from these recovered score equations.
"""
import csv
import hashlib
import importlib.util
import json
from pathlib import Path

MATRIX_SHA256 = '9b41248ba32f274f6b47c2c31d94f59dbd2ed6ec0d58983440754fffe70becc9'
ROLE_POSITIONS = {
    'GK': (0,), 'SW': (1,), 'DC': (13,), 'DL_DR': (12, 14), 'DM': (15,),
    'WBL_WBR': (23, 24), 'MC': (17,), 'AMC': (20,),
    'ML_MR_AML_AMR': (16, 18, 19, 21), 'FS': (22,), 'TS': (22,),
}


class RandomStream:
    """Versionable SHA256 stream, private to the proposal; no engine RNG use."""
    def __init__(self, seed):
        if not isinstance(seed, bytes) or len(seed) != 32:
            raise ValueError('Explicit 32-byte deterministic proposal seed required')
        self.seed, self.counter, self.buffer = seed, 0, b''

    def below(self, count):
        if not 0 < count <= 0x100000000:
            raise ValueError('Invalid random interval')
        limit = 0x100000000 - 0x100000000 % count
        while True:
            if len(self.buffer) < 4:
                self.buffer = hashlib.sha256(self.seed + self.counter.to_bytes(8, 'little')).digest()
                self.counter += 1
            value = int.from_bytes(self.buffer[:4], 'little')
            self.buffer = self.buffer[4:]
            if value < limit:
                return value % count

    def shuffle(self, values):
        for index in range(len(values)-1, 0, -1):
            other = self.below(index+1)
            values[index], values[other] = values[other], values[index]


class PolicyModel:
    def __init__(self, workspace):
        root = Path(workspace)
        audit = root/'FmLauncher/data/research/PLAYER_ABILITY_POSITION_AUDIT_20261115'
        spec = importlib.util.spec_from_file_location('newgen_budget_model', audit/'native_budget.py')
        self.budget = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.budget)
        observed = json.loads((audit/'runtime-weights.json').read_text(encoding='utf-8-sig'))
        self.matrix = [r['base_weights'] for r in observed['rows']]
        self.positions = [r['position_index'] for r in observed['rows']]
        if hashlib.sha256(b''.join(bytes(r) for r in self.matrix)).hexdigest() != MATRIX_SHA256:
            raise ValueError('Native matrix differs from the accepted runtime capture')
        fields = json.loads((root/'FmLauncher/data/research/CA_PA_CALCULATIONS_20261112/native-attribute-map.json').read_text())
        aliases = {'Vision': 'Creativity', 'Movement': 'OffTheBall', 'Leadership': 'Influence',
                   'Tendency to punch ball': 'TendencyToPunch'}
        self.names = {aliases.get(r['name_literal'], r['name_literal'].replace(' ', '')).casefold():
                      r['internal_index'] for r in fields}
        excluded = {'Scale', 'CA', 'Normalization_denominator', 'LeftFoot', 'RightFoot',
                    'Consistency', 'ImportantMatches', 'InjuryProneness', 'Dirtiness', 'Versatility',
                    'Adaptability', 'Ambition', 'Controversy', 'Loyalty', 'Pressure',
                    'Professionalism', 'Sportsmanship', 'Temperament', 'Determination'}
        with (root/'FmLauncher/src/FmLauncher/PositionAttributeWeights.csv').open(encoding='utf-8-sig') as handle:
            rows = list(csv.DictReader(handle, delimiter=';'))
        self.roles = {role: {self.names[r['Attribute'].casefold()]: int(r[role]) for r in rows
                            if r['Attribute'] not in excluded and r['Attribute'].casefold() in self.names}
                      for role in ROLE_POSITIONS}

    def reshape(self, raw, ca, pa, role, seed):
        if (len(raw) != 80 or any(type(x) is not int for x in raw)
                or any(not 0 <= x <= 20 for x in raw[:25])
                or any(not 1 <= x <= 100 for x in raw[25:])
                or type(ca) is not int or type(pa) is not int or not 1 <= ca <= pa <= 200):
            raise ValueError('Complete valid native 80-byte profile and unchanged CA/PA required')
        if role not in ROLE_POSITIONS:
            raise ValueError('Unknown Genie role')
        original = list(raw)
        unchanged = lambda reason: (original.copy(), {'status': reason, 'CA': ca, 'PA': pa})
        if not any(raw[p] == 20 for p in ROLE_POSITIONS[role]):
            return unchanged('UNCHANGED_NOT_NATURAL_POSITION')
        rng = RandomStream(seed)
        _, costs = self.budget.weights(self.matrix, self.positions, raw)
        if not any(costs):
            return unchanged('UNCHANGED_NO_POSITIVE_NATIVE_COST')
        before = self.budget.score(raw, costs, ca)
        importance = self.roles[role]
        # Same key>=60/important>=20 boundaries as the existing highlight UI.
        keys = [j for j, weight in importance.items()
                if weight >= 60 and j not in (50, 51) and 3 <= raw[j] <= 90 and costs[j] > 0]
        rng.shuffle(keys)
        selected = keys[:1+rng.below(2)]
        if not selected:
            return unchanged('UNCHANGED_NO_ELIGIBLE_KEY')
        candidate = original.copy()
        for j in selected:
            candidate[j] += 5*(1+rng.below(2))
        donors = [j for j, weight in importance.items()
                  if weight < 20 and j not in (50, 51) and raw[j] > 15 and costs[j] > 0]
        rng.shuffle(donors)
        donors = donors[:4]
        used = {j: 0 for j in donors}
        error = abs(self.budget.score(candidate, costs, ca)-before)
        for _ in range(40):
            if error <= 0.01:
                break
            choices = []
            for j in donors:
                if used[j] >= 10 or candidate[j] <= 5:
                    continue
                trial = candidate.copy()
                trial[j] -= 1
                trial_error = abs(self.budget.score(trial, costs, ca)-before)
                choices.append((trial_error, rng.below(0x100000000), j, trial))
            if not choices:
                break
            next_error, _, j, trial = min(choices)
            if next_error >= error:
                break
            candidate, error = trial, next_error
            used[j] += 1
        if error > 0.01:
            return unchanged('UNCHANGED_NO_BOUNDED_BALANCE')
        after_score = self.budget.score(candidate, costs, ca)
        target = 30+ca/4
        # The real A7A860 first step rounds T-Q away from zero at +/-0.5.
        # Small Q drift can cross that boundary and change many other fields.
        # Experimental .01 headroom: accept only inside its no-adjustment band.
        if abs(after_score-target) >= 0.49:
            return unchanged('UNCHANGED_NATIVE_ROUNDING_MARGIN')
        assert candidate[:25] == original[:25] and candidate[50:52] == original[50:52]
        return candidate, {'status': 'ACCEPTED_MODEL_ONLY', 'CA': ca, 'PA': pa,
                           'selected': selected, 'donors': {j: n for j, n in used.items() if n},
                           'before_Q': before, 'after_Q': after_score,
                           'Q_error': error, 'native_normalizer_validated': False}
