"""Read native competition history and Super Cup entrants; no remote calls/writes."""
import argparse
import hashlib
from datetime import datetime
import json
from pathlib import Path
import struct
import re
import pefile
from private_readonly_process import PrivateReadOnly
from read_uefa_menu_source_20261124 import ROOT,MODULE,DIGEST
from read_annual_inputs import DATE

PINS={'07c791a6334bdf4baf59e383e802566b8498c724145c228a045441ba27a26a59':'5729719009a2392c889c92bce18e6a86fd7c43347200a2bc9be0459d7ce59c28','4a1de6efefa7072fb0b44768f4968bdc697dc1e9f9ebb8aaefabdf65aaf6472f':'08eb103b2456f13bfbbb1d3053ad1ee8749e7a1e70d6b0c4708a591c219f719b','3cd3cc4b5e968064a8e351ff1a2f8ca1d9963d3617f1b21d779a8ba699ca92a7':'f7a9c89282847aafaaf907da81f2fc7761454a9143385179925d17b344a2fed5',
      'bfa9b25f22bde8e6d9d8914d6d9f159ec0eaef5663b521a1f5e31fb3bda30028':'83495508c916305aecace574050ad41e1c9e30f850721a6905c058e50bb25cec',
      '5b51a9fce338f5e97539d77526b26f48cf79b47623d58c28a424ca65251c8e91':'1ce0163afee129aee562da0b4b6923d728d905de654649babb43ae09f5ac1d37',
      DIGEST:'601567369de79dcfd3280c8b9b56c4a3679da83fb1886e5717f166e9f5311b88',
      'c3e6a759af62ebe2d23c3a2b5c1a15dea9644cef04b9b53bf1f7576c0c0fedb4':
      '9bb536c5a33d30484d9bcb43122f3439a4d29c35b023bc3850a0c11e6a1e3bd5',
      '379539c5d71914a615516e9a3ca5cb1ac10bdead04604295fe02a43506c5d78e':
      'a74d8b3b67cee1574e6fda820df89b664bb7a7c40b294ce8d4b15e93e51e3dba'}

def capture(pid,module=MODULE,new_career=False):
    digest=hashlib.sha256(module.read_bytes()).hexdigest();assert digest in PINS
    assert hashlib.sha256(module.with_suffix('.map').read_bytes()).hexdigest()==PINS[digest]
    r=PrivateReadOnly(pid,module,digest)
    try:
        load=r.read(r.exports['fm08_uefa_private_modern_load_control'],64)
        state=struct.unpack('<16I',load)
        assert state[:2]==(5,8262444)
        token=r.u32(0x01911160);packed=r.u32(DATE);initial_seed=None
        if new_career:
            # Explicit fresh-first-world case; never mistake loading phase0 for
            # an authenticated restore. No load generation must have begun.
            assert digest in ('07c791a6334bdf4baf59e383e802566b8498c724145c228a045441ba27a26a59','4a1de6efefa7072fb0b44768f4968bdc697dc1e9f9ebb8aaefabdf65aaf6472f','3cd3cc4b5e968064a8e351ff1a2f8ca1d9963d3617f1b21d779a8ba699ca92a7','5b51a9fce338f5e97539d77526b26f48cf79b47623d58c28a424ca65251c8e91','bfa9b25f22bde8e6d9d8914d6d9f159ec0eaef5663b521a1f5e31fb3bda30028')
            assert state[2:]==(0,)*14
            mapping=module.with_suffix('.map').read_text(encoding='utf-8-sig')
            rows=re.findall(r'^\s*\S+\s+_status\s+([0-9a-fA-F]+)\s+.*Fm08UefaRuntime\.obj\s*$',mapping,re.MULTILINE)
            assert len(rows)==1
            preferred=pefile.PE(str(module)).OPTIONAL_HEADER.ImageBase
            runtime=struct.unpack('<19I',r.read(r.base+int(rows[0],16)-preferred,76))
            assert runtime[:3]==(1,1,1) and not runtime[6] and runtime[17]==2 and runtime[18]>0
            epoch=runtime[18];assert token and 1901<=packed>>16<=2200
            seed=r.read(r.exports['fm08_uefa_supercup_initial_seed'],72)
            assert struct.unpack_from('<4I',seed)==(1,72,2,0)
            initial_seed={'SHA256':hashlib.sha256(seed).hexdigest(),'SourceSHA256':seed[16:48].hex(),
                'Rows':[{'Season':y,'Champions':cl,'Europa':el} for y,cl,el in struct.iter_unpack('<3i',seed[48:])]}
        else:
            assert state[2]==7 and not state[4] and token==state[7]
            epoch=state[6]

        objects,_=r.container(0x14,10000);cups={}
        for pointer in objects:
            b=r.read(pointer,28);uid=struct.unpack_from('<i',b,20)[0]
            if uid in (1301394,1301396,1301397,99000001):
                assert uid not in cups;cups[uid]=pointer
        assert len(cups)==4
        def team(pointer):
            if not pointer:return None
            h=r.read(pointer,28);assert struct.unpack_from('<I',h)[0]==0x015A9E0C
            return struct.unpack_from('<i',h,20)[0]
        histories,header=r.container(0x8C,50000);by_pointer={p:u for u,p in cups.items()};records=[]
        for pointer in histories:
            raw=r.read(pointer,60);assert struct.unpack_from('<I',raw)[0]==0x0159579C
            parent=struct.unpack_from('<I',raw,28)[0]
            if parent not in by_pointer:continue
            year=struct.unpack_from('<h',raw,32)[0]
            if year<2006:continue
            records.append({'CompetitionUid':by_pointer[parent],'Year':year,
                'Winner':team(struct.unpack_from('<I',raw,36)[0]),'RunnerUp':team(struct.unpack_from('<I',raw,40)[0]),
                'Pointer':hex(pointer),'Bytes':raw.hex()})
        latest=[];closure=[]
        for uid in (1301394,1301396,99000001):
            pointer=r.u32(cups[uid]+0x2C)
            latest.append({'CompetitionUid':uid,'LatestHistory':hex(pointer),
                           'Year':struct.unpack_from('<h',r.read(pointer,60),32)[0] if pointer else None})
            comp=r.read(cups[uid],0x140)
            closure.append({'CompetitionUid':uid,'Comp':hex(cups[uid]),'Season':struct.unpack_from('<H',comp,0xD8)[0],
                'Stages':comp[0xD4],'Stats':hex(struct.unpack_from('<I',comp,0xE0)[0]),'Closed13D':comp[0x13D],
                'HistoryArchiveHandle':struct.unpack_from('<i',comp,0x30)[0]})
        super_comp=r.read(cups[1301397],0xF0);assert super_comp[0xD4]==1
        stage=r.u32(struct.unpack_from('<I',super_comp,0xD0)[0]);h=r.read(stage,0x48)
        assert struct.unpack_from('<I',h)[0]==0x015F6914 and struct.unpack_from('<I',h,0x30)[0]==cups[1301397]
        count=struct.unpack_from('<h',h,0x3C)[0];assert count==2
        seats=r.read(struct.unpack_from('<I',h,0x38)[0],16)
        entrants=[team(struct.unpack_from('<I',seats,i*8)[0]) for i in range(2)]
        assert r.read(r.exports['fm08_uefa_private_modern_load_control'],64)==load
        assert r.u32(0x01911160)==token and r.u32(DATE)==packed
        result={'Status':'RUNTIME_NATIVE_HISTORY_AND_SUPERCUP_OBSERVED_NOT_A_FIX',
            'Pid':pid,'ModuleSha256':digest,'Epoch':epoch,'Token':token,'PackedDate':packed,'FreshCareerWithoutLoad':new_career,'InitialSeed':initial_seed,
            'HistoryTableCount':header['Count'],'NativeRecordsSince2006':records,'LatestPointers':latest,
            'Closure':closure,'HistoryGetterEvents':struct.unpack('<8I',r.read(r.exports['fm08_uefa_history_events'],32))
                if 'fm08_uefa_history_events' in r.exports else None,
            'SuperCupSeason':struct.unpack_from('<H',super_comp,0xD8)[0],'SuperCupEntrants':entrants,
            'SuperCupHistoryArchiveHandle':struct.unpack_from('<i',super_comp,0x30)[0],
            'SuperCupStageHeader':h.hex(),'Source':'Pinned C1E640/C21500 canonical COMP table, DATABASE+8C history and CUP_STAGE seats',
            'ReadCalls':r.reads,'ReadBytes':r.bytes_read,'RemoteCalls':0,'RemoteWrites':0}
        out=ROOT/'FmLauncher/data/research/UEFA_UI_20261124'/('native-history-gap-'+datetime.now().strftime('%Y%m%d-%H%M%S%f'))
        out.mkdir();(out/'RESULT.json').write_text(json.dumps(result,indent=2));print(json.dumps(result));print(out)
    finally:r.close()
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--pid',type=int,required=True);p.add_argument('--module',type=Path,default=MODULE)
    p.add_argument('--new-career',action='store_true',help='Require first world, no load generation, ready modern runtime and authenticated initial seed')
    a=p.parse_args();capture(a.pid,a.module,a.new_career)
