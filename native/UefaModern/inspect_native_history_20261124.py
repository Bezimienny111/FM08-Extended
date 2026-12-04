"""Pinned static history call/ABI evidence. No process access or file removal."""
from datetime import datetime
from pathlib import Path
import hashlib,json,re,struct
import capstone,pefile

ROOT=Path(r'J:\FM08dev')
EXE=ROOT/'UEFA_Private_20261122_193210239106/game/fm.exe'
EXPECTED='157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    assert sha(EXE)==EXPECTED
    pe=pefile.PE(str(EXE),fast_load=True);base=pe.OPTIONAL_HEADER.ImageBase
    def read(va,n):return pe.get_data(va-base,n)
    out=ROOT/'FmLauncher/data/research/UEFA_UI_20261124'/('history-static-'+datetime.now().strftime('%H%M%S%f'))
    out.mkdir();md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    methods={}
    for offset in (0xC8,0x154,0x15C,0x188,0x1B0,0x350,0x354):
        target=struct.unpack('<I',read(0x015F6D4C+offset,4))[0]
        methods[hex(offset)]={'Target':hex(target),'FirstBytes':read(target,20).hex()}
    for name,start,size in [('d79be0',0xD79BE0,0x240),('d74ef0',0xD74EF0,0x2B0),('db37e0',0xDB37E0,0x170),('e1e900',0xE1E900,0xE0),('getter-call',0xD74F70,0x26),('generic-noop',0x871A60,8)]:
        raw=read(start,size);(out/(name+'.bin')).write_bytes(raw)
        (out/(name+'.asm')).write_text('\n'.join(f'{i.address:08X} {i.bytes.hex():<22} {i.mnemonic} {i.op_str}' for i in md.disasm(raw,start)))
    site=read(0xD74F84,6);assert site==bytes.fromhex('ff92b0010000')
    vt=methods['0x1b0'];assert vt['Target']=='0xf1fba0' and read(0xF1FBA0,5)==bytes.fromhex('32c0c20c00')
    installer=ROOT/'FmLauncher/native/UefaModern/Fm08UefaPrivateInstall.c'
    text=installer.read_text();source=text.split('int __cdecl fm08_uefa_private_install(')[1]
    sites=[int(x,16) for x in re.search(r'sites\[50\]\s*=\s*\{(.*?)\};',source,re.S)[1].split(',')]
    sizes=[int(x) for x in re.search(r'sizes\[50\]\s*=\s*\{(.*?)\}',source,re.S)[1].split(',')]
    rows=re.findall(r'\{([^{}]+)\}',re.search(r'original\[50\]\[7\]\s*=\s*\{(.*?)\};',source,re.S)[1])
    originals=[bytes(int(x.strip(),0) for x in row.split(',')) for row in rows]
    assert len(sites)==len(sizes)==len(originals)==50
    for va,n,b in zip(sites,sizes,originals):assert read(va,n)==b[:n],hex(va)
    old=(ROOT/'FmLauncher/data/research/UEFA_UI_20261124/native-history-fix-baseline-120820157107/Fm08UefaPrivateInstall.c.before').read_text()
    oldsites=[int(x,16) for x in re.search(r'sites\[49\]\s*=\s*\{(.*?)\};',old,re.S)[1].split(',')]
    assert sites[:49]==oldsites and sites[49]==0xD74F84
    funcs=ROOT/'FmLauncher/data/research/GHIDRA_ENGINE_20261107_R5/decompiled/functions'
    r5={name:sha(funcs/('ram_'+name+'.c')) for name in ('d74ef0','d79be0','db37e0','e1e900')}
    result={'Status':'STATIC_EXACT_BYTES_ABI_AND_ALL50_INSTALLER_SITES_NOT_FM_EXECUTION','ExeSha256':EXPECTED,
        'Site':'D74F84','Original':site.hex(),'Receiver':'ESI copied to ECX','StackOutputs':3,'CalleeCleanupBytes':12,
        'NativeOwner':'D74EF0 -> virtual1B0 final pair -> DB37E0 allocates/archives/serializes history',
        'GenericClosureCorrection':'Generic v154/v15C points to RET no-op871A60, notD79BE0. New verified stage5 transition invokes D74EF0 directly, no13D reset/replay/load repair.',
        'SuperCup':'E1E900 reads CL/EL COMP+2C history+24 winners, CL+28 runner if same winner',
        'GenericMethods':methods,'InstallerSites':50,'Prior49Preserved':True,'SourceSha256':sha(installer),
        'FrozenR5Files':r5,'Runtime':'PENDING fresh module; current already-played J SuperCup protected'}
    (out/'RESULT.json').write_text(json.dumps(result,indent=2));print(json.dumps(result));print(out)
if __name__=='__main__':main()
