#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

class CallPreparation {
public:
    // A Lua call opens a frame and returns null; a native call returns its first result.
    static Value* Open(ValueStack* state, Value* function);
    static void AdjustArguments(int fixed, Value* base, ValueStack* state);
};

}  // namespace nfs::lua
