#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {
class MetamethodInvocation {
public:
    static Value* ResolveCallable(ValueStack* state, Value* callable);
    static Value* __attribute__((naked, noipa)) InvokeBinary(ValueStack* state, const Value* method,
                             const Value* first, const Value* second);
};
}  // namespace nfs::lua
