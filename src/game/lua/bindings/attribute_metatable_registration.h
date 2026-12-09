#pragma once

#include "core/original.h"
#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// Installs the scalar/array access policy for the two attribute userdata kinds.
class AttributeMetatableRegistration final {
public:
    static void NFS_STDCALL Register(ValueStack* state);
};

} // namespace nfs::lua
