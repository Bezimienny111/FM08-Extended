#pragma once
#include "Fm08UefaPickerTransport.h"
/* Source binding configured by the existing fresh-start installer BEFORE any
 * instruction patch. No independent attach/hotpatch/install entry point. */
int __cdecl fm08_uefa_picker_native_configure(void);
/* Same authenticated read-only binding for phase presentation consumers. */
int __cdecl fm08_uefa_picker_native_prepare(void *,const void *,fm08_uefa_picker_prepared *);
int __cdecl fm08_uefa_picker_native_prepare_stage(void *,const void *,fm08_uefa_picker_prepared *);
int __cdecl fm08_uefa_picker_native_check(void *,const fm08_uefa_picker_prepared *);
