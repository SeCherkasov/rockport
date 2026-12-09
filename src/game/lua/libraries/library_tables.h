#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {
// Named registration tables shared by Lua library and game binding setup.
class LibraryTables final {
public:
    // Leaves the registry value on the stack; returns 1 only when created.
    static int CreateMetatable(ValueStack* state, const char* name);
    static Value* EnsureSelfIndexed(ValueStack* state, const char* name);
    // A null name denotes the globals themselves and pushes nothing.
    static void EnsureNamespace(ValueStack* state, const char* name);
};
}  // namespace nfs::lua
