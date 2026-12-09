#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Owns allocation and bootstrap of the main interpreter state. Failed
// bootstrap tears down the partially initialized state and returns null.
class StateCreation {
public:
    static ValueStack* Create();

private:
    static void InitializeEmpty(ValueStack* state);
};

}  // namespace nfs::lua
