#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Only the frame fields read or written by the return transition are named.
struct __attribute__((may_alias)) ReturnFrame {
    Value* volatile base;
    Value* volatile top;
    unsigned volatile status;
    unsigned unk_0c;
    unsigned unk_10;
    unsigned volatile tailCalls;
};
static_assert(sizeof(ReturnFrame) == 0x18);
static_assert(offsetof(ReturnFrame, top) == 4);
static_assert(offsetof(ReturnFrame, status) == 8);
static_assert(offsetof(ReturnFrame, tailCalls) == 0x14);

// The remaining bytes are borrowed, uninitialized native hook scratch.
struct __attribute__((may_alias)) HookRecord {
    int event;
    unsigned char unk_04[0x10];
    int line;
    unsigned char unk_18[0x44];
    int frameIndex;
};
static_assert(sizeof(HookRecord) == 0x60);
static_assert(offsetof(HookRecord, line) == 0x14);
static_assert(offsetof(HookRecord, frameIndex) == 0x5c);
using DebugHook = void (*)(ValueStack*, HookRecord*);

class CallReturns {
public:
    // The hook replaces the actual incoming state word with its held target.
    static void InvokeHook(ValueStack* state, int event, int line);
    static Value* RunReturnHooks(ValueStack* state, Value* first);
    // wanted is read from its actual incoming cell after the return hooks.
    static void FinishCall(ValueStack* state, int wanted, Value* first);
};

}  // namespace nfs::lua
