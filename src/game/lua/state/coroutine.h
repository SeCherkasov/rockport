#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

class Coroutine {
public:
    static int __attribute__((naked, noipa)) Yield(ValueStack* state, int results);
    // Resume forwards the original incoming count cell to protected execution.
    static int __attribute__((naked, noipa)) Resume(ValueStack* state, int count);
    static int ReportResumeError(ValueStack* state, const char* message);
};

}  // namespace nfs::lua
