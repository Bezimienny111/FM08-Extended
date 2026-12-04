"""One bounded passive read of the new summary display channel; no game calls."""
import argparse
from datetime import datetime
import hashlib,json,struct
from pathlib import Path
from private_readonly_process import PrivateReadOnly

ROOT=Path(r'J:\FM08dev')
MODULE=ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261124-093311596/Fm08UefaDraw.dll'
DIGEST='35d47913dc76224854daff25c5f6d2cd0901592516a84d4dfbb7e622dfec9a14'
MODULES={DIGEST:MODULE,'415dd8f49a51206c202d23854bc6cc1f4a449e1ac979f9bd589f9f59408f755e':
    ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261124-101016407/Fm08UefaDraw.dll',
    '5ca2fabde5eb8323a03a7dc3fff4df35cbd031000d19722821b01840bcb5fdd4':
    ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261124-110001345/Fm08UefaDraw.dll'}

def capture(pid,module=MODULE):
    module=module.resolve();digest=hashlib.sha256(module.read_bytes()).hexdigest()
    assert digest in MODULES and module==MODULES[digest].resolve()
    r=PrivateReadOnly(pid,module,digest)
    try:
        address=r.exports['fm08_uefa_summary_publication']
        header=r.read(address,32);abi,size,generation,epoch,token,count,polish,reserved=struct.unpack('<8I',header)
        assert abi==1 and size==32+8*1024*1024 and generation and not generation%2 and epoch and token
        assert 32<=count<=8*1024*1024 and polish<=1 and not reserved
        payload=r.large(address+32,count);assert r.read(address,32)==header
        summary=payload;rules=None
        if struct.unpack_from('<I',payload)[0]==0x32424455:
            bundle=struct.unpack_from('<8I',payload);assert bundle[1]==2 and bundle[2]==count and not any(bundle[5:])
            assert bundle[3]>=32 and bundle[4]>=32 and 32+bundle[3]+bundle[4]==count
            summary=payload[32:32+bundle[3]];rules=payload[32+bundle[3]:]
            assert payload==(ROOT/'FmLauncher/data/research/UEFA_UI_20261124/domestic-rules-model-1005/DISPLAY_BUNDLE.bin').read_bytes()
        expected=(ROOT/'FmLauncher/data/research/UEFA_UI_20261124/summary-image-090419/SUMMARY.bin').read_bytes()
        load=struct.unpack('<16I',r.read(r.exports['fm08_uefa_private_modern_load_control'],64))
        assert summary==expected and load[2]==7 and load[4]==0 and load[6]==epoch and load[7]==token
        events=struct.unpack('<8I',r.read(r.exports['fm08_uefa_summary_transport_events'],32))
        meta=struct.unpack_from('<8I',summary);assert meta[0]==0x31534155 and meta[1]==1 and meta[2]==len(summary)
        seasons=struct.unpack_from('<'+str(meta[3])+'i',summary,32)
        rule_events=None
        if rules is not None:
            rule_events=struct.unpack('<8I',r.read(r.exports['fm08_uefa_domestic_rules_events'],32))
            assert rules==(ROOT/'FmLauncher/data/research/UEFA_UI_20261124/domestic-rules-model-1005/RULES_BASE.bin').read_bytes()
        menu_events=None
        if 'fm08_uefa_menu_events' in r.exports:
            menu_events=struct.unpack('<8I',r.read(r.exports['fm08_uefa_menu_events'],32))
        out=ROOT/'FmLauncher/data/research/UEFA_UI_20261124'/('summary-publication-live-'+datetime.now().strftime('%Y%m%d-%H%M%S%f'))
        out.mkdir();(out/'summary-display.bin').write_bytes(payload)
        result={'Status':'RUNTIME_DISPLAY_PUBLICATION_EXACT_TO_AUTHENTICATED_J_NOT_VISUAL_PROOF','Pid':pid,'ModuleSha256':digest,
                'Generation':generation,'Epoch':epoch,'Token':token,'Polish':polish,'Seasons':seasons,'CountryYears':meta[4],
                'Entrants':meta[5],'Notices':meta[6],'Bytes':count,'PayloadSha256':hashlib.sha256(payload).hexdigest(),
                'Events':{'Requests':events[0],'Stock':events[1],'Projected':events[2],'Refused':events[3],'Labels':events[4]},
                'DomesticRules':None if rule_events is None else {'Requests':rule_events[0],'Stock':rule_events[1],'SuppressedOldSection':rule_events[2],
                    'Projected':rule_events[3],'Refused':rule_events[4],'Labels':rule_events[5],'TextRefused':rule_events[6]},
                'Menu':None if menu_events is None else {'Items':menu_events[0],'IntertotoCandidates':menu_events[1],
                    'Hidden':menu_events[2],'StockIntertoto':menu_events[3],'Refused':menu_events[4]},
                'ReadCalls':r.reads,'ReadBytes':r.bytes_read,'RemoteWrites':0,'RemoteCalls':0}
        (out/'RESULT.json').write_text(json.dumps(result,indent=2));print(json.dumps(result));print(out)
    finally:r.close()
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--pid',type=int,required=True);p.add_argument('--module',type=Path,default=MODULE)
    args=p.parse_args();capture(args.pid,args.module)
