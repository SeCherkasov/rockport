#include "game/lua/bindings/binding_value_tree.h"
#include "core/hook.h"

namespace nfs::lua {

void NFS_THISCALL BindingValueTree::DestroyIncoming(void*, void* root) {
    DestroySubtree(static_cast<containers::OrderedTreeLinks*>(root));
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00619cb0, nfs::lua::BindingValueTree::DestroyIncoming);
NFS_DIAGNOSTIC_CODE(0x00619cb0, nfs::lua::BindingValueTree::DestroyIncoming);
