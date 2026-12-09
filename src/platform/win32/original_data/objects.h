#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

// The i686 SDK's RTL_CRITICAL_SECTION (winnt.h), aliased to
// CRITICAL_SECTION in minwinbase.h. Original 0x007EC1A7/0x007EC1B2/
// 0x007EC1BD/0x007EC1C8 pass self+4 to the imported Win32 operations.
struct __attribute__((packed)) NfsCriticalSection32 {
    NfsPtr debug_info;
    int32_t lock_count;
    int32_t recursion_count;
    NfsPtr owning_thread;
    NfsPtr lock_semaphore;
    uint32_t spin_count;
};
static_assert(sizeof(NfsCriticalSection32) == 24);
static_assert(offsetof(NfsCriticalSection32, debug_info) == 0);
static_assert(offsetof(NfsCriticalSection32, lock_count) == 4);
static_assert(offsetof(NfsCriticalSection32, recursion_count) == 8);
static_assert(offsetof(NfsCriticalSection32, owning_thread) == 12);
static_assert(offsetof(NfsCriticalSection32, lock_semaphore) == 16);
static_assert(offsetof(NfsCriticalSection32, spin_count) == 20);

}  // namespace nfs::copy
