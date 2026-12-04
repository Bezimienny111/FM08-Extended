"""Check startup-only getter trace guards in an owned process;no FM/GUI."""
import json,os,re
from pathlib import Path
import pefile
import runtime_pair_checks as build
import workbench as wb

def prepare():
    out=wb.HERE/'runs/reputation-rankinfo-trace-install-owned-20261202-a';out.mkdir(exist_ok=False)
    src=wb.ROOT/'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    source=src/'RankInfoQueryTraceInstall.c';exe=wb.ROOT/'fm.exe'
    assert wb.digest(exe)=='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
    text=source.read_text(encoding='utf-8-sig');array=re.search(r'expected\[\]=\{(.*?)\};',text,re.S).group(1)
    expected=bytes(int(v,16) for v in re.findall(r'0x[0-9A-Fa-f]+',array))
    pe=pefile.PE(str(exe));assert expected==pe.get_data(0xD73AE0-0x400000,32)
    image=pe.get_memory_mapped_image();assert pe.OPTIONAL_HEADER.SizeOfImage==0x1804000
    fixture=out/'original-image.bin';fixture.write_bytes(image.ljust(0x1804000,b'\0'))
    paths=[Path(__file__),exe,source,src/'RankInfoQueryTraceInstall.h',src/'RankInfoQueryTraceInstallChecks.c',src/'RankInfoQueryTrace.c',src/'RankInfoQueryTrace.h',
        build.NATIVE/'Fm08UefaPrivateLoad.h']
    pins={str(p):wb.digest(p) for p in paths}
    env=dict(os.environ,VSLANG='1033')
    env['INCLUDE']=';'.join(map(str,(build.MSVC/'include',build.SDK/'Include/10.0.22621.0/ucrt',build.SDK/'Include/10.0.22621.0/shared',build.SDK/'Include/10.0.22621.0/um')))
    env['LIB']=';'.join(map(str,(build.MSVC/'lib/x86',build.SDK/'Lib/10.0.22621.0/ucrt/x86',build.SDK/'Lib/10.0.22621.0/um/x86')))
    target=out/'RankInfoTraceInstallChecks.exe'
    build.run([build.MSVC/'bin/Hostx64/x86/cl.exe','/nologo','/TC','/O2','/MT','/W4','/WX','/D_CRT_SECURE_NO_WARNINGS',
        '/I'+str(build.NATIVE),'/I'+str(build.REF),'/Fo'+str(out)+'/', '/Fe'+str(target),
        src/'RankInfoQueryTraceInstall.c',src/'RankInfoQueryTrace.c',src/'RankInfoQueryTraceInstallChecks.c','/link','kernel32.lib'],out/'build.log',env)
    result=json.loads(build.run([target,fixture],out/'checks.log'))
    assert result['OriginalByteMutations']==32 and result['VtableMutations']==4
    assert all(wb.digest(Path(p))==h for p,h in pins.items())
    wb.dump_new(out/'RESULT.json',dict(Status=result['Status'],Checks=result,InputPins=pins,FixtureSha256=wb.digest(fixture),OwnedExeSha256=wb.digest(target),
        ProcessAccess=False,GameWrites=0,PackageChanges=0,Installed=False,
        Limits=['Owned image guards and actual startup refusal only;no successful VirtualProtect/write/rollback in an FM process tested',
            'Trace entry CPU/fault/budget proof is a separate owned test,not native load-window evidence',
            'Fresh startup requires the already authenticated original EXE and suspended-process lifecycle;not a live attach endpoint']))
    print(json.dumps(result))

if __name__=='__main__':prepare()
