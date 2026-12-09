#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Executes the current Lua frame. A null reply denotes a yield or a failed
// VM kind check; otherwise it is the first result before CallReturns moves it.
class BytecodeExecution {
public:
    static Value* Run(ValueStack* state);
};

}  // namespace nfs::lua
