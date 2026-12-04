"""Isolate the observed foreign COMP startup warmer; leave historical pins intact."""
import argparse, json, os, shutil, subprocess
from pathlib import Path
import workbench as wb
import runtime_pair_checks as build


def load(p):
    return json.loads(Path(p).read_text(encoding='utf-8-sig'))


def prepare(output):
    out = Path(output).resolve()
    assert not out.exists() and (wb.HERE / 'runs').resolve() in out.parents
    parent = wb.HERE / 'runs/reputation-rankinfo-hookup-native-20261203-d'
    record = load(parent / 'BUILD.json')
    assert wb.digest(parent / 'Fm08UefaDraw.dll') == record['CandidateNativeSha256'] == 'a11696743a96a9ecc5cbba55d3dacd3307561e941f40f001e94efbffaf67e4dd'
    assert all(wb.digest(Path(p)) == h for p, h in record['InputPins'].items())
    source = wb.ROOT / 'FmLauncher/native/ClubReputationObserver/AnnualRankInfo'
    out.mkdir()
    src = out / 'source'
    src.mkdir()
    original = {p.name: wb.digest(p) for p in source.iterdir() if p.suffix in ('.c', '.h')}
    for name in original:
        shutil.copyfile(source / name, src / name)

    def edit(name, old, new):
        p = src / name
        text = p.read_text(encoding='utf-8-sig')
        assert text.count(old) == 1, (name, old)
        p.write_text(text.replace(old, new, 1), encoding='utf-8')

    edit('ReputationRankInfoOwner.c',
         'int __cdecl fm08_reputation_rankinfo_owner_enter_unpublished(fm08_reputation_rankinfo_owner *o,fm08_reputation_rankinfo_lease *out)\n{',
         'static int enter_unpublished(fm08_reputation_rankinfo_owner *o,fm08_reputation_rankinfo_lease *out,int fresh)\n{')
    edit('ReputationRankInfoOwner.c',
         '    if(o->phase==1||o->phase==2||o->phase==4){result=0;goto done;}',
         '    if(fresh&&(o->phase||o->epoch||o->token||o->pending_epoch||o->pending_annual||o->pending_thread\n'
         '        ||o->highest_epoch||o->years||o->publication))goto done;\n'
         '    if(o->phase==1||o->phase==2||o->phase==4){result=0;goto done;}')
    edit('ReputationRankInfoOwner.c',
         'int __cdecl fm08_reputation_rankinfo_owner_check_unpublished(',
         'int __cdecl fm08_reputation_rankinfo_owner_enter_unpublished(fm08_reputation_rankinfo_owner *o,fm08_reputation_rankinfo_lease *out)\n'
         '{return enter_unpublished(o,out,0);}\n'
         'int __cdecl fm08_reputation_rankinfo_owner_enter_fresh(fm08_reputation_rankinfo_owner *o,fm08_reputation_rankinfo_lease *out)\n'
         '{return enter_unpublished(o,out,1);}\n'
         'int __cdecl fm08_reputation_rankinfo_owner_check_unpublished(')
    edit('ReputationRankInfoOwner.h',
         'int __cdecl fm08_reputation_rankinfo_owner_check_unpublished(',
         '/* Foreign stock warmer only: never published, loaded, retired or draining. */\n'
         'int __cdecl fm08_reputation_rankinfo_owner_enter_fresh(fm08_reputation_rankinfo_owner *,fm08_reputation_rankinfo_lease *);\n'
         'int __cdecl fm08_reputation_rankinfo_owner_check_unpublished(')
    edit('ReputationRankInfoNative.c',
         '        if(!f.mode)return -1;',
         '        if(!f.mode){\n'
         '            const count_header fresh={1,sizeof *a->control};\n'
         '            const load_header cold={5,FM08_UEFA_MODERN_LOAD_BYTES};\n'
         '            /* An observed stock template warmer runs before the first UEFA book.\n'
         '             * This mode grants NO ordinary reads or mutations; Dispatch must\n'
         '             * acquire a pristine-owner lease before reading a foreign COMP. */\n'
         '            if(token&&!memcmp(&h,&fresh,sizeof h)&&!memcmp(&l,&cold,sizeof l))f.mode=4;\n'
         '            else return -1;\n'
         '        }')
    edit('ReputationRankInfoNative.c',
         '    memcpy(&after,a->control,sizeof after);',
         '    if(f.mode==4&&memcmp(&l,a->load,sizeof l))return -1;\n'
         '    memcpy(&after,a->control,sizeof after);')
    edit('ReputationRankInfoDispatch.c',
         'unsigned char __cdecl fm08_reputation_rankinfo_dispatch_with_caller(',
         '''/* D6C930 primes unrelated native COMP templates before the UEFA owner
 * publishes anything. Hold a real fresh-world lease across that exact stock
 * call; selected UEFA receivers and every later/closed lifecycle still refuse. */
static int foreign_startup_warm(const void *receiver,int index,void *output,signed char *maximum,
    unsigned int caller,unsigned char *value)
{
    fm08_reputation_rankinfo_gate_frame before={0},after={0};fm08_reputation_rankinfo_lease pin={0};
    DWORD error=GetLastError(),last;int uid,done=0;const void *table;
    if((caller!=0xD6C94F&&caller!=0xD6C976)||!receiver||!value
        ||native.frame(native.context,&before)!=1||before.mode!=4
        ||fm08_reputation_rankinfo_owner_enter_fresh(native.owner,&pin)!=1){SetLastError(error);return 0;}
    __try{
        if(native.frame(native.context,&after)==1&&after.mode==4&&after.token==before.token
            &&fm08_reputation_rankinfo_owner_check_unpublished(native.owner,&pin)==1){
            uid=*(const int *)((const unsigned char *)receiver+0x14);
            table=*(const void *const *)receiver;
            if(uid>0&&uid!=1301394&&uid!=1301396&&uid!=99000001&&table
                &&*(const void *const *)((const unsigned char *)table+0x284)==(const void *)0xD73AE0){
                SetLastError(error);*value=native.original(receiver,NULL,index,output,maximum);done=1;
            }
        }
    }__finally{
        last=GetLastError();
        if(fm08_reputation_rankinfo_owner_release(native.owner,pin.lease)!=1){SetLastError(last);held();}
        SetLastError(last);
    }
    if(!done)SetLastError(error);return done;
}
unsigned char __cdecl fm08_reputation_rankinfo_dispatch_with_caller(''')
    edit('ReputationRankInfoDispatch.c',
         '    DWORD error=GetLastError();int result;',
         '    DWORD error=GetLastError();int result;unsigned char startup_value;')
    edit('ReputationRankInfoDispatch.c',
         '    /* Unsupported native indices also must not bypass a closed load/teardown',
         '    if(foreign_startup_warm(receiver,index,output,maximum,caller,&startup_value))return startup_value;\n'
         '    /* Unsupported native indices also must not bypass a closed load/teardown')
    changed = {n: wb.digest(src / n) for n in original if wb.digest(src / n) != original[n]}
    assert set(changed) == {'ReputationRankInfoOwner.c','ReputationRankInfoOwner.h','ReputationRankInfoNative.c','ReputationRankInfoDispatch.c'}
    wb.dump_new(out / 'SOURCE.json', dict(Original=original, Candidate=changed, ParentBuild=str(parent / 'BUILD.json'),
                                         ObservedHold=str(wb.HERE / 'runs/reputation-rankinfo-new-career-hold-20261203-a/RESULT.json')))
    print(json.dumps(dict(Status='ISOLATED_SOURCE_ONLY', Source=str(src), Changed=list(changed))))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output', type=Path, required=True)
    prepare(p.parse_args().output)
