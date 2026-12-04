"""Isolated qualifier XML/EFA checks. Creates new evidence, never installs it."""
from pathlib import Path
import copy
import datetime as dt
import hashlib
import json
import sys
import xml.etree.ElementTree as E

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "FmLauncher/native/UefaModern"))
import prepare_resources as resource


def main():
    research = ROOT / "FmLauncher/data/research/UEFA_MODERN_PORT_20261117"
    source = Path((research / "ACTIVE_RESOURCES.txt").read_text(encoding="utf-8-sig").strip())
    xmls = {uid: (source / Path(member).name).read_bytes() for uid, member in zip(resource.UIDS, resource.MEMBERS)}
    before = {str(source / Path(member).name): hashlib.sha256(content).hexdigest()
              for member, content in zip(resource.MEMBERS, xmls.values())}
    shape = [42,10,24,106]
    nodes, flows = resource.qualifying_layout(shape)
    year = int(E.fromstring(xmls[resource.UIDS[0]]).find("integer[@id='year']").get("value"))
    groups = [0,1,2,3,1,2,3,0,1,2,2,3,0,1,2,3,1,2,3]
    calendar, money = {}, {}
    for i, group in enumerate(groups):
        first = dt.date(year,7,10) + dt.timedelta(days=14*group + (0 if i < 7 else 2))
        calendar[i] = dict(Draw=(first-dt.timedelta(days=6)).isoformat(),
                           Legs=[first.isoformat(),(first+dt.timedelta(days=7)).isoformat()])
        money[i] = dict(Currency="euro",Appearance=0,Winner=0,Loser=0,
                        Decision="OWNED_RESOURCE_FIXTURE_NOT_APPROVED_GAMEPLAY_MONEY")
    checks = []

    def check(ok, message):
        if not ok: raise AssertionError(message)
        checks.append(message)

    def refused(action, message):
        try: action()
        except (ValueError, TypeError): checks.append(message); return
        raise AssertionError(message)

    check([n["Teams"] for n in nodes[:19]] == [28,24,12,10,4,8,4,12,18,14,12,24,52,86,52,38,12,8,10],
          "Fixed reference shape has the independently enumerated19 native round sizes")
    result = resource.append_qualifying_chain(xmls,shape,calendar,money)
    trees = {uid:E.fromstring(content) for uid,content in result.items()}
    check([len(t.findall("list[@id='stages']/record")) for t in trees.values()] == [13,11,13],
          "All three resources contain complete phase/KO and7/5/7 qualifier stages")
    for n in nodes[:19]:
        stage = trees[n["Uid"]].find(f"list[@id='stages']/record[@index='{n['Index']}']")
        check(stage is not None and stage.get("id") == n["Id"],"Native node/index identity preserved: " + str(n["Node"]))
        got = {(x.get("stage"),int(x.get("comp",n["Uid"]))) for x in stage.findall("list[@id='requirements']/record")}
        expected = {(nodes[s]["Id"],nodes[s]["Uid"]) for s,_,target,_ in flows if target == n["Node"]}
        check(got == expected,"Actual native same/cross-cup feeder requirements: " + str(n["Node"]))
        round = stage.find("list[@id='rounds']/record")
        check(round.find("integer[@id='number_legs']").get("value") == "2"
              and round.find("integer[@id='number_teams']").get("value") == str(n["Teams"])
              and round.find("record[@id='date']/flags[@id='match_rules']").get("value") == ""
              and round.find("record[@id='date_2']/flags[@id='match_rules']").get("value") == "extra_time, pen",
              "Two legs with last-leg ET/pens, no away-goal rule: " + str(n["Node"]))
    for uid, tree in trees.items():
        dates = tree.findall("list[@id='fixture_dates']/record")
        keys = [(int(x.get("year")),resource.MONTHS.index(x.get("month")),int(x.get("day_of_month")),int(x.get("time","0"))) for x in dates]
        check(keys == sorted(keys) and len({tuple(sorted(x.attrib.items())) for x in dates}) == len(dates),
              "No unordered or repeated shared calendar rows: " + str(uid))
        check(tree.find("list[@id='stages']/record[@index='0']/list[@id='requirements']") is None,
              "Frozen first-season phase is not statically blocked by absent qualifiers: " + str(uid))
    bad = copy.deepcopy(calendar);bad[13] = dict(Draw=f"{year}-07-14",Legs=[f"{year}-07-15",f"{year}-07-22"])
    refused(lambda: resource.append_qualifying_chain(xmls,shape,bad,money),"Refuse cross-cup target before feeder finishes")
    badmoney = copy.deepcopy(money);badmoney[18]["Loser"] = -1
    refused(lambda: resource.append_qualifying_chain(xmls,shape,calendar,badmoney),"Refuse invalid explicit qualifier payment")
    refused(lambda: resource.append_qualifying_chain({resource.UIDS[0]:xmls[resource.UIDS[0]]},shape,calendar,money),"Refuse partial one-cup compilation")
    refused(lambda: resource.append_qualifying_chain(result,shape,calendar,money),"Refuse accidental second qualifier append")
    refused(lambda: resource.qualifying_layout([42,7,24,106]),"Refuse unsupported access shape")
    output = research / ("qualifier-resource-checks-" + dt.datetime.now().strftime("%Y%m%d-%H%M%S%f"))
    output.mkdir(exist_ok=False)
    archive = ROOT / "data/updates/update-802/data/comps.efa"
    manifest = resource.build_private_archive(ROOT,archive,result,output/"full",qualifying_shape=shape)
    check(manifest["QualifyingXmlStagesPerCup"] == [7,5,7],"Copied EFA readback has all19 qualifier stages")
    sparse = [42,8,24,106]
    sparse_xmls = resource.append_qualifying_chain(xmls,sparse,calendar,money)
    sparse_result = resource.build_private_archive(ROOT,archive,sparse_xmls,output/"empty-node",qualifying_shape=sparse)
    check(sparse_result["QualifyingXmlStagesPerCup"] == [6,5,7],"Zero-team node is omitted without reindexing later rounds")
    partial = dict(result); tree = E.fromstring(partial[resource.UIDS[1]])
    stages = tree.find("list[@id='stages']");stages.remove(stages[-1]);partial[resource.UIDS[1]] = E.tostring(tree)
    refused(lambda: resource.build_private_archive(ROOT,archive,partial,output/"refused",qualifying_shape=shape),"Archive refuses partial qualifying cup")
    check(not (output/"refused").exists(),"Rejected scope creates no partial archive")
    check(all(hashlib.sha256(Path(path).read_bytes()).hexdigest() == digest for path,digest in before.items()),"All previous phase resource files preserved")
    report = dict(Status="PASS_XML_EFA_COMPILATION_NOT_GAMEPLAY_OR_INSTALL",Checks=len(checks),Assertions=checks,
                  Shape=shape,NativeStageCounts=[13,11,13],SourceResources=before,
                  CompilerSha256=hashlib.sha256(Path(resource.__file__).read_bytes()).hexdigest(),
                  QualifyingDisplay="Legacy round labels30/31/32 or149/150; last qualifier6 avoids LP playoff21 collision; modern aliases pending",
                  Pending=["real annual input/rollover hook","native annual stage/calendar gameplay verification","new phase managed calendar publication","full financial book integration"],
                  Installed=False,DatabaseWrites=False,GameAccess=False)
    (output/"RESULT.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(f"PASS {len(checks)} qualifying XML/archive checks; no FM or database changes\n{output}")


if __name__ == "__main__": main()
