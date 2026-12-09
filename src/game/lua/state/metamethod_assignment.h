#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {
// Invocation of a callable __newindex method with subject, key and value.
class MetamethodAssignment final {
public:
    static void __attribute__((noipa)) Assign(ValueStack* state, const Value* method,
        const Value* subject, const Value* key, const Value* value);
private:
    static void PrepareArguments(ValueStack* state, const Value* method,
        const Value* subject, const Value* key, const Value* value);
    static void MakeRoom(ValueStack* state);
    static void Invoke(ValueStack* state);
};
}  // namespace nfs::lua
