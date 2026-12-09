#pragma once

#include "game/lua/memory/thread_storage.h"

namespace nfs::lua {

class DebugExecution {
public:
    static int InstructionIndex(CallFrame* frame);
    static int CurrentLine(CallFrame* frame);
    static void InitializeHookPositions(ValueStack* state);
    static int __attribute__((naked, noipa)) SetHook(
        ValueStack* state, void* handler, int mask, int period);
    static unsigned HookMask(const ValueStack* state);
};

}  // namespace nfs::lua
