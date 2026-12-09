#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {
class MetamethodLookup {
public:
    static Value* __attribute__((naked, noipa)) FindEvent(
        ValueStack* state, const Value* value, unsigned event);
};
}  // namespace nfs::lua
