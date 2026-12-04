"""Run original owned rank predicate with all108 actual captured league rows."""
import argparse,json,os
from pathlib import Path
import runtime_pair_checks as build
import workbench as wb

def prepare(output):
    output=Path(output).resolve()
    if output.exists() or (wb.HERE/'runs').resolve() not in output.parents:raise ValueError('New run required')
    prior=wb.HERE/'runs/reputation-ranking-native-gate-20261202-a/RESULT.json'
    gate=json.loads(prior.read_text())
    if any(wb.digest(Path(p))!=h for p,h in gate['input_pins'].items()):raise ValueError('Reviewed native gate inputs changed')
    capture=wb.HERE/'runs/reputation-ranking-sep04-20261202-a/LEAGUE_RANKS_PASS.json'
    observed=json.loads(capture.read_text())
    if observed['Status']!='PASS_REAL_NATIVE_ALL108_LEAGUE_RANK_ARRAY_ROWS_EXACT_XML':raise ValueError('Actual native league capture required')
    if any(wb.digest(Path(p))!=h for p,h in observed['InputPins'].items()):raise ValueError('Captured league inputs changed')
    rows=[]
    if {r['Cup'] for r in observed['Rows']}!={1301394,1301396,99000001}:raise ValueError('All three cups required')
    for cup in observed['Rows']:
        values=[bytes.fromhex(v) for v in cup['Arrays']]
        if len(values)!=3 or any(len(v)!=36 for v in values):raise ValueError('Bounded actual arrays required')
        if len(cup['Positions'])!=36:raise ValueError('All positions required')
        for i,p in enumerate(cup['Positions']):
            actual=[v[i] for v in values]
            if p['Position']!=i+1 or actual!=[p[k] for k in ('Current','High','Low')]:raise ValueError('Decoded row differs from captured bytes')
            rows.append(actual)
    source=wb.ROOT/'FmLauncher/native/ClubReputationObserver/LeagueRankGateChecks.c'
    original=source.with_name('RankGateChecks.c')
    fixture=prior.with_name('RankGateFixture.h')
    if wb.digest(fixture)!=gate['fixture_sha256']:raise ValueError('Original predicate fixture differs')
    pins={str(p):wb.digest(p) for p in (prior,capture,source,original,fixture,Path(__file__))}
    output.mkdir(parents=True,exist_ok=False)
    (output/'RankGateFixture.h').write_bytes(fixture.read_bytes())
    (output/'LeagueRankFixture.h').write_text('typedef struct { unsigned char current,high,low; } league_rank_case;\n'
        +'static const league_rank_case league_cases[]={'+','.join('{'+','.join(map(str,row))+'}' for row in rows)+'};\n',encoding='ascii')
    env=dict(os.environ);env['VSLANG']='1033'
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    target=output/'LeagueRankGateChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
        '/I'+str(output),'/Fo'+str(output/'LeagueRankGateChecks.obj'),'/Fe'+str(target),source,'/link','kernel32.lib'],output/'build.log',env)
    reports=[json.loads(line) for line in build.run([target],output/'checks.log').splitlines() if line.startswith('{')]
    if len(reports)!=2 or reports[0]['checks']!=150 or reports[1]['league_rows']!=108 or reports[1]['podium_eligible']!=0:raise ValueError('Actual owned gate checks failed')
    if any(wb.digest(Path(p))!=h for p,h in pins.items()):raise ValueError('Inputs changed')
    result=dict(Status='PASS_RETAINED_KO_AND_CAPTURED_LEAGUE_ORIGINAL_X86_GATE',Reports=reports,InputPins=pins,
        ExeSha256=wb.digest(target),GameCalls=0,GameWrites=0,Limits=[
            'Original predicate slices execute on owned memory only;not full E14FB0/league finalization',
            'Actual arrays were captured before league completion;this does not prove later propagation or season rollover',
            'Final eligibility is preserved by retained KO cases;actual final reputation calls remain to be observed'])
    wb.dump_new(output/'RESULT.json',result)
    return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);a=p.parse_args()
    print(json.dumps(prepare(a.output)))
