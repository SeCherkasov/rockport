#include "game/containers/ordered_tree_cursor.h"
#include "game/containers/ordered_tree.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/protect/add_node.h"
#include "game/stl/trees/statictrees.h"

namespace nfs::protect {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using BuildReachFn = void NFS_THISCALL(void*, void*, void*);
using OpenViewFn = void NFS_THISCALL(void*, void*);

}  // namespace

// ---------------------------------------------------------------------------
// 0x005ABFE0, 354 bytes, thiscall with one stack word and `ret 0x4`; the object
// is spilled and never read, and what the body uses is the address of the
// argument slot, not the value in it.
//
// Settles one pending delta. Two lists are asked in turn whether they still
// reach their end -- the first through the singleton at 0x005ABD70, the second
// through the one at 0x005ABBC0 -- and a node is only taken from the second.
//
// A node that has not been settled yet (+0x30 zero) has its target at +0x24
// rewritten from the amount at +0x20, in the manner its +0x18 names: zero
// replaces, one adds, two subtracts, and anything else leaves the target alone;
// the node is then marked settled. A node already settled hands the argument to
// 0x005ABF80 with a fresh zero byte instead.
void NFS_THISCALL ApplyPendingDelta_5abfe0(void* self, void* subject) {
    static_cast<void>(self);

    containers::OrderedTreeCursor reach;
    CodeAt<BuildReachFn>(0x0059c410u)(stl::protected_trees::RegisteredKeys(), &reach, &subject);
    const auto* const end = stl::protected_trees::RegisteredKeys()->End();
    if (!reach.At(end)) {
        return;
    }

    ::nfs::containers::OrderedTreeCursor walk;
    CodeAt<BuildReachFn>(0x0059c330u)(stl::protected_trees::NodeTables(), &walk, &subject);
    const auto* const walkEnd = stl::protected_trees::NodeTables()->End();
    if (walk.At(walkEnd)) {
        return;
    }

    void* const held = walk.CurrentValue();
    void* view[2];
    ::nfs::CodeAt<OpenViewFn>(0x005790c0u)(view, held);
    void* const node = view[1];

    if (At<unsigned>(node, 0x30) == 0u) {
        const unsigned kind = At<unsigned>(node, 0x18);
        if (kind == 0u) {
            At<unsigned>(At<void*>(node, 0x24), 0x0) = At<unsigned>(node, 0x20);
        } else if (kind == 1u) {
            At<unsigned>(At<void*>(node, 0x24), 0x0) =
                At<unsigned>(At<void*>(node, 0x24), 0x0) +
                At<unsigned>(node, 0x20);
        } else if (kind == 2u) {
            At<unsigned>(At<void*>(node, 0x24), 0x0) =
                At<unsigned>(At<void*>(node, 0x24), 0x0) -
                At<unsigned>(node, 0x20);
        }
        At<unsigned>(node, 0x30) = 1u;
    } else {
        unsigned char settled = 0u;
        AddNode(&settled, reinterpret_cast<unsigned>(subject));
    }
}

}  // namespace nfs::protect

NFS_BIND_CODE(0x005abfe0, nfs::protect::ApplyPendingDelta_5abfe0);
NFS_DIAGNOSTIC_CODE(0x005abfe0, nfs::protect::ApplyPendingDelta_5abfe0);
