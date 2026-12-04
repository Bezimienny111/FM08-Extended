"""Passive, bounded loaded-calendar inspection. No implicit year load or calls."""
import argparse,hashlib,json,struct
from pathlib import Path
from datetime import datetime
from private_readonly_process import PrivateReadOnly
ROOT=Path(r'J:\FM08dev')
MODULE=ROOT/'FmLauncher/data/research/UEFA_MODERN_PORT_20261117/native-draw-20261124-143648819/Fm08UefaDraw.dll'
DIGEST='5b51a9fce338f5e97539d77526b26f48cf79b47623d58c28a424ca65251c8e91'
def capture(pid,module=MODULE):
    digest=hashlib.sha256(module.read_bytes()).hexdigest()
    pins={'07c791a6334bdf4baf59e383e802566b8498c724145c228a045441ba27a26a59':'5729719009a2392c889c92bce18e6a86fd7c43347200a2bc9be0459d7ce59c28','4a1de6efefa7072fb0b44768f4968bdc697dc1e9f9ebb8aaefabdf65aaf6472f':'08eb103b2456f13bfbbb1d3053ad1ee8749e7a1e70d6b0c4708a591c219f719b','3cd3cc4b5e968064a8e351ff1a2f8ca1d9963d3617f1b21d779a8ba699ca92a7':'f7a9c89282847aafaaf907da81f2fc7761454a9143385179925d17b344a2fed5',DIGEST:'1ce0163afee129aee562da0b4b6923d728d905de654649babb43ae09f5ac1d37','bfa9b25f22bde8e6d9d8914d6d9f159ec0eaef5663b521a1f5e31fb3bda30028':'83495508c916305aecace574050ad41e1c9e30f850721a6905c058e50bb25cec'}
    assert digest in pins and hashlib.sha256(module.with_suffix('.map').read_bytes()).hexdigest()==pins[digest]
    r=PrivateReadOnly(pid,module,digest)
    try:
        state=r.read(r.exports['fm08_uefa_private_modern_load_control'],64)
        header=struct.unpack('<16I',state);assert header[2]==7 and not header[4]
        def array(at,vt,maximum):
            b=r.read(at,16);assert r.u32(at)==vt
            data=struct.unpack_from('<I',b,4)[0];n=struct.unpack_from('<h',b,8)[0];cap=struct.unpack_from('<h',b,12)[0]
            assert 0<=n<=maximum and cap>=n and (data or not n)
            return struct.unpack('<'+'I'*n,r.read(data,4*n)) if n else ()
        objects,_=r.container(0x14,10000);cups=[p for p in objects if struct.unpack_from('<i',r.read(p,24),20)[0]==1301397]
        assert len(cups)==1;comp=cups[0];assert r.u32(comp)==0x0160D61C
        year=struct.unpack('<H',r.read(comp+0xD8,2))[0]
        manager=r.u32(0x01B1FAB8);assert r.read(manager+0x5CC,1)==b'\x01'
        years=(manager,)+array(r.u32(manager+0x5E0),0x015FC470,301)
        categories=r.read(0x01B1FB38,1)[0];assert 1<=categories<=127
        rows=[];scanned=0;matched=0
        def team(p):
            assert r.u32(p)==0x015A9E0C;return struct.unpack('<i',r.read(p+0x14,4))[0]
        for m in years:
            y=struct.unpack('<H',r.read(m+0x5CA,2))[0]
            if y!=year:continue
            matched+=1;assert matched==1
            days=struct.unpack('<366I',r.read(m,1464))
            for day,buckets in enumerate(days):
                assert buckets
                for a in struct.unpack('<'+'I'*categories,r.read(buckets,4*categories)):
                    items=array(a,0x015FC378,32767);scanned+=len(items);assert scanned<=1000000
                    for p in items:
                        if r.u32(p+8)!=comp:continue
                        b=r.read(p,0x70);assert struct.unpack_from('<I',b)[0] in (0x0152CFD0,0x0152CC74)
                        assert struct.unpack_from('<I',b,0x38)[0]==0x0121A5BC
                        fd,fy=struct.unpack_from('<hH',b,0x3C);assert fd==day and fy==year
                        rows.append({'Pointer':hex(p),'Year':fy,'DayZeroBased':fd,'Season':struct.unpack_from('<H',b,0x4C)[0],
                            'Home':team(struct.unpack_from('<I',b,0x1C)[0]),'Away':team(struct.unpack_from('<I',b,0x28)[0]),'Stage':b[0x68]})
        events=struct.unpack('<8i',r.read(r.exports['fm08_uefa_supercup_events'],32))
        assert r.read(r.exports['fm08_uefa_private_modern_load_control'],64)==state
        result={'Status':'RUNTIME_LOADED_SUPERCUP_CALENDAR_OBSERVATION','Pid':pid,'NativeSHA256':digest,'Year':year,
            'FixturesScanned':scanned,'SuperCupFixtures':rows,'SuperCupEvents':events,'RemoteCalls':0,'RemoteWrites':0}
        out=ROOT/'FmLauncher/data/research/UEFA_UI_20261124'/('supercup-calendar-runtime-'+datetime.now().strftime('%H%M%S%f'));out.mkdir()
        (out/'RESULT.json').write_text(json.dumps(result,indent=2));print(json.dumps(result));print(out)
    finally:r.close()
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--pid',type=int,required=True);p.add_argument('--module',type=Path,default=MODULE);a=p.parse_args();capture(a.pid,a.module)
