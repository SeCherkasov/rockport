#pragma once

#include "platform/legacy_abi.h"

namespace nfs::net {
// Starts and stops the transport cleanup worker and dispatches its registered
// callbacks. Callbacks borrow their contexts and may change the table.
class TransportCleanupCallbacks {
public:
    __attribute__((naked, noipa)) static unsigned Register(void* callback, void* context);
    __attribute__((naked, noipa)) static unsigned Unregister(void* callback, void* context);
    __attribute__((force_align_arg_pointer, noipa)) static unsigned ReleaseListHold();
    __attribute__((naked, noipa)) static void Start(int priority);
    __attribute__((force_align_arg_pointer, noipa)) static unsigned RunWorker();
    __attribute__((force_align_arg_pointer, noipa)) static void Stop();
    static void Drain();
private:
    __attribute__((force_align_arg_pointer, noipa))
    static unsigned RegisterIncoming(const volatile unsigned* cells, unsigned incoming);
    __attribute__((force_align_arg_pointer, noipa))
    static unsigned UnregisterIncoming(const volatile unsigned* cells, unsigned incoming);
    __attribute__((regparm(1), force_align_arg_pointer, noipa))
    static void StartBorrowed(const volatile int* priority);
    __attribute__((force_align_arg_pointer, noipa))
    static unsigned NFS_PLATFORM_CALL ThreadEntry(void*);
    static bool TryEnter();
    static void InvokeRegistered();
    static unsigned Compact(unsigned slot, unsigned count);
    static void Leave();
};
}  // namespace nfs::net
