"""Check startup-only rank-info installer against the pinned original PE."""
import argparse,json,os
from pathlib import Path
import pefile,capstone
import workbench as wb
import runtime_pair_checks as build

def prepare(output):
    out=Path(output).resolve()
    if out.exists() or (wb.HERE/'runs').resolve() not in out.parents:raise ValueError('New run required')
    original=wb.ROOT/'fm.exe'
    assert wb.digest(original)=='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
    pe=pefile.PE(str(original));image=pe.get_memory_mapped_image();assert len(image)==0x1804000
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    names=('ReputationRankInfoQuery','ReputationRankInfoOwner','ReputationRankInfoCounts','ReputationRankInfoBinding',
        'ReputationRankInfoBook','ReputationRankInfoGate','ReputationRankInfoCalls','ReputationRankInfoDispatch',
        'ReputationRankInfoRuntime','ReputationRankInfoInstall','ReputationRankInfoConstructor','RankInfoInstallChecks')
    md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True
    lines=['/* Pinned original fm.exe 157f484b...; whole non-relative prefixes only. */','#define FM08_REP_PATCH_SITES 6','#define FM08_REP_CHECK_SITES 7',
        'typedef struct {unsigned int address,prefix;unsigned char original[32];} rank_site;','static const rank_site rank_sites[FM08_REP_CHECK_SITES]={']
    sites=[]
    for a in (0xD73AE0,0xD80AA0,0xDAE620,0xD77BA0,0xDB8650,0xD805B0,0xD648F0):
        raw=pe.get_data(a-0x400000,32);n=0;instructions=[]
        for i in md.disasm(raw,a):
            assert not i.group(capstone.CS_GRP_JUMP) and not i.group(capstone.CS_GRP_CALL)
            instructions.append(dict(Address=i.address,Hex=i.bytes.hex(),Mnemonic=i.mnemonic,Operands=i.op_str));n+=i.size
            if n>=5:break
        assert 5<=n<=12
        lines.append('{0x%X,%d,{%s}},'%(a,n,','.join('0x%02X'%b for b in raw)))
        sites.append(dict(Address=a,Prefix=n,Original=raw.hex(),Instructions=instructions))
    lines.append('};')
    for name,a,n in [('rank_constructor_clear_call',0xD80944,5),('rank_constructor_return',0xD8095D,3)]:
        lines.append('static const unsigned char %s[%d]={%s};'%(name,n,','.join('0x%02X'%b for b in pe.get_data(a-0x400000,n))))
    assert (src/'RankInfoSites.h').read_text(encoding='ascii')=='\n'.join(lines)+'\n'
    dispatch=wb.HERE/'runs/reputation-rankinfo-dispatch-20261203-c/RESULT.json'
    prior=json.loads(dispatch.read_text(encoding='utf-8-sig'))
    ancestry={}
    for path,h in prior['InputPins'].items():
        p=Path(path);candidates=[p]
        if p.parent==src:candidates.extend([wb.HERE/'runs/reputation-rankinfo-constructor-before-20261203-a'/p.name,
            wb.HERE/'runs/reputation-rankinfo-hookup-native-20261203-b'/(p.name+'.before-plan')])
        matches=[q for q in candidates if q.is_file() and wb.digest(q)==h];assert matches,'Historical dispatch input differs: '+path
        ancestry[path]=dict(Path=str(matches[0]),Sha256=h)
    paths=[Path(__file__),original,dispatch,src/'RankInfoSites.h',*[src/(n+'.c') for n in names],
        *[src/(n+'.h') for n in names[:-1]],build.NATIVE/'Fm08UefaQualifying.c',build.NATIVE/'Fm08UefaQualifying.h',
        build.MSVC/'bin/Hostx64/x86/cl.exe',build.MSVC/'bin/Hostx64/x86/link.exe']
    pins={str(p):wb.digest(p) for p in paths};out.mkdir(exist_ok=False)
    wb.dump_new(out/'PREFLIGHT.json',dict(InputPins=pins,Sites=sites,YearUsesExistingParentTrampoline=True))
    mapped=out/'original-mapped.bin';mapped.write_bytes(image)
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    objects=[]
    for source in [src/(n+'.c') for n in names]+[build.NATIVE/'Fm08UefaQualifying.c']:
        obj=out/(source.stem+'.obj');objects.append(obj)
        build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/c','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
            '/I'+str(src),'/I'+str(build.NATIVE),'/Fo'+str(obj),source],out/(source.stem+'.build.log'),env)
    exe=out/'RankInfoInstallChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/link.exe','/NOLOGO','/MACHINE:X86','/OUT:'+str(exe),*objects,'kernel32.lib'],out/'link.log',env)
    result=json.loads(build.run([exe,mapped],out/'checks.log'));assert result['Failures']==0 and result['OriginalByteRefusals']==245
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    wb.dump_new(out/'RESULT.json',dict(Status='PASS_STARTUP_INSTALLER_PREFLIGHT_NOT_INSTALLED',Owned=result,InputPins=pins,HistoricalAncestry=ancestry,
        Sites=sites,ProcessAccess=False,HooksInstalled=False,PackageChanges=0,
        Limits=['Actual suspended FM patch/rollback not executed','Canonical native frame,initial/annual publication and coherent GUI package still pending']))
    print(json.dumps(result))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);prepare(p.parse_args().output)
