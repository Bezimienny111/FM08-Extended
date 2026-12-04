# Baseline loan return,owner transfer and new loan - 1 December 2026

Evidence:`FM08-Database-Workbench/runs/RETURN_TRANSFER_RELOAN_DELIVERY_20261201.json`.
The canonical mixed technical executor now supports14operations. New operation
`loan-return-transfer-loan` composes three explicit source-validated steps as ONE atomic action
on ONE existing PLAYER:remove its exact stored baseline loan,change the contracting owner while
preserving the existing contract,and append a distinct explicit-term loan to the final playing club.
The source event trace remains complete;no intermediate PERSON/contract is invented or imported.
This transforms a database SNAPSHOT;it does NOT schedule three future events inside a career.
The real transfer pilot remains deferred until the end of the winter window;no real fetch/import ran.

Inputs are the existing transfer-plus-loan fields(action_id,uid,expected_owner_uid,owner_target_uid,
target_uid,effective_date_fm,loan_record_uid,start_date_fm,end_date_fm,can_recall,squad_number,
wage_contribution,fee_to_buy_raw) PLUS expected_loan_record_index,expected_loan_uid,return_date_fm.
`target_uid` means BORROWER;`owner_target_uid` means the NEW CONTRACT OWNER. The owner and borrower
must differ;the borrower may be the previous owner(sale/loan-back). Dates require canonical explicit
FM strings and ordering:return<=transfer<=new loan start<=new loan end<=existing contract expiry.
Exact stored loan identity includes its original row index AND UID;legacy UID-1 is supported only
with that exact source PERSON/row. A NEW distinct loan UID is mandatory and collision-checked across
source/batch. Unknown recall/wage contribution/option/end terms are not filled with defaults.

movement_timeline.py retains source chronology and all original events,requires explicit mapping
of all THREE real event dates to FM dates,then proposes a single technical action. Missing dates,
terms,unsupported baseline/multiple loans,free-to-owned contracts,retirement/future conflicts and
ambiguous history remain review/refusal cases. A selected FM UID never approves operation terms.
General repeated-PERSON edits remain rejected;this is one explicit compound,not arbitrary ordering.

Implementation:movement_compound.py reuses existing return,transfer and loan preflights on COPIED
comparison state. batch_plan.py includes one uid/action and projected owner/playing/loan delta.
transfer_team_gate.py and native/MixedBatch.cs validate BOTH new owner and borrower as separately
recorded source-first/type0 targets. This is source evidence,not runtime senior eligibility proof.
Native writer removes returns BEFORE new additions so it cannot delete the newly appended loan.
It rebases surviving loan-update expected row ordinals after removal;the actual fixture removes
baseline row0 and updates source row1,verifying the shifted row belongs to the same PERSON/UID.
The native loan-term boundary now also refuses null/string/noninteger primitive terms.
Independent verify_mixed_fixture.py reconstructs expected owner,roster,exact loan terms/row order,
all protected PLAYER fields and raw PEOPLE byte deltas independently from the writer.

Actual newly compiled derived WorkbenchBatch SHA256
765a590bda27b2b7b329a5bca4b0f3662e5c0a26147b35869b31e732d961d959.
Paired24actions/14operations retain ALL prior22actions and add TWO source-bound synthetic cases:
UID143067 owner458->1139 with new borrower458;UID143118 owner452->1139 with new borrower915.
Both CLASSIC/EXT pass complete independent338421PLAYER readback,contract/roster/loan/future/
retirement/name/manager confidence checks.13destination references per branch;one PEOPLE/SERVER
read/write each. CLIENT/LANG bytes match the prior22-action regression exactly. No PERSON created.
Cases are technical fixtures under Workbench/runs,not changes to accepted sources or normal DBs.

51targeted tests PASS. Eight DIRECT FINAL-NATIVE bad requests refuse before native output creation:
wrong old-loan UID,return after transfer,new loan before transfer,new loan beyond source contract,
null recall,duplicate new-loan UID,owner==borrower(with coherent source destination proof),and
missing new-owner source proof. Sources41/40files,8legacy sources,16oldruntime roles+matrix and
USER45file SI copy are independently checked unchanged. No FM/process-memory/launcher/save access.
Initial test log naming nonexistent test_transfer_delta is preserved;the corrected six actual
modules produce the51passing tests. Initial RED tests demonstrated the missing compound.

Stage-label correction:the previous writer regression was accidentally put in B04 metadata.
B04 is editor/lookup GUI,so its earlier GUI scope is restored from the preserved snapshot.
Writer evidence belongs to A07/B06/B08;the historical reports/checkpoints remain intact.

Still pending:SI/newcareer acceptance of technical edits;baseline return/new-loan without an owner
change;free-to-owned contract creation with explicit terms;general repeated-PERSON/global identity
coverage;real source completeness and post-winter pilot;converted-source C07 and foreign source
classes;universal TEAM runtime/retention and exclusively-superleague D05 lifecycle/finance/save.
Full tooling goal ACTIVE. The earlier C06 private package remains separate and unchanged;await
user readiness without interrupting the career. No additional launcher/INI or EXE/LAA changes.
