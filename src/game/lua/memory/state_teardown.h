#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

class StateTeardown {
public:
    static void Destroy(ValueStack* state);
};

}  // namespace nfs::lua
