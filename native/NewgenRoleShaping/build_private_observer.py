"""Incremental PRIVATE observer DLL. Never starts/attaches FM or deletes files.

Reuses the exact retained UEFA object set; only the private installer and three
observer units are compiled. Full parent-source pins are checked before linking.
No public binary, deployment manifest, INI or database is modified.
"""
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import subprocess
import pefile
import argparse

ROOT = Path(__file__).resolve().parents[3]
PARENT = ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261125-132710231'
BASE = ROOT/'FmLauncher/data/research/NEWGEN_POSITIONAL_SHAPING_20261125'
OUT = BASE/('private-observer-'+datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ'))
PIN = '157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'


def sha(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def write_intake_trial_tables(path):
    from policy_model import PolicyModel, ROLE_POSITIONS
    model = PolicyModel(ROOT)

    def row(values):
        return '{'+', '.join(map(str,values))+'}'

    lines = ['/* Generated from the pinned FM08 cost capture and the existing Genie weights. */',
             'static const unsigned char trial_matrix[15][80] = {']
    lines.extend('    '+row(values)+',' for values in model.matrix)
    lines.extend(['};', 'static const unsigned char trial_positions[15] = '+row(model.positions)+';',
                  'typedef struct { uint32_t mask; unsigned char positions[4], count, weights[80]; } trial_role;',
                  'static const trial_role trial_roles[] = {'])
    groups = {role: (positions, model.roles[role]) for role, positions in ROLE_POSITIONS.items()
              if role not in ('FS', 'TS')}
    assert ROLE_POSITIONS['FS'] == ROLE_POSITIONS['TS']
    fs, ts = model.roles['FS'], model.roles['TS']
    common = {}
    for index in fs.keys() & ts.keys():
        if min(fs[index], ts[index]) >= 60:
            common[index] = min(fs[index], ts[index])
        elif max(fs[index], ts[index]) < 20:
            common[index] = max(fs[index], ts[index])
    groups['ST_COMMON'] = (ROLE_POSITIONS['FS'], common)
    for role, (positions, weights) in groups.items():
        mask = sum(1 << index for index in positions)
        lines.append(f'    /* {role} */ {{{mask}u, '+row(positions)+f', {len(positions)}, '+
                     row(weights.get(index,255) for index in range(80))+'},')
    lines.append('};')
    path.write_text('\n'.join(lines)+'\n',encoding='ascii')


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--ai-observer',action='store_true')
    parser.add_argument('--domestic-permit',action='store_true')
    parser.add_argument('--apply-newgen',action='store_true')
    args=parser.parse_args()
    shared_lease = args.ai_observer or args.domestic_permit
    game = ROOT/'fm.exe'
    if sha(game) != PIN:
        raise ValueError('Wrong EXE')
    parent = json.loads((PARENT/'RESULT.json').read_text(encoding='utf-8-sig'))
    if parent['Status'] != 'PASS' or sha(PARENT/'Fm08UefaDraw.dll') != 'a7b4d790f988f4ea82e5bed41f667c41d4f3427ea895c429ccd643997ea38b50':
        raise ValueError('Wrong retained native parent')
    installer = ROOT/'FmLauncher/native/UefaModern/Fm08UefaPrivateInstall.c'
    loader = ROOT/'FmLauncher/native/UefaModern/Fm08UefaPrivateLoad4.c'
    optional={installer.resolve(),loader.resolve()}
    mismatches = []
    for name, digest in parent['Sources'].items():
        p = Path(name)
        if p.resolve() not in optional and sha(p) != digest:
            mismatches.append(str(p))
    if mismatches:
        raise ValueError('Changed parent inputs: '+repr(mismatches))
    # The only installer changes are optional diagnostic directives. No semantic
    # change is allowed to the unconfigured parent path.
    import re
    # Parent files use CRLF, hashed as bytes; normalized text is rebuilt solely
    # to compare with the previously recorded original installer source digest.
    for p in [installer,loader]:
        text=p.read_text(encoding='utf-8-sig')
        stripped=re.sub(r'^#(?:ifdef FM08_PRIVATE_(?:NEWGEN_OBSERVATION|AI_OBSERVATION|DOMESTIC_PERMIT)|if defined\(FM08_PRIVATE_AI_OBSERVATION\) && !defined\(FM08_PRIVATE_DOMESTIC_PERMIT_ONLY\))\n(.*?)^#endif\n',
            lambda m:m.group(1).split('#else\n',1)[1] if '#else\n' in m.group(1) else '',text,flags=re.M|re.S)
        prior_digest=parent['Sources'][str(p)]
        if not any(hashlib.sha256(stripped.replace('\n',newline).encode('utf-8')).hexdigest()==prior_digest for newline in ('\n','\r\n')):
            raise ValueError('Source differs beyond optional observation blocks: '+str(p))
    OUT.mkdir()
    msvc = Path('V:/SDK/VS/VC/Tools/MSVC/14.41.34120')
    sdk = Path('C:/Program Files (x86)/Windows Kits/10')
    env = dict(os.environ)
    env['INCLUDE'] = ';'.join(str(p) for p in [msvc/'include',sdk/'Include/10.0.22621.0/ucrt',sdk/'Include/10.0.22621.0/shared',sdk/'Include/10.0.22621.0/um'])
    env['LIB'] = ';'.join(str(p) for p in [msvc/'lib/x86',sdk/'Lib/10.0.22621.0/ucrt/x86',sdk/'Lib/10.0.22621.0/um/x86'])
    cl, link = msvc/'bin/Hostx64/x86/cl.exe', msvc/'bin/Hostx64/x86/link.exe'

    def run(label, argv):
        result = subprocess.run([str(a) for a in argv], env=env, capture_output=True)
        (OUT/(label+'.log')).write_bytes(result.stdout+result.stderr)
        if result.returncode:
            raise RuntimeError(label+': '+(result.stdout+result.stderr).decode(errors='replace'))
        return result.stdout.decode(errors='replace').strip()

    sources = [installer] + [Path(__file__).parent/(n+'.c') for n in ['FactoryObserver','FactoryObserverTrampoline','FactoryObserverInstall']]
    if shared_lease:
        sources += [loader]+[ROOT/'FmLauncher/native/AiDecisionDiagnostics'/(n+'.c') for n in ['DecisionCollector','DecisionWrapper','DecisionInstall']]
    if args.domestic_permit:
        sources += [ROOT/'FmLauncher/native/EnglandDomesticPermit'/(n+'.c') for n in ['DomesticPermitPolicy','DomesticPermitResolver','DomesticPermitWrapper','DomesticPermitInstall']]
    pin_inputs=list(sources)+[Path(__file__)]+list(Path(__file__).parent.glob('FactoryObserver*.h'))
    if args.apply_newgen:
        local=Path(__file__).parent
        table=OUT/'IntakeTrialTables.h'
        write_intake_trial_tables(table)
        sources.extend([local/'IntakeTrial.c',local/'PositionalShaping.c'])
        pin_inputs.extend([sources[-2],sources[-1],local/'IntakeTrial.h',local/'PositionalShaping.h',
            local/'policy_model.py',table,ROOT/'FmLauncher/src/FmLauncher/PositionAttributeWeights.csv',
            ROOT/'FmLauncher/data/research/PLAYER_ABILITY_POSITION_AUDIT_20261115/runtime-weights.json',
            ROOT/'FmLauncher/data/research/CA_PA_CALCULATIONS_20261112/native-attribute-map.json'])
    if shared_lease:pin_inputs+=list((ROOT/'FmLauncher/native/AiDecisionDiagnostics').glob('*.h'))
    if args.domestic_permit:pin_inputs+=list((ROOT/'FmLauncher/native/EnglandDomesticPermit').glob('*.h'))
    pins = {str(p):sha(p) for p in pin_inputs}
    for p in sources:
        run('compile-'+p.stem,[cl,'/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS','/DFM08_PRIVATE_NEWGEN_OBSERVATION',*(['/DFM08_PRIVATE_AI_OBSERVATION'] if shared_lease else []),*(['/DFM08_PRIVATE_DOMESTIC_PERMIT'] if args.domestic_permit else []),
            *(['/DFM08_PRIVATE_DOMESTIC_PERMIT_ONLY'] if args.domestic_permit and not args.ai_observer else []),
            *(['/DFM08_PRIVATE_NEWGEN_SHAPING','/fp:strict','/I'+str(OUT)] if args.apply_newgen else []),
            '/I'+str(ROOT/'reference/OpenFM2007_20261117/mod/src'),'/I'+str(ROOT/'FmLauncher/native/UefaModern'),'/I'+str(PARENT),'/Fo'+str(OUT/(p.stem+'.obj')),p])
    definition = ROOT/'FmLauncher/native/UefaModern/Fm08UefaDraw.def'
    extra=b'\n    fm08_newgen_factory_events DATA\n'
    if args.ai_observer:extra+=b'    fm08_ai_events DATA\n    fm08_ai_control DATA\n'
    if args.domestic_permit:extra+=b'    fm08_domestic_permit_diagnostics DATA\n    fm08_private_domestic_permit_install_result DATA\n'
    (OUT/'Observer.def').write_bytes(definition.read_bytes()+extra)
    replaced={p.stem for p in sources}
    reused = [p for p in PARENT.glob('*.obj') if p.stem == 'compdraw' or (p.stem.startswith('Fm08') and p.stem not in replaced)]
    reused_pins = {str(p):sha(p) for p in reused}
    objs = reused + [OUT/(p.stem+'.obj') for p in sources]
    run('link',[link,'/NOLOGO','/DLL','/MACHINE:X86','/INCREMENTAL:NO','/MAP:'+str(OUT/'Fm08UefaDraw.map'),
        '/DEF:'+str(OUT/'Observer.def'),'/OUT:'+str(OUT/'Fm08UefaDraw.dll'),'/IMPLIB:'+str(OUT/'Fm08UefaDraw.lib'),*objs,'kernel32.lib'])
    test = ROOT/'FmLauncher/tests/UefaStateEnvelope.Checks/NativeNewgenObserverInstallChecks.c'
    shaping_flags=['/DFM08_PRIVATE_NEWGEN_SHAPING','/fp:strict'] if args.apply_newgen else []
    shaping_objects=[OUT/'IntakeTrial.obj',OUT/'PositionalShaping.obj'] if args.apply_newgen else []
    run('build-checks',[cl,'/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',*shaping_flags,
        '/Fo'+str(OUT/'InstallChecks.obj'),'/Fe'+str(OUT/'InstallChecks.exe'),test,'/link',OUT/'FactoryObserver.obj',
        OUT/'FactoryObserverTrampoline.obj',OUT/'FactoryObserverInstall.obj',*shaping_objects,'/INCREMENTAL:NO'])
    pe = pefile.PE(str(game))
    image = pe.get_memory_mapped_image()
    assert len(image) <= pe.OPTIONAL_HEADER.SizeOfImage == 0x1804000
    fixture = OUT/'owned-image.bin'; fixture.write_bytes(image.ljust(0x1804000,b'\0'))
    checks = run('preflight-checks',[OUT/'InstallChecks.exe',fixture])
    dll = pefile.PE(str(OUT/'Fm08UefaDraw.dll'))
    exports = {x.name.decode():x.address for x in dll.DIRECTORY_ENTRY_EXPORT.symbols if x.name}
    assert 'fm08_newgen_factory_events' in exports
    if args.ai_observer:assert 'fm08_ai_events' in exports and 'fm08_ai_control' in exports
    if args.domestic_permit:assert 'fm08_domestic_permit_diagnostics' in exports and 'fm08_private_domestic_permit_install_result' in exports
    for p,digest in pins.items():
        assert sha(Path(p)) == digest
    proof = dict(Status='PRIVATE_OBSERVER_DLL_BUILT_PREFLIGHT_PASS_NOT_DEPLOYED_NO_FM_RUNTIME',ExeSha256=PIN,
        ParentDllSha256=sha(PARENT/'Fm08UefaDraw.dll'),DllSha256=sha(OUT/'Fm08UefaDraw.dll'),
        Sources=pins,ReusedObjects=reused_pins,TestSourceSha256=sha(test),Checks=checks,
        ObserverDataRva=exports['fm08_newgen_factory_events'],AttributeMutation=args.apply_newgen,PublicConfigChanges=False,
        AiObservation=args.ai_observer,AiGeneration='Only authenticated enhanced-load completion; initial new-career remains disabled' if args.ai_observer else None,
        DomesticPermitTrial=args.domestic_permit,SharedLoadLease=shared_lease,PermitScope='Exact902340 actual decision only; scout/AI preflight and native grant persistence acceptance pending' if args.domestic_permit else None,
        ProcessStarted=False,Installed=False,NoFilesDeleted=True)
    (OUT/'RESULT.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({'Output':str(OUT),'Status':proof['Status'],'Checks':checks,'ReusedObjects':len(reused)}))


if __name__ == '__main__':
    main()
