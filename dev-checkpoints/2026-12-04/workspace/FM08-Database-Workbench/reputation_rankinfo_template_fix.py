"""Extend the observed fresh template scope to empty selected UEFA XML templates."""
import argparse,json,shutil
from pathlib import Path
import workbench as wb

def prepare(output):
    out=Path(output).resolve();assert not out.exists() and (wb.HERE/'runs').resolve() in out.parents
    previous=wb.HERE/'runs/reputation-rankinfo-bootstrap-fix-20261203-a/source'
    checks=wb.HERE/'runs/reputation-rankinfo-bootstrap-checks-20261203-b/RESULT.json'
    record=json.loads(checks.read_text(encoding='utf-8-sig'))
    assert all(wb.digest(Path(p))==h for p,h in record['InputPins'].items())
    out.mkdir();src=out/'source';src.mkdir()
    before={p.name:wb.digest(p) for p in previous.iterdir() if p.suffix in ('.c','.h')}
    for name in before:shutil.copyfile(previous/name,src/name)
    p=src/'ReputationRankInfoDispatch.c';s=p.read_text(encoding='utf-8-sig')
    old='''            if(uid>0&&uid!=1301394&&uid!=1301396&&uid!=99000001&&table
                &&*(const void *const *)((const unsigned char *)table+0x284)==(const void *)0xD73AE0){'''
    new='''            if(uid>0&&table
                &&*(const void *const *)((const unsigned char *)table+0x284)==(const void *)0xD73AE0
                &&((uid!=1301394&&uid!=1301396&&uid!=99000001)
                    ||(table==native.competition_vtable&&!((const unsigned char *)receiver)[0xD4]
                        &&*(const unsigned short *)((const unsigned char *)receiver+0xD8)>=1900
                        &&*(const unsigned short *)((const unsigned char *)receiver+0xD8)<=2200))){'''
    assert s.count(old)==1;s=s.replace(old,new,1)
    s=s.replace('D6C930 primes unrelated native COMP templates','D6C930 primes native XML COMP templates',1)
    s=s.replace('call; selected UEFA receivers and every later/closed lifecycle still refuse.',
                'call; selected UEFA requires its exact base vtable and zero stages.\n * Every later/closed lifecycle and ordinary getter still refuses.',1)
    s=s.replace('foreign_startup_warm','template_startup_warm')
    p.write_text(s,encoding='utf-8')
    fixture=wb.HERE/'runtime/Reputation/RankInfoForeignStartupChecks.c';s=fixture.read_text(encoding='utf-8-sig')
    old='dispatch.competition_vtable=(void *)0x15F6D4C;';assert s.count(old)==1;s=s.replace(old,'dispatch.competition_vtable=table;',1)
    old='''    for(i=0;i<3;++i){*(int *)(comp+0x14)=i==0?1301394:i==1?1301396:99000001;call(comp,0xD6C976,0xE2345678,1);}
    *(int *)(comp+0x14)=157097;call(comp,0xD6C975,0xE2345678,1);call(NULL,0xD6C976,0xE2345678,1);'''
    new='''    /* Both observed native template classes use D70BF0 -> D6C930. Selected
     * templates keep stock XML counts only while pristine and stage-empty. */
    *(unsigned short *)(comp+0xD8)=2007;
    for(i=0;i<3;++i){
        *(int *)(comp+0x14)=i==0?1301394:i==1?1301396:99000001;
        call(comp,0xD6C94F,0,0);call(comp,0xD6C976,0,1);
        comp[0xD4]=1;call(comp,0xD6C976,0xE2345678,1);comp[0xD4]=0;
        *(unsigned short *)(comp+0xD8)=0;call(comp,0xD6C976,0xE2345678,1);
        *(unsigned short *)(comp+0xD8)=2201;call(comp,0xD6C976,0xE2345678,1);
        *(unsigned short *)(comp+0xD8)=2007;
        call(comp,0xD6C975,0xE2345678,1);
    }
    check(originals==before+6);before=originals;
    {const void *foreign_table[0xA2]={0};foreign_table[0x284/4]=(const void *)0xD73AE0;
     *(const void ***)comp=foreign_table;call(comp,0xD6C976,0xE2345678,1);*(const void ***)comp=table;}
    *(int *)(comp+0x14)=157097;call(comp,0xD6C975,0xE2345678,1);call(NULL,0xD6C976,0xE2345678,1);'''
    assert s.count(old)==1;s=s.replace(old,new,1)
    (src/'RankInfoForeignStartupChecks.c').write_text(s,encoding='utf-8')
    original_checker=wb.HERE/'reputation_rankinfo_bootstrap_checks.py';s=original_checker.read_text(encoding='utf-8-sig')
    old="wb.HERE / 'runtime/Reputation/RankInfoForeignStartupChecks.c'";assert s.count(old)==1
    s=s.replace(old,"src / 'RankInfoForeignStartupChecks.c'",1)
    (out/'checks.py').write_text(s,encoding='utf-8')
    wb.dump_new(out/'SOURCE.json',dict(Parent=str(previous),ParentFiles=before,Source=str(src),
        Changes={p.name:wb.digest(p) for p in src.iterdir() if p.name not in before or wb.digest(p)!=before[p.name]},
        Producer=str(Path(__file__)),ProducerSha256=wb.digest(Path(__file__)),
        OriginalCheckerSha256=wb.digest(original_checker),OriginalFixtureSha256=wb.digest(fixture),
        ActualReceiverEvidence=str(wb.HERE/'runs/reputation-rankinfo-new-career-hold-20261203-b/RECEIVER.json')))
    print(json.dumps(dict(Status='ISOLATED_SELECTED_TEMPLATE_FIX_SOURCE',Source=str(src))))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);prepare(p.parse_args().output)
