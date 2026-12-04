#pragma once
// Configure only in the existing fresh-start installer, before any UI hook.
int __cdecl fm08_uefa_allocation_native_configure(void);
// Read-only shared world/load readiness gate for the related summary panel.
int __cdecl fm08_uefa_allocation_native_mode(void);
