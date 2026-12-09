#pragma once
#include <cstddef>
#include "platform/win32/original_data/objects.h"

namespace nfs::thread {
struct RuntimeLockEntry {
    copy::NfsCriticalSection32* section;
    unsigned kind;
};
static_assert(sizeof(RuntimeLockEntry) == 8);
static_assert(offsetof(RuntimeLockEntry, section) == 0);
static_assert(offsetof(RuntimeLockEntry, kind) == 4);

class ThreadRuntimeLocks {
public:
    static int Initialize();
    static void Shutdown();
    static int Ensure(int index);
    static void Lock(int index);
    static void Unlock(int index);
    static int InitializeSection(void* section, unsigned spin);
};
}  // namespace nfs::thread
