# FM08 LAA and reported out-of-memory shutdown - 1 December 2026

User reported that FM closed with a low-RAM message. Read-only inspection of the EXACT active
runtime/game/fm.exe confirms PE32/I386,COFF Characteristics0x010F,IMAGE_FILE_LARGE_ADDRESS_AWARE
clear. File SHA256157f484be2ead4ab27006d1002c2c666a7228197b88b14c8d026e76f31b1d62d matches
the original workspace EXE. Current owner created a NEW process17168 after previous owner exited
12:38:26Z;new process measurements do not reconstruct the failed process peak.
The current x64 Windows snapshot had67060768KiB physical memory,45008992KiB free.

Microsoft documents2GB user virtual address space for a 32-bit process without LAA on x64,
4GB with LAA:https://learn.microsoft.com/en-us/windows/win32/memory/memory-limits-for-windows-releases
This is address space,not a promise to allocate4GB or proof of a leak. The non-LAA ceiling is a
plausible explanation for the reported in-game OOM;the exact failed allocation/fragmentation/peak
has not been captured. Earlier annual-money-hold-20261130 already recorded non-LAA and1.645GB
private bytes for a DIFFERENT process11944;do not present that historical sample as this crash.

Memory-only candidate changes one byte at file0x11E,Characteristics0x010F->0x012F;
SHA256be53bc6f1cf4473b4e750581392b206ed017d2c7be27d1635188a89d7c5d4e11.
NO candidate executable was written or launched. Existing alternate supported32046hash is not
this LAA candidate. Current UEFA owner/package/reader/save identity checks pin157f;manual EXE
replacement alone would be refused. Do not remove guards or silently rewrite paid world/game
bindings. A future separate exact LAA variant needs reviewed canonical-versus-raw identity,
existing-save compatibility and high-bit pointer/allocation checks plus an FM test. It is not
delivered/approved by this diagnostic. Current EXE,process memory,career and DB are unchanged.
Evidence:FM08-Database-Workbench/runs/fm-laa-readonly-20261201-a/RESULT.json.


## Read-only follow-up 20261201T131632Z

Same running PID17168 and exact157f EXE remain non-LAA (COFF0x010F). Later sample: working set1298554880 bytes,private1314955264 bytes,virtual size1744617472 bytes. This is a sample of the restarted process,not the failed allocation or peak of the earlier crash. No EXE/process/save changes. Evidence:FM08-Database-Workbench/runs/fm-laa-followup-20261201T131632Z/RESULT.json.
