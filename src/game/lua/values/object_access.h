#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Checked extraction of the object represented by a script-stack value.
class ObjectAccess {
public:
    static void* NativeFunction(ValueStack* state, int index);
    static void* UserDataPointer(ValueStack* state, int index);
    static unsigned UserDataSize(ValueStack* state, int index);
    static ValueStack* Thread(ValueStack* state, int index);
    static void* __attribute__((naked, noipa)) Identity(ValueStack* state, int index);
};

}  // namespace nfs::lua
