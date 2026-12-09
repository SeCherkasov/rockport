#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Stack-facing metatable and Lua-closure environment operations.
class ObjectAssociations {
public:
    // Assign the registry-named metatable to the object below the temporary key.
    // Returns the final top after dropping that key, as the native entry does.
    static Value* __attribute__((noipa, force_align_arg_pointer))
        SetNamedMetatable(ValueStack* state, const char* name);
    static int __attribute__((naked, noipa)) PushMetatable(ValueStack* state, int index);
    // The native entry leaves the copied payload in EAX.
    static unsigned __attribute__((naked, noipa)) PushEnvironment(ValueStack* state, int index);
    static int __attribute__((naked, noipa)) SetMetatable(ValueStack* state, int index);
    static int __attribute__((naked, noipa)) SetEnvironment(ValueStack* state, int index);
};

}  // namespace nfs::lua
