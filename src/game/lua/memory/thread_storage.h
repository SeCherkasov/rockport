#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

struct __attribute__((may_alias)) CallFrame {
    Value* volatile base;
    Value* volatile top;
    unsigned volatile state;
    unsigned char unk_0c[0x0c];
};
static_assert(sizeof(CallFrame) == 0x18);

struct __attribute__((may_alias)) ThreadMemory {
    unsigned char unk_00[0x24];
    unsigned volatile allocatedBytes;
};
static_assert(offsetof(ThreadMemory, allocatedBytes) == 0x24);

struct StackInitialization {
    CallFrame* end;
    Value* frameTop;
};
static_assert(sizeof(StackInitialization) == 8);
static_assert(offsetof(StackInitialization, frameTop) == 4);

// Allocation-facing view of the interpreter. ValueStack remains the public
// value API; this owner handles the two arrays behind it and their accounting.
struct __attribute__((may_alias)) ThreadStorage {
    unsigned char unk_00[8];
    Value* volatile top;
    Value* volatile base;
    ThreadMemory* volatile shared;
    CallFrame* volatile current;
    Value* volatile lastValue;
    Value* volatile values;
    unsigned volatile valueCapacity;
    CallFrame* volatile endFrame;
    CallFrame* volatile frames;
    unsigned short volatile frameCapacity;
    unsigned short unk_2e;

    static ThreadStorage& Of(ValueStack* thread);
    StackInitialization InitializeStacks(ValueStack* parent);
    unsigned ReleaseStacks(ValueStack* parent);
    unsigned ReleaseThread(ValueStack* const volatile& parentCell);
};
static_assert(offsetof(ThreadStorage, top) == offsetof(ValueStack, top));
static_assert(offsetof(ThreadStorage, base) == offsetof(ValueStack, base));
static_assert(offsetof(ThreadStorage, shared) == offsetof(ValueStack, shared));
static_assert(offsetof(ThreadStorage, current) == 0x14);
static_assert(offsetof(ThreadStorage, lastValue) == 0x18);
static_assert(offsetof(ThreadStorage, values) == 0x1c);
static_assert(offsetof(ThreadStorage, valueCapacity) == 0x20);
static_assert(offsetof(ThreadStorage, endFrame) == 0x24);
static_assert(offsetof(ThreadStorage, frames) == 0x28);
static_assert(offsetof(ThreadStorage, frameCapacity) == 0x2c);
static_assert(sizeof(ThreadStorage) == 0x30);

}  // namespace nfs::lua
