#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Dispatches the VM's count/line hooks and publishes the resumed cursor.
class InstructionTracing final {
public:
    static void __attribute__((noipa)) Trace(ValueStack* state);
private:
    static void TraceLine(ValueStack* state);
};

}  // namespace nfs::lua
