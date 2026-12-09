#include "game/containers/ordered_tree_copy.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// ConstructTree, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005E6E40: allocates a tree head node; cdecl, no arguments (ecx is
// loaded by the caller but never read).

// 0x005F7D00, 50 bytes. Tree constructor for the tree at +0x4: a fresh
// head node from 0x005E6E40 goes to +0x8, is marked nil (+0xF) and linked
// to itself (+0x4, +0x0, +0x8, each through the re-read head), and the size
// +0xC is cleared. Answers self. Thiscall, bare `ret`.
void* NFS_THISCALL ConstructTree_5f7d00(void* self) {
    void* const tree = static_cast<unsigned char*>(self) + 0x4;
    void* const head = ::nfs::containers::OrderedTreeCopy::AllocateHead16();
    At<void*>(tree, 0x4u) = head;
    At<unsigned char>(head, 0xfu) = 1;
    At<void*>(At<void*>(tree, 0x4u), 0x4u) = At<void*>(tree, 0x4u);
    At<void*>(At<void*>(tree, 0x4u), 0x0u) = At<void*>(tree, 0x4u);
    At<void*>(At<void*>(tree, 0x4u), 0x8u) = At<void*>(tree, 0x4u);
    At<unsigned>(tree, 0x8u) = 0;
    return self;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f7d00, nfs::race::ConstructTree_5f7d00);
NFS_DIAGNOSTIC_CODE(0x005f7d00, nfs::race::ConstructTree_5f7d00);
