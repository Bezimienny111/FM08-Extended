#include <windows.h>

// Owned-test seam at a real call after generation changes and before the large
// restore buffer is cleared. Production builds compile the original C directly.
DWORD WINAPI fm08_owned_begin_thread(void);
#define GetCurrentThreadId fm08_owned_begin_thread
#include "Fm08UefaPrivateLoad4.c"
