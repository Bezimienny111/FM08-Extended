"""Review native XML award observations; never infers full policy/duplicate coverage.
File-only: no process access, conversion, payments or edits to source logs.
"""
import argparse
from collections import defaultdict
from datetime import datetime
import hashlib
import json
from pathlib import Path
import re

PATTERN=re.compile(r"UEFA XML cash observed endpoint(\d+) cup(\d+) season(\d+) stage(\d+) TEAM(\d+) amountBase(-?\d+) balanceBefore(-?\d+) balanceAfter(-?\d+) delta64(-?\d+) flags(\d+)/(\d+)/(\d+); native original only")
KEYS=("Endpoint","Cup","Season","Stage","TeamUID","AmountBase","BalanceBefore","BalanceAfter","Delta64","P3","P4","P5")


def review(log,output):
    body=log.read_bytes()
    if len(body)>64*1024*1024:
        raise ValueError("Bounded64MB diagnostic log required")
    rows=[];invalid=[];unsupported=[]
    for number,line in enumerate(body.decode("utf-8-sig").splitlines(),1):
        match=PATTERN.search(line)
        if match:
            row=dict(zip(KEYS,map(int,match.groups())));row["Line"]=number
            if row["Endpoint"] not in (1,2) or row["Cup"] not in (1301394,1301396,99000001) or not 1900<=row["Season"]<=2200 or row["TeamUID"]<=0 or not 0<row["AmountBase"]<=1000000000:
                raise ValueError("Unsupported cash record at line "+str(number))
            if row["Delta64"]!=row["BalanceAfter"]-row["BalanceBefore"]:
                raise ValueError("Logged delta differs from raw balances")
            expected=(row["BalanceBefore"]+row["AmountBase"]+2**31)%2**32-2**31
            row["NativeAdditionMatches"]=row["BalanceAfter"]==expected
            row["Signed32Wrap"]=expected!=row["BalanceBefore"]+row["AmountBase"]
            rows.append(row)
        elif "UEFA XML cash observed" in line:
            invalid.append(dict(Line=number,Text=line))
        elif "UEFA XML cash observation unavailable" in line or "UEFA XML cash unsupported observation refused" in line:
            unsupported.append(dict(Line=number,Text=line))
    groups=defaultdict(lambda:dict(Calls=0,AmountBase=0,BalanceDelta64=0,Mismatches=0,Signed32Wraps=0))
    for row in rows:
        g=groups[(row["Cup"],row["Season"],row["Endpoint"],row["Stage"])]
        g["Calls"]+=1;g["AmountBase"]+=row["AmountBase"];g["BalanceDelta64"]+=row["Delta64"]
        g["Mismatches"]+=not row["NativeAdditionMatches"];g["Signed32Wraps"]+=row["Signed32Wrap"]
    mismatches=[row for row in rows if not row["NativeAdditionMatches"]];wraps=[row for row in rows if row["Signed32Wrap"]]
    status="NO_NATIVE_XML_CASH_OBSERVATIONS_YET" if not rows else "ALL_OBSERVED_NATIVE_XML_CALLS_CREDIT_BALANCE_EXACTLY"
    if invalid or unsupported or mismatches or wraps:
        status="NATIVE_XML_CASH_OBSERVATIONS_REQUIRE_REVIEW"
    report=dict(Status=status,Log=str(log.resolve()),LogSha256=hashlib.sha256(body).hexdigest(),ObservedCalls=len(rows),
                Groups=[dict(Cup=k[0],Season=k[1],Endpoint=k[2],Stage=k[3],**v) for k,v in sorted(groups.items())],
                MalformedLines=invalid,UnsupportedObservations=unsupported,BalanceMismatches=mismatches,Signed32Wraps=wraps,
                Records=rows,SourceLogUnchanged=True,RemoteCalls=0,RemoteWrites=0,
                FullPremiumCoverageProved=False,NoDuplicatePayoutsProved=False,
                Limit="Only observed inner-call bank deltas. No native fixture/round identity in this log, so repeated same-team amounts are NOT automatically duplicates. Official-rate, eligibility, complete match/round coverage and save-load deduplication need separate evidence. Amounts are native base units, not display currency.")
    if hashlib.sha256(log.read_bytes()).hexdigest()!=report["LogSha256"]:
        raise ValueError("Log changed during file review; retry after stable snapshot")
    out=output/("xml-cash-log-review-"+datetime.now().strftime("%Y%m%d-%H%M%S-%f"));out.mkdir(parents=True)
    (out/"RESULT.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({k:v for k,v in report.items() if k!="Records"},indent=2));print(out)
    return out


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--log",type=Path,required=True);p.add_argument("--output",type=Path,required=True)
    a=p.parse_args();review(a.log,a.output)
