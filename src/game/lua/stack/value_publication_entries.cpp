#include "game/lua/state/value_stack.h"
#include "core/hook.h"

namespace nfs::lua {
unsigned PushObject_60ae10(ValueStack* state, const Value* value) {
    return state->PushValue(value);
}

Value* Store_6112d0(ValueStack* state, int tableOnStack) {
    return state->StoreTopPair(tableOnStack != 0);
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x0060ae10, nfs::lua::PushObject_60ae10);
NFS_DIAGNOSTIC_CODE(0x0060ae10, nfs::lua::PushObject_60ae10);
NFS_BIND_CODE(0x006112d0, nfs::lua::Store_6112d0);
NFS_DIAGNOSTIC_CODE(0x006112d0, nfs::lua::Store_6112d0);
