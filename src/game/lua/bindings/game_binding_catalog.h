#pragma once

#include "core/original.h"

namespace nfs::lua {
struct ValueStack;

// Installs the ordered game procedure namespaces and class properties into
// one held Lua state. The legacy bindery object is not read by this operation.
class GameBindingCatalog final {
public:
    static void NFS_THISCALL Register(void* bindery, ValueStack* state);
};

} // namespace nfs::lua
