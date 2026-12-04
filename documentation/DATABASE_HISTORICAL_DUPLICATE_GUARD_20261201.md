# Historical duplicate decisions in the database tools

The canonical UID queue and mixed planner use135 approved historical PLAYER pairs.134 pairs have confirmed identities in both own X54 sources. One pair remains blocked pending native NAME diagnosis. The policy prevents later updates from reselecting a rejected duplicate;it does not retire players,change contracts or modify a career.

## Approved decisions and source binding

The registry combines129 reviewed A/B pairs,the separately approved Wiktor Biedrzycki pair,the four later Olmo/Zabarnyi/Muniz/Danso decisions and Kevin. The original bulk review CSV and JSON must match the hashes in the user approval. A candidate row alone is insufficient;its parent receipt must approve the unchanged list and direction. Sources copied from E:/FMKopie retain their original paths and checksums. No real Transfermarkt mapping is inferred from a name or source URL.

The adapter pins all six receipt inputs. duplicate_decisions.py binds the normalized decisions to two exact native source inventories and current PLAYER identity fields. Historical DOB values and Kevin's approved names are checked where provided. A foreign lineage cannot inherit these UID decisions. A changed own source requires reviewed rebinding.

## The unresolved pair

Johan Arath Yilmaz,pair83,has keepUID41001663 and rejectedUID41005499. Both current rows carry REVIEW_MISSING_NAME_REFS. Their historical direction is retained,but both endpoints are HISTORICAL_IDENTITY_REVIEW and cannot be selected or edited through the canonical PLAYER planner,including retirement. This is a deny-only review state,not acceptance of an inferred first name.

## Queue and batch operation

Use uid_queue.py prepare/resolve,identity_registry.py reuse and batch_plan.py prepare/check through their existing entry points. The active config/duplicate_decisions.json contains all270 endpoints. The queue GUI labels retained,rejected and held profiles. It never substitutes the retained UID automatically.134 confirmed rejected profiles refuse selection and non-retirement PLAYER edits. A new explicit retirement may reaffirm a confirmed old decision. CLUB and manager namespaces remain separate.

Regenerate old queues/plans when policy or code pins change. Preserve previous reports;never rewrite pins to force acceptance. Registry outputs must stay outside protected native sources;the receipt-normalization report must use a new Workbench/runs path.

```powershell
python -X utf8 -B FM08-Database-Workbench/history_receipts.py --four <four-pair-approval.json> --aggregate-plan <approved-plan.json> --aggregate-user <user-decisions.jsonl> --review-csv <review.csv> --review-json <review.json> --kevin <Kevin-APPROVAL.json> --output <NEW-Workbench-runs-report.json>

python -X utf8 -B FM08-Database-Workbench/duplicate_decisions.py --approval <normalized-report.json> --classic-index <current-classic-player-index.sqlite> --ext-index <current-ext-player-index.sqlite> --lineage <explicit-lineage> --output <NEW-registry.json>
```

Review the new registry and its source/held states before updating the active configuration. Other receipt shapes require explicit adapters;do not relabel an unapproved candidate list as approved. Do not turn all retired people into duplicates.

## Verification and remaining scope

46 targeted tests cover receipt changes,swapped directions,source/identity changes,queue and registry replay,GUI labels and refusal,entity namespaces and output protection. Actual current X54/EXT queues refuse all135 rejected assignments each;134 retained UIDs each are explicitly selected with operation_status NOT_APPROVED.

The current135 policy accepts the exact previously executed26-action native input. Earlier independent readback of all338421PLAYERs per branch and byte-identical fourDAT results is reused;the writer was not rerun for this upstream registry expansion. Native sources,the six external inputs and the running FM are unchanged by this tooling delivery.

Remaining scope includes native NAME diagnosis for pair83,other entity registries,TM decision revisions,globalPERSON/CREATE and standalone native/legacy helpers. SI,new careers and production acceptance are separate gates. Evidence:FM08-Database-Workbench/runs/HISTORICAL_DUPLICATE_IMPORT_DELIVERY_20261201.json.
