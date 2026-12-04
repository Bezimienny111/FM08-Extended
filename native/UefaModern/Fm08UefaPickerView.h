#pragma once

/* Presentation coordinates ONLY. This module performs no native-memory access,
 * patching, I/O, allocation, callback or mutation of sporting stage indices.
 * The caller must authenticate the exact modern competition and its stage keys
 * before use. No inferred classic/archive layout or stage-name UID fallback.
 * NOT yet connected to FM08's request/stream/echo/rules hooks. */
#define FM08_UEFA_PICKER_MAX 13
typedef struct {
    int native_stage;
    char key[5]; /* four XML key bytes plus terminator */
} fm08_uefa_picker_input;
typedef struct {
    int native_stage;
    int qualifying_round; /* 1..4, else0 */
    int path; /* 0 ordinary stage,1 champions,2 main/league path */
    int display_name_uid; /* presentation alias, NEVER write into native stage */
    int native_name_uid; /* required ORIGINAL sporting name, not display alias */
    char key[5];
} fm08_uefa_picker_row;
typedef struct {
    int competition_uid,count;
    fm08_uefa_picker_row rows[FM08_UEFA_PICKER_MAX];
} fm08_uefa_picker_view;

/* Build a chronological view of precisely the supplied ALLOCATED stages.
 * Unknown keys, duplicates, or a key bound to a different native stage refuse.
 * A partial initialization is supported; it never invents unallocated stages.
 * Failure leaves the entire caller output unchanged. Display aliases186..199
 * require the reviewed candidate NAME records in BOTH server/client tables and
 * localized labels. They are unavailable in frozen X45/S/T; a future native
 * adapter MUST verify their loading/type/index, not substitute original labels
 * silently or change names consumed by sporting/coefficient/financial code. */
int __cdecl fm08_uefa_picker_build(int competition_uid,
    const fm08_uefa_picker_input *stages,int count,fm08_uefa_picker_view *output);
/* Expected pinned XML identity for a native slot; does not claim an object is
 * allocated. Native binding must independently authenticate its layout/name. */
int __cdecl fm08_uefa_picker_slot(int competition_uid,int native_stage,
    fm08_uefa_picker_input *output);
/* Exact inverse coordinates; -1/default selection is deliberately not mapped.
 * Round coordinates are untouched: these XML stages contain one native round
 * each. The future stream adapter must separately validate its actual object.
 * Failure leaves output unchanged. */
int __cdecl fm08_uefa_picker_to_native(const fm08_uefa_picker_view *,int view_stage,int *native_stage);
int __cdecl fm08_uefa_picker_to_view(const fm08_uefa_picker_view *,int native_stage,int *view_stage);
