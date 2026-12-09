#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {
class BinaryMetamethodEvent {
public:
    static int __attribute__((naked, noipa)) Run(
        ValueStack* state, const Value* left, const Value* right,
        Value* destination, unsigned event);
};
}  // namespace nfs::lua
