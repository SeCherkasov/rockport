#include "game/stl/trees/statictrees.h"

#include "core/hook.h"
#include "game/containers/ordered_tree_construction.h"
#include "game/runtime/exit_registry.h"
#include "game/stl/legacy/nodetraits.h"

#include <cstddef>

namespace nfs::stl::protected_trees {
namespace {

using Teardown = void();

template <typename Value>
struct StaticTree {
    Tree<Value> tree;
    volatile unsigned guard;
};
using SettlementTree = StaticTree<Words<1>>;
using KeyTree = StaticTree<Words<0>>;
static_assert(sizeof(SettlementTree) == 16);
static_assert(sizeof(KeyTree) == 16);
static_assert(offsetof(SettlementTree, tree) == 0);
static_assert(offsetof(KeyTree, tree) == 0);
static_assert(offsetof(SettlementTree, guard) == sizeof(containers::OrderedTreeStorage));
static_assert(offsetof(KeyTree, guard) == sizeof(containers::OrderedTreeStorage));
static_assert(offsetof(Tree<Words<1>>, head) == offsetof(containers::OrderedTreeStorage, head));
static_assert(offsetof(Tree<Words<0>>, head) == offsetof(containers::OrderedTreeStorage, head));
static_assert(offsetof(Tree<Words<1>>, size) == offsetof(containers::OrderedTreeStorage, size));
static_assert(offsetof(Tree<Words<0>>, size) == offsetof(containers::OrderedTreeStorage, size));

constinit SettlementTree nodeTables{};
constinit SettlementTree pendingSettlements{};
constinit SettlementTree pendingUnsettlements{};
constinit KeyTree registeredKeys{};

template <typename Value>
Tree<Value>* OpenTree(StaticTree<Value>& entry,
                      const containers::OrderedTreeConstructionPolicy& policy,
                      Teardown* teardown) {
    // Reentrant callers observe the guard before sentinel allocation.
    const auto* const guardByte = reinterpret_cast<const volatile unsigned char*>(&entry.guard);
    if ((*guardByte & 1u) == 0) {
        entry.guard = entry.guard | 1u;
        reinterpret_cast<containers::OrderedTreeStorage&>(entry.tree).ConstructEmpty(policy);
        ::nfs::runtime::ExitRegistry::RegisterAtExit(teardown);
    }
    return &entry.tree;
}

}  // namespace

// Exit callbacks use the existing tree without reopening it.
__attribute__((force_align_arg_pointer))
void ReleaseNodeTables() {
    nodeTables.tree.Release<Node18Stl>();
}
__attribute__((force_align_arg_pointer))
void ReleasePendingSettlements() {
    pendingSettlements.tree.Release<Node18Stl>();
}
__attribute__((force_align_arg_pointer))
void ReleasePendingUnsettlements() {
    pendingUnsettlements.tree.Release<Node18Stl>();
}
__attribute__((force_align_arg_pointer))
void ReleaseRegisteredKeys() {
    registeredKeys.tree.Release<Node14Stl>();
}

__attribute__((force_align_arg_pointer))
Tree<Words<1>>* NodeTables() {
    return OpenTree(nodeTables, {&containers::AllocateSentinel_594520, 0x15}, &ReleaseNodeTables);
}
__attribute__((force_align_arg_pointer))
Tree<Words<1>>* PendingSettlements() {
    return OpenTree(pendingSettlements, {&containers::AllocateSentinel_594570, 0x15},
                    &ReleasePendingSettlements);
}
__attribute__((force_align_arg_pointer))
Tree<Words<1>>* PendingUnsettlements() {
    return OpenTree(pendingUnsettlements, {&containers::AllocateSentinel_594570, 0x15},
                    &ReleasePendingUnsettlements);
}
__attribute__((force_align_arg_pointer))
Tree<Words<0>>* RegisteredKeys() {
    return OpenTree(registeredKeys, {&containers::AllocateSentinel_5945c0, 0x11},
                    &ReleaseRegisteredKeys);
}

}  // namespace nfs::stl::protected_trees

NFS_BIND_CODE(0x005abbc0, nfs::stl::protected_trees::NodeTables);
NFS_DIAGNOSTIC_CODE(0x005abbc0, nfs::stl::protected_trees::NodeTables);
NFS_BIND_CODE(0x005abc50, nfs::stl::protected_trees::PendingSettlements);
NFS_DIAGNOSTIC_CODE(0x005abc50, nfs::stl::protected_trees::PendingSettlements);
NFS_BIND_CODE(0x005abce0, nfs::stl::protected_trees::PendingUnsettlements);
NFS_DIAGNOSTIC_CODE(0x005abce0, nfs::stl::protected_trees::PendingUnsettlements);
NFS_BIND_CODE(0x005abd70, nfs::stl::protected_trees::RegisteredKeys);
NFS_DIAGNOSTIC_CODE(0x005abd70, nfs::stl::protected_trees::RegisteredKeys);
NFS_BIND_CODE(0x0088e4e0, nfs::stl::protected_trees::ReleaseRegisteredKeys);
NFS_DIAGNOSTIC_CODE(0x0088e4e0, nfs::stl::protected_trees::ReleaseRegisteredKeys);
NFS_BIND_CODE(0x0088e4f0, nfs::stl::protected_trees::ReleasePendingUnsettlements);
NFS_DIAGNOSTIC_CODE(0x0088e4f0, nfs::stl::protected_trees::ReleasePendingUnsettlements);
NFS_BIND_CODE(0x0088e500, nfs::stl::protected_trees::ReleasePendingSettlements);
NFS_DIAGNOSTIC_CODE(0x0088e500, nfs::stl::protected_trees::ReleasePendingSettlements);
NFS_BIND_CODE(0x0088e510, nfs::stl::protected_trees::ReleaseNodeTables);
NFS_DIAGNOSTIC_CODE(0x0088e510, nfs::stl::protected_trees::ReleaseNodeTables);
