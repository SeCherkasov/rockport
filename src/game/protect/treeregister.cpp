#include "game/protect/add_node.h"

#include "core/hook.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/statictrees.h"

namespace nfs::protect {

static_assert(sizeof(stl::ResultOf<stl::Node14Stl>) == 8);

__attribute__((force_align_arg_pointer))
void NFS_THISCALL AddNode(void*, unsigned key) {
    const stl::Node14Stl::Value value{key};
    stl::ResultOf<stl::Node14Stl> result;
    stl::protected_trees::RegisteredKeys()->InsertUnique<stl::Node14Stl>(&result, &value);
}

}  // namespace nfs::protect

NFS_BIND_CODE(0x005abf80, nfs::protect::AddNode);
NFS_DIAGNOSTIC_CODE(0x005abf80, nfs::protect::AddNode);
