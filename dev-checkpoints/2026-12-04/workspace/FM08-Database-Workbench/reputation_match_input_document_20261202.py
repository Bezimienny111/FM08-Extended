"""Record the bounded original-match input proof;do not touch FM or packages."""
import json,shutil
from pathlib import Path
import workbench as wb

def main():
    run=wb.HERE/'runs/reputation-match-input-delivery-20261202-a';run.mkdir(exist_ok=False)
    proof=wb.HERE/'runs/reputation-match-reputation-input-20261202-a/RESULT.json'
    result=json.loads(proof.read_text(encoding='utf-8'))
    assert result['Checks']['checks']==83627 and result['Checks']['cases']==20902 and result['Checks']['failures']==0
    assert all(wb.digest(Path(p))==h for p,h in result['InputPins'].items())
    card='''## Match-side reputation input proved outside FM - 2 December2026

Original 6D8D20 home slice6D90E7..6D9155 and away6D91BD..6D9237 run in owned x86 storage with exact original D8FE80 TEAM getter and402E90 first-team getter. Only original relative CALL addresses are relocated;the final club-list callback returns an owned first-team object. 20,902cases/83,627checks PASS:all reputations0..10000 for each first-team side,plus signed-short edge cases for types1/2 and parent values. For TEAM.type0,match-side+28 receives TEAM+70 exactly. Nonzero types use max(own reputation,trunc(parent-first-team reputation/4));signed truncation and the original branch/callback multiplicity are verified. Only side+28 differs from the poisoned side image;both TEAM images remain exact. No RNG or FM call/write.

Static exact-PE consumer slices separately bind GAME_MATCH6D4E40 calls to B54570 at6D4E99/6D4EA4. B54570 reads both match sides+28 atB5460C/B54611 and compares a difference1750. Together with the already pinned GAME_MATCH+14 quick callback, this establishes a direct reputation input to quick-simulation calculations,not merely indirect virtual-player strength. It does NOT replay the complete simulator,prove the mode/lineup of a specific completed fixture,or attribute its score solely to reputation. No simulator/reputation/source values were changed.

Evidence:runs/reputation-match-reputation-input-20261202-a/{RESULT,RAW}.json,checks.log;reputation_match_input_checks.py and MatchReputationInputChecks.c. Initial consumer-slice boundary mistake refused BEFORE output/native execution and is retained under reputation-match-input-preflight-refusal-20261202-a;corrected boundaries were independently disassembled from original function entries. Existing virtual-materialization arithmetic820088checks and roster/quick-routing17208checks remain scoped;no stale rotating-cache CA assigned.

Current goal ACTIVE/incomplete. ProtectedF788credits and second actual completedseason1004credits are already verified;G save remains PENDING at last filesystem check. Do not infer this latest F user reply confirms G. FM25464/launcher8976 remain unchanged;QueryTrace sibling is prepared but NOT opened. Await protected/matchedG then explicit user closure before any new diagnostic process. Five annual root-count metadata corrections and actual production lifecycle/hold integration remain pending;no old-career migration or global reputation clamp.

'''
    documents=['UEFA_REPUTATION_VIRTUAL_STRENGTH_20261202.md','ENGINE_MAP.md']
    paths=[]
    for name in documents:
        a=wb.ROOT/'FmLauncher/documentation'/name;b=wb.ROOT/'documentation'/name
        assert a.read_bytes()==b.read_bytes(),'Mirror differs before update: '+name
        paths.extend((a,b))
    paths.extend((wb.ROOT/'AGENTS.md',wb.ROOT/'wznowienie.md'))
    before={}
    for path in paths:
        relative=path.relative_to(wb.ROOT);copy=run/'before'/relative;copy.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(path,copy)
        before[str(relative)]=wb.digest(path)
    for path in paths:path.write_bytes(card.encode('utf-8')+path.read_bytes())
    for name in documents:assert (wb.ROOT/'FmLauncher/documentation'/name).read_bytes()==(wb.ROOT/'documentation'/name).read_bytes()
    wb.dump_new(run/'DELIVERY.json',dict(Status='PASS_ORIGINAL_MATCH_REPUTATION_INPUT_DOCUMENTED_NOT_LIVE_MATCH_REPLAY',ProofSha256=wb.digest(proof),Before=before,After={str(p.relative_to(wb.ROOT)):wb.digest(p) for p in paths},GameWrites=0,PackageChanges=0,NewGameProcesses=0))
    print(json.dumps(dict(Status='PASS',Cases=20902,Checks=83627,MirrorsExact=True,GameWrites=0)))

if __name__=='__main__':main()
