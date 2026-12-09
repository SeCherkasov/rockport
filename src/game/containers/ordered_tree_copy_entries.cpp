#include "game/containers/ordered_tree_copy.h"
#include "core/hook.h"

namespace nfs::containers {
OrderedTreeLinks* NFS_THISCALL OrderedTreeCopyEntries::CloneSubtree(
    OrderedTreeStorage* tree, OrderedTreeLinks* root, OrderedTreeLinks* parent) {
    return OrderedTreeCopy::CloneSubtree(tree, root, parent);
}

__attribute__((naked, noipa))
OrderedTreeStorage* NFS_THISCALL OrderedTreeCopyEntries::Construct(
    [[maybe_unused]] OrderedTreeStorage* tree,
    [[maybe_unused]] const OrderedTreeStorage* source) {
    // Borrow the original source cell before any compiler stack realignment.
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[construct]\n\t"
        "addl $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $4\n\t"
        :
        : [construct] "i"(&OrderedTreeCopy::ConstructFromIncoming)
        : "eax", "ecx", "edx", "memory");
}

OrderedTreeLinks* NFS_THISCALL OrderedTreeCopyEntries::Assign(
    OrderedTreeStorage* tree, const OrderedTreeStorage* source) {
    return OrderedTreeCopy::Assign(tree, source);
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x005f3ce0, nfs::containers::OrderedTreeCopyEntries::Construct);
NFS_DIAGNOSTIC_CODE(0x005f3ce0, nfs::containers::OrderedTreeCopyEntries::Construct);
NFS_BIND_CODE(0x005eabb0, nfs::containers::OrderedTreeCopyEntries::Assign);
NFS_DIAGNOSTIC_CODE(0x005eabb0, nfs::containers::OrderedTreeCopyEntries::Assign);

NFS_BIND_CODE(0x005e6e40, nfs::containers::OrderedTreeCopy::AllocateHead16);
NFS_DIAGNOSTIC_CODE(0x005e6e40, nfs::containers::OrderedTreeCopy::AllocateHead16);
NFS_BIND_CODE(0x005e7110, nfs::containers::OrderedTreeCopyEntries::CloneSubtree);
NFS_DIAGNOSTIC_CODE(0x005e7110, nfs::containers::OrderedTreeCopyEntries::CloneSubtree);
