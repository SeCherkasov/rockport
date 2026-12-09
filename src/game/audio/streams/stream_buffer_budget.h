#pragma once
#include <cstddef>
#include "game/thread/system_mutex.h"

namespace nfs::audio {
// Borrowed STRM prefix through the file handle. Later header fields are unknown.
struct __attribute__((may_alias)) StreamBufferBudgetState {
    unsigned unk_00;
    thread::SystemMutex mutex;
    unsigned char unk_20[0x24];
    volatile unsigned state;
    unsigned unk_48;
    volatile unsigned priority;
    volatile unsigned lowWaterMark;
    volatile unsigned priorityPending;
    volatile unsigned bytesUsed;
    unsigned char unk_5c[0x128];
    volatile unsigned fileHandle;
};
static_assert(offsetof(StreamBufferBudgetState, mutex) == 4);
static_assert(offsetof(StreamBufferBudgetState, state) == 0x44);
static_assert(offsetof(StreamBufferBudgetState, priority) == 0x4c);
static_assert(offsetof(StreamBufferBudgetState, lowWaterMark) == 0x50);
static_assert(offsetof(StreamBufferBudgetState, priorityPending) == 0x54);
static_assert(offsetof(StreamBufferBudgetState, bytesUsed) == 0x58);
static_assert(offsetof(StreamBufferBudgetState, fileHandle) == 0x184);

struct StreamBufferBudget {
    // Count is read after Lock; the native front borrows the actual stack word.
    static unsigned Reclaim(StreamBufferBudgetState*, const volatile unsigned& bytes)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NativeEntry(unsigned bytes) __attribute__((naked, noipa));
};
} // namespace nfs::audio
