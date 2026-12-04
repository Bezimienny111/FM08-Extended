# Correcting a PLAYER identity mapping

Use an explicit revision when a previously chosen external playerID points to the wrong FM PLAYER UID. This edits the tools' identity registry only. It does not change a player,contract,loan or career.

## Prepare the correction

Preserve the previous queue and registry. Prepare a fresh queue for the current source,then use uid_queue.py resolve to explicitly select the replacement UID. Do not edit the existing selected_profile JSON or rewrite its hashes. A replay from another registry is insufficient for a correction. Ordinary identity_registry.py collect continues to refuse mapping conflicts.

The old mapped UID must still have the same native identity in the new source. If names or birth dates changed,review that difference before proceeding. New UIDs must have confirmed native NAME references and pass the historical duplicate and unresolved identity guards. A UID already assigned to another external identity refuses.

## Write a new registry version

```powershell
python -X utf8 -B FM08-Database-Workbench/identity_registry.py revise --registry <previous-registry.json> --queue <fresh-explicitly-resolved-queue.json> --tm-id <external-player-id> --expected-uid <old-UID> --uid <new-UID> --actor <actual-decision-source> --reason <explicit-reason> --evidence <decision-evidence-file> --output <NEW-registry.json>
```

Use the actual decision source;technical fixture actors are not user approval. The command checks the old mapping exactly before replacing it. The new version preserves both complete entries,the decision actor/reason/time,the evidence hash,the source queue and previous registry hashes. Unrelated mappings remain exact. Existing output files are never overwritten.

Use the corrected registry for later reuse commands. Multiple selected actions of the same external identity receive the corrected mapping when replayed into a fresh queue. Old queues remain historical versions. Collecting additional unchanged mappings preserves revision history.

## Shared input and output checks

Queue validation requires an explicit action/UID/event decision receipt for each selected profile. It also checks native name references,historical rejected/held profiles and pending cross-branch identity reviews. Queue and registry commands cannot create output JSON/CSV files inside their protected native source. Registry reuse checks this before creating its replay CSV. Foreign entity namespaces,lineages and reverse-UID collisions refuse.

## Verified scope

54tests cover revision/reuse/history,input conflicts,native identities,duplicate guards and all six queue/registry output paths. Actual CLI checks used both full X54 player indexes with synthetic external IDs;no real mapping or transfer was approved. Both134selected historical queues remain valid.

Full validation of the same5000-action fixture measured2.69s before and0.32s after indexing receipts and reading review config once per call. Source checks remained enabled and both versions rejected a forged decision. This measures the tool validator,not FM or total import time.

Other entity registries,globalPERSON/CREATE,directlegacy routing,SI/FM/production acceptance remain separate work. Evidence:FM08-Database-Workbench/runs/IDENTITY_REGISTRY_REVISION_DELIVERY_20261201.json.
