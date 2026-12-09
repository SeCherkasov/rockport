#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Tables owned by the registry under a light-userdata identity.
class RegistryObjectTables final {
public:
    // Leaves one table on the value stack and returns its current stack slot.
    static Value* __attribute__((noipa, optimize("no-optimize-sibling-calls")))
        Push(ValueStack* state, const void* identity);

private:
    static Value* __attribute__((noipa)) PushHeld(
        ValueStack* state, const void* identity, Value* first);
    static const Value* Find(ValueStack* state, const Value* registry,
                             const Value* key);
    static Value* Publish(ValueStack* state, const void* identity);
};

}  // namespace nfs::lua
