#pragma once

namespace nfs::platform {
// Runs one operation with a cleanup that also participates in the game's
// native x86 unwind. Payload and callback ownership stay with the caller.
void RunWithRuntimeCleanup(void (*operation)(void*), void (*cleanup)(void*), void* payload);

// Reads the status from a native EXCEPTION_POINTERS record.
unsigned RuntimeExceptionCode(const void* exceptionPointers);

// Runs one operation under the game's native exception filter. The filter
// receives EXCEPTION_POINTERS and returns a native SEH decision. A selected
// handler ends the operation and returns through this boundary; no cleanup runs.
void RunWithRuntimeExceptionFilter(void (*operation)(void*),
                                   int (*filter)(void*), void* payload);
void RunWithRuntimeExceptionFilter(void (*operation)(void*),
                                   int (*filter)(void*, void*), void* payload);
}
