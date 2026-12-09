#include "game/containers/ordered_tree_cursor.h"

#include "core/hook.h"

namespace nfs::containers {

static_assert(offsetof(OrderedTreeLinks, left) == 0);
static_assert(offsetof(OrderedTreeLinks, parent) == 4);
static_assert(offsetof(OrderedTreeLinks, right) == 8);
static_assert(sizeof(OrderedTreeLinks) == 12);

void* OrderedTreeCursor::CurrentValue() const volatile {
    void* const node = current;
    // Return the borrowed payload address, including the native unsigned wrap.
    // No value word is loaded, and no end/null case is introduced.
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(node) +
                                   sizeof(OrderedTreeLinks));
}

namespace {

template<unsigned Identity>
void* NFS_THISCALL __attribute__((no_icf, force_align_arg_pointer,
                                 optimize("no-optimize-sibling-calls")))
CurrentTreeValue(OrderedTreeCursor* cursor) {
    return cursor->CurrentValue();
}

}  // namespace
}  // namespace nfs::containers

NFS_BIND_CODE(0x005942d0, nfs::containers::CurrentTreeValue<0x005942d0>);
NFS_DIAGNOSTIC_CODE(0x005942d0, nfs::containers::CurrentTreeValue<0x005942d0>);
NFS_BIND_CODE(0x005942e0, nfs::containers::CurrentTreeValue<0x005942e0>);
NFS_DIAGNOSTIC_CODE(0x005942e0, nfs::containers::CurrentTreeValue<0x005942e0>);
