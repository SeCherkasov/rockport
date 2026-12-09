#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

class CallExecution {
public:
    // The result count is borrowed from the actual incoming cell after execution.
    static void __attribute__((naked, noipa)) Call(
        ValueStack* state, Value* function, int wanted);
    // Protected-execution callback; arguments points to a borrowed result count.
    static void __attribute__((optimize("no-optimize-sibling-calls"))) Resume(
        ValueStack* state, void* arguments);
};

}  // namespace nfs::lua
