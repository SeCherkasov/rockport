#include "game/containers/ordered_tree_copy.h"
#include "core/hook.h"

namespace nfs::containers {
__attribute__((naked, noipa))
OrderedTreeNode16* NFS_STDCALL OrderedTreeNodeEntries::Purchase(
    [[maybe_unused]] OrderedTreeLinks* left,
    [[maybe_unused]] OrderedTreeLinks* parent,
    [[maybe_unused]] OrderedTreeLinks* right,
    [[maybe_unused]] const volatile unsigned short* value,
    [[maybe_unused]] unsigned char color) {
    // The allocator may change the original five incoming argument cells.
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[purchase]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret $20\n\t"
        :
        : [purchase] "i"(&OrderedTreeNode16::PurchaseFromIncoming)
        : "eax", "ecx", "edx", "memory");
}

void NFS_THISCALL OrderedTreeNodeEntries::ReleaseSubtree(
    [[maybe_unused]] OrderedTreeStorage* tree, OrderedTreeLinks* root) {
    OrderedTreeNode16::ReleaseSubtree(root);
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x0041c630, nfs::containers::OrderedTreeNodeEntries::Purchase);
NFS_DIAGNOSTIC_CODE(0x0041c630, nfs::containers::OrderedTreeNodeEntries::Purchase);
NFS_BIND_CODE(0x005e67e0, nfs::containers::OrderedTreeNodeEntries::Purchase);
NFS_DIAGNOSTIC_CODE(0x005e67e0, nfs::containers::OrderedTreeNodeEntries::Purchase);
NFS_BIND_CODE(0x00771b40, nfs::containers::OrderedTreeNodeEntries::Purchase);
NFS_DIAGNOSTIC_CODE(0x00771b40, nfs::containers::OrderedTreeNodeEntries::Purchase);
NFS_BIND_CODE(0x005e7090, nfs::containers::OrderedTreeNodeEntries::ReleaseSubtree);
NFS_DIAGNOSTIC_CODE(0x005e7090, nfs::containers::OrderedTreeNodeEntries::ReleaseSubtree);
