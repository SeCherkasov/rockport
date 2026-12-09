#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::sim {

// 0x006E89A0: thiscall, no stack words, bare RET; retains incoming ECX.
// Only ECX retention is part of this compatibility adapter.
void NFS_THISCALL SimTask_Link(void* self);
using SimTask_LinkFn = decltype(SimTask_Link);

// 0x006ECCD0: thiscall five words, RET20, full EAX=self; own FP peak1/net0.
void* NFS_THISCALL SimTask_SimTask(void* self, unsigned priority, float level,
                                 unsigned second, float rate, unsigned flags);
using SimTask_SimTaskFn = decltype(SimTask_SimTask);

// Intrusive timer task. The callback receives the task identifier and value.
struct __attribute__((may_alias)) SimTask {
    float period;
    void* receiver;
    float progress;
    unsigned priority;
    SimTask* previous;
    SimTask* next;
    unsigned flags;
    float accumulated;
    unsigned identifier;
    unsigned unk_24;

    static SimTask* ConstructEncoded(void* storage, unsigned priority, unsigned levelBits,
                                     unsigned receiverWord, unsigned rateBits, unsigned flags);
    // The native registration frames still pass the two retail debug words.
    static void IgnoreDebugLabel(void* task, const char* name);

    // Transport input words without touching x87 until the selected mode consumes them.
    void RunEncoded(unsigned amountBits, unsigned weightBits);
};
static_assert(sizeof(SimTask) == 0x28);
static_assert(offsetof(SimTask, receiver) == 4);
static_assert(offsetof(SimTask, progress) == 8);
static_assert(offsetof(SimTask, priority) == 0xc);
static_assert(offsetof(SimTask, previous) == 0x10);
static_assert(offsetof(SimTask, next) == 0x14);
static_assert(offsetof(SimTask, flags) == 0x18);
static_assert(offsetof(SimTask, accumulated) == 0x1c);
static_assert(offsetof(SimTask, identifier) == 0x20);

namespace detail {
// Consume an encoded float only at the original x87 comparison boundary.
unsigned short CompareTaskFloat(unsigned bits, const float& bound);
}

}  // namespace nfs::sim
