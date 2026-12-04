"""Pin narrow native observation sites; no process, injector, or cleanup API."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import capstone
import pefile

PIN = '157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d'

def prepare(root, output):
    if output.exists():
        raise ValueError('Use a new evidence directory')
    raw = (root/'fm.exe').read_bytes()
    if hashlib.sha256(raw).hexdigest() != PIN:
        raise ValueError('Wrong executable identity')
    pe = pefile.PE(data=raw, fast_load=True)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    def at(address, size):
        offset = pe.get_offset_from_rva(address-pe.OPTIONAL_HEADER.ImageBase)
        return raw[offset:offset+size]
    seams = []
    for site, target, cleanup, label, span in [
        (0x40C223, 0x8F68C0, 40, 'candidate_screen_NOT_offer', (0x40C1E4, 0x40C25C)),
        (0x9015FB, 0x8DE890, 8, 'pending_continue_or_cancel_NOT_commit', (0x90157A, 0x901631)),
    ]:
        call = at(site, 5)
        assert call[0] == 0xE8 and site+5+struct.unpack_from('<i',call,1)[0] == target
        instructions = list(md.disasm(at(span[0], span[1]-span[0]), span[0]))
        assert any(i.address == site and i.bytes == call for i in instructions)
        text = '\n'.join(f'{i.address:08X}: {i.bytes.hex():24} {i.mnemonic} {i.op_str}' for i in instructions)+'\n'
        seams.append(dict(Callsite=hex(site), Target=hex(target), OriginalBytes=call.hex(),
                          Continuation=hex(site+5), ReturnCleanupBytes=cleanup,
                          Label=label, Evidence='STATIC_PINNED_PE',
                          SpanSHA256=hashlib.sha256(at(span[0],span[1]-span[0])).hexdigest()))
        if not output.exists(): output.mkdir(parents=True)
        (output/f'{site:08X}.asm').write_text(text,encoding='utf-8')
    assert at(0x8F692F,3) == bytes.fromhex('c22800')
    assert at(0x8F6D2B,3) == bytes.fromhex('c22800')
    assert at(0x8F6D44,3) == bytes.fromhex('c22800')
    assert at(0x8DEAFB,3) == bytes.fromhex('c20800')
    assert at(0x90160C,5) == bytes.fromhex('e85f2bffff')
    bindings=[]
    for address,size,label in [(0xC21650,0x40,'PERSON_BY_INDEX_DATABASE_PLUS38'),
                               (0xC21640,5,'TEAM_BY_UID_THUNK'),
                               (0x015AB12C,0x20,'NORMAL_PERSON_VTABLE'),
                               (0x015A9E0C,0x20,'NORMAL_TEAM_VTABLE')]:
        data=at(address,size)
        bindings.append(dict(Address=hex(address),Label=label,Bytes=data.hex(),SHA256=hashlib.sha256(data).hexdigest()))
    proof = dict(Status='STATIC_SEAMS_VERIFIED_NO_RUNTIME_INSTALLER',ExecutableSHA256=PIN,
        IdentityBindings=bindings,
        Seams=seams,GameAccess=False,Installed=False,
        ScreenABI='thiscall ECX=TRANSFER_MANAGER; ten DWORD stack arguments. At40C223: arg1=PERSON, arg2=destination TEAM, arg3=requirements context. AL signed result only; upper EAX is not the decision.',
        PendingABI='At9015FB: ECX=manager EBX, [ESP]=PERSON EDI, [ESP+4]=pending ESI before CALL. At8DE890 entry, return atESP, PERSON atESP+4, pending atESP+8. ret8; AL=0 cancelled / AL=1 continued. Continuation subsequently calls8F4170; continuation alone is not a committed new contract.',
        Outstanding=['DecisionWrapper.c now supplies synchronous normal-PERSON/TEAM resolver and owned-tested wrappers. Production binding must use the pinned addresses and its fresh-process owner must validate exact EXE identity first.',
                     'No runtime hook installer supplied; owned wrapper fixtures do not establish actual FM-call ABI acceptance.',
                     'Committed renewal needs independently changed contract identity and unchanged owner, not merely8F4170 entry/return.',
                     'Any busy/overflow/incomplete pair must keep missing outcomes UNKNOWN.'])
    (output/'SEAMS.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({'Status':proof['Status'],'Output':str(output)}))

if __name__ == '__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--root',type=Path,default=Path(r'J:\FM08dev'))
    parser.add_argument('--output',type=Path,required=True)
    a=parser.parse_args();prepare(a.root,a.output)
