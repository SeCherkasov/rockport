#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::thread {

// A fixed-capacity registry with in-place storage for the platform lock.
struct __attribute__((may_alias)) ThreadHandleRegistry {
    void* volatile handles[16];
    unsigned char criticalSection[24];

    static ThreadHandleRegistry& Global();
    static unsigned HandleTlsSlot() { return ThreadLocalIndex(); }
    static int InitializeGlobal();
    static void ShutdownGlobal();
    static ThreadHandleRegistry* NFS_THISCALL Initialize(ThreadHandleRegistry*);
    static void NFS_THISCALL __attribute__((naked, noipa))
        CloseFinished(ThreadHandleRegistry*, unsigned force);
    static void NFS_THISCALL __attribute__((naked, noipa))
        Track(ThreadHandleRegistry*, void* handle, unsigned add);
    static int __attribute__((naked, noipa)) Publish(void* value, unsigned enable);
    static void NFS_THISCALL Shutdown(ThreadHandleRegistry*);

private:
    struct PublishArguments;
    static int __attribute__((noipa)) PublishIncoming(const PublishArguments*);

    static unsigned& ThreadLocalIndex() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return threadLocalIndex_;
#else
        return *reinterpret_cast<unsigned*>(0x0090d2c8u);
#endif
    }

    static unsigned threadLocalIndex_;
};
static_assert(offsetof(ThreadHandleRegistry, criticalSection) == 0x40);
static_assert(sizeof(ThreadHandleRegistry) == 0x58);

}  // namespace nfs::thread
