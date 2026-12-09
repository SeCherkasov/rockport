#pragma once

#include "game/lua/memory/function_prototype.h"
#include "game/lua/memory/thread_storage.h"

namespace nfs::lua {

// Only the frame index is owned here. Other debug-info operations fill the
// preceding bytes of the existing 0x60-byte scratch record.
struct __attribute__((may_alias)) DebugFrameLocation {
    unsigned char unk_00[0x5c];
    int frameIndex;
};
struct __attribute__((may_alias)) ValueSlotRange {
    const Value* volatile begin;
    const Value* volatile end;
};
static_assert(offsetof(DebugFrameLocation, frameIndex) == 0x5c);
static_assert(sizeof(DebugFrameLocation) == 0x60);
static_assert(offsetof(ValueSlotRange, end) == 4);
static_assert(sizeof(ValueSlotRange) == 8);

class CallInspection {
public:
    static int __attribute__((naked, noipa)) FindFrame(
        ValueStack* state, int level, DebugFrameLocation* location);
    static FunctionPrototype* ActivePrototype(const CallFrame* frame);
    static int HasValidReturn(const FunctionPrototype* prototype);
    static int HasOpenResult(const FunctionPrototype* prototype, int instruction);
    static int IsOperandValid(const FunctionPrototype* prototype, int operand);
    static unsigned LastInstruction(FunctionPrototype* prototype);
    static const char* ConstantText(const FunctionPrototype* prototype, int operand);
    static int ContainsSlot(const ValueSlotRange* range, const Value* slot);
};

}  // namespace nfs::lua
