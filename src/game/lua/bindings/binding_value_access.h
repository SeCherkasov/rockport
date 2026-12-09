#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Read script values used by native bindings. A userdata's payload names a
// box; the object pointer is the first word inside that box.
class BindingValueAccess {
public:
    static int Truth(ValueStack* state, int index);
    static void* Object(ValueStack* state, int index);

private:
    static Value* FindValue(ValueStack* state, int index);
};

} // namespace nfs::lua
