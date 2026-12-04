"""Model pristine first-world stock queries as one owned lifecycle state."""
import argparse,json,shutil
from pathlib import Path
import workbench as wb

def prepare(output):
    out=Path(output).resolve();assert not out.exists() and (wb.HERE/'runs').resolve() in out.parents
    previous=wb.HERE/'runs/reputation-rankinfo-template-fix-20261203-a/source'
    checks=wb.HERE/'runs/reputation-rankinfo-template-checks-20261203-a/RESULT.json'
    record=json.loads(checks.read_text(encoding='utf-8-sig'))
    assert all(wb.digest(Path(p))==h for p,h in record['InputPins'].items())
    out.mkdir();src=out/'source';src.mkdir()
    before={p.name:wb.digest(p) for p in previous.iterdir() if p.suffix in ('.c','.h')}
    for name in before:shutil.copyfile(previous/name,src/name)
    p=src/'ReputationRankInfoDispatch.c';s=p.read_text(encoding='utf-8-sig')
    def replace(old,new):
        nonlocal s
        assert s.count(old)==1,(old,s.count(old));s=s.replace(old,new,1)
    replace('''/* D6C930 primes native XML COMP templates before the UEFA owner
 * publishes anything. Hold a real fresh-world lease across that exact stock
 * call; selected UEFA requires its exact base vtable and zero stages.
 * Every later/closed lifecycle and ordinary getter still refuses. */''',
'''/* Native creation primes templates, sums their counts and initializes draws
 * before the first modern plan exists. That is one explicit COLD lifecycle,
 * not a caller-address exception. Retain stock semantics under a pristine
 * owner lease; no selected stages or modern counts are available yet. Any
 * started load/plan or previous publication closes this admission permanently. */''')
    s=s.replace('template_startup_warm','fresh_stock_query')
    replace('    unsigned int caller,unsigned char *value)','    unsigned char *value)')
    replace('    DWORD error=GetLastError(),last;int uid,done=0;const void *table;',
            '    DWORD error=GetLastError(),last;int uid,done=0,receiver_valid=0;const void *table;')
    replace('    if((caller!=0xD6C94F&&caller!=0xD6C976)||!receiver||!value','    if(!receiver||!value')
    old='''            uid=*(const int *)((const unsigned char *)receiver+0x14);
            table=*(const void *const *)receiver;
            if(uid>0&&table
                &&*(const void *const *)((const unsigned char *)table+0x284)==(const void *)0xD73AE0
                &&((uid!=1301394&&uid!=1301396&&uid!=99000001)
                    ||(table==native.competition_vtable&&!((const unsigned char *)receiver)[0xD4]
                        &&*(const unsigned short *)((const unsigned char *)receiver+0xD8)>=1900
                        &&*(const unsigned short *)((const unsigned char *)receiver+0xD8)<=2200))){'''
    new='''            /* A malformed receiver refuses after releasing the lease; native
             * getter exceptions still propagate unchanged outside this probe. */
            __try{
                uid=*(const int *)((const unsigned char *)receiver+0x14);
                table=*(const void *const *)receiver;
                receiver_valid=uid>0&&table
                    &&*(const void *const *)((const unsigned char *)table+0x284)==(const void *)0xD73AE0
                    &&((uid!=1301394&&uid!=1301396&&uid!=99000001)
                        ||(table==native.competition_vtable&&!((const unsigned char *)receiver)[0xD4]
                            &&*(const unsigned short *)((const unsigned char *)receiver+0xD8)>=1900
                            &&*(const unsigned short *)((const unsigned char *)receiver+0xD8)<=2200));
            }__except(EXCEPTION_EXECUTE_HANDLER){receiver_valid=0;}
            if(receiver_valid){'''
    replace(old,new)
    replace('fresh_stock_query(receiver,index,output,maximum,caller,&startup_value)',
            'fresh_stock_query(receiver,index,output,maximum,&startup_value)')
    p.write_text(s,encoding='utf-8')
    p=src/'RankInfoForeignStartupChecks.c';s=p.read_text(encoding='utf-8-sig')
    old='        call(comp,0xD6C975,0xE2345678,1);';assert s.count(old)==1
    s=s.replace(old,'        call(comp,0xD6C8DC,0,0);call(comp,0xD6C906,0,1);\n'
                    '        call(comp,0xD7BF68,0,1);call(comp,0x12345678,0,1);',1)
    old='    check(originals==before+6);before=originals;';assert s.count(old)==1
    s=s.replace(old,'    check(originals==before+18);before=originals;',1)
    old='    *(int *)(comp+0x14)=157097;call(comp,0xD6C975,0xE2345678,1);call(NULL,0xD6C976,0xE2345678,1);';assert s.count(old)==1
    s=s.replace(old,'    *(int *)(comp+0x14)=157097;call(comp,0xD6C975,0,1);before=originals;\n'
                    '    call(NULL,0xD6C976,0xE2345678,1);call((void *)1,0xD6C8DC,0xE2345678,1);',1)
    s=s.replace('PASS_FOREIGN_STARTUP_EXACT_WARMER_FRESH_LEASE_AND_CLOSED_LOAD',
                'PASS_COLD_STOCK_QUERY_ALL_CALLERS_FRESH_LEASE_AND_CLOSED_LOAD')
    p.write_text(s,encoding='utf-8')
    original_checker=wb.HERE/'reputation_rankinfo_bootstrap_checks.py';s=original_checker.read_text(encoding='utf-8-sig')
    old="wb.HERE / 'runtime/Reputation/RankInfoForeignStartupChecks.c'";assert s.count(old)==1
    s=s.replace(old,"src / 'RankInfoForeignStartupChecks.c'",1)
    (out/'checks.py').write_text(s,encoding='utf-8')
    wb.dump_new(out/'SOURCE.json',dict(Parent=str(previous),ParentFiles=before,Source=str(src),
        Changes={p.name:wb.digest(p) for p in src.iterdir() if p.name not in before or wb.digest(p)!=before[p.name]},
        Producer=str(Path(__file__)),ProducerSha256=wb.digest(Path(__file__)),OriginalCheckerSha256=wb.digest(original_checker),
        ActualReceiverEvidence=str(wb.HERE/'runs/reputation-rankinfo-new-career-hold-20261203-c/RECEIVER.json')))
    print(json.dumps(dict(Status='ISOLATED_COLD_QUERY_LIFECYCLE_SOURCE',Source=str(src))))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',required=True);prepare(p.parse_args().output)
