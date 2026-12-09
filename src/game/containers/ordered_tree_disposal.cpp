#include "game/containers/ordered_tree_disposal.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"

namespace nfs::stl {
void** NFS_THISCALL EraseRange_5f3c20(void*, void**, void*, void*);
void** NFS_THISCALL EraseRange_5fa300(void*, void**, void*, void*);
void** NFS_THISCALL EraseRange_61cc70(void*, void**, void*, void*);
}  // namespace nfs::stl

namespace nfs::containers {

void DestroyOrderedTreeStorage(OrderedTreeStorage* tree,
                               OrderedTreeRangeErase* erase,
                               unsigned sentinelBytes) {
    OrderedTreeLinks* const head = tree->head;
    void* erased = nullptr;
    erase(tree, &erased, head->left, head);

    // Erasure can replace the header. Release the current sentinel, then
    // publish the two empty storage words in their original order.
    OrderedTreeLinks* const sentinel = tree->head;
    if (sentinel != nullptr) {
        memory::FastMemFree(memory::kFastMem, sentinel, sentinelBytes, nullptr);
    }
    tree->head = nullptr;
    tree->size = 0;
}

// Keep each original native entry distinct while sharing the disposal policy.
// These entries accept the original four-byte-aligned thiscall frames.
void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_5f5510(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_5f3c20,
                              0x24);
}

void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_5f6850(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_5f3c20,
                              0x24);
}

void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_5f6b60(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_5f3c20,
                              0x24);
}

void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_5f7bd0(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_5f3c20,
                              0x24);
}

void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_5fa580(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_5fa300,
                              0x20);
}

void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_5fa700(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_5fa300,
                              0x20);
}

void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_5fa740(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_5fa300,
                              0x20);
}

void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_5fa8e0(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_5fa300,
                              0x20);
}

void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_61d4f0(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_61cc70,
                              0x24);
}

void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_61e400(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_61cc70,
                              0x24);
}

void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_61e710(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_61cc70,
                              0x24);
}

void NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf))
DestroyTree_61f550(OrderedTreeStorage* tree) {
    DestroyOrderedTreeStorage(tree, &stl::EraseRange_61cc70,
                              0x24);
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x005F5510, nfs::containers::DestroyTree_5f5510);
NFS_DIAGNOSTIC_CODE(0x005F5510, nfs::containers::DestroyTree_5f5510);
NFS_BIND_CODE(0x005F6850, nfs::containers::DestroyTree_5f6850);
NFS_DIAGNOSTIC_CODE(0x005F6850, nfs::containers::DestroyTree_5f6850);
NFS_BIND_CODE(0x005F6B60, nfs::containers::DestroyTree_5f6b60);
NFS_DIAGNOSTIC_CODE(0x005F6B60, nfs::containers::DestroyTree_5f6b60);
NFS_BIND_CODE(0x005F7BD0, nfs::containers::DestroyTree_5f7bd0);
NFS_DIAGNOSTIC_CODE(0x005F7BD0, nfs::containers::DestroyTree_5f7bd0);
NFS_BIND_CODE(0x005FA580, nfs::containers::DestroyTree_5fa580);
NFS_DIAGNOSTIC_CODE(0x005FA580, nfs::containers::DestroyTree_5fa580);
NFS_BIND_CODE(0x005FA700, nfs::containers::DestroyTree_5fa700);
NFS_DIAGNOSTIC_CODE(0x005FA700, nfs::containers::DestroyTree_5fa700);
NFS_BIND_CODE(0x005FA740, nfs::containers::DestroyTree_5fa740);
NFS_DIAGNOSTIC_CODE(0x005FA740, nfs::containers::DestroyTree_5fa740);
NFS_BIND_CODE(0x005FA8E0, nfs::containers::DestroyTree_5fa8e0);
NFS_DIAGNOSTIC_CODE(0x005FA8E0, nfs::containers::DestroyTree_5fa8e0);
NFS_BIND_CODE(0x0061D4F0, nfs::containers::DestroyTree_61d4f0);
NFS_DIAGNOSTIC_CODE(0x0061D4F0, nfs::containers::DestroyTree_61d4f0);
NFS_BIND_CODE(0x0061E400, nfs::containers::DestroyTree_61e400);
NFS_DIAGNOSTIC_CODE(0x0061E400, nfs::containers::DestroyTree_61e400);
NFS_BIND_CODE(0x0061E710, nfs::containers::DestroyTree_61e710);
NFS_DIAGNOSTIC_CODE(0x0061E710, nfs::containers::DestroyTree_61e710);
NFS_BIND_CODE(0x0061F550, nfs::containers::DestroyTree_61f550);
NFS_DIAGNOSTIC_CODE(0x0061F550, nfs::containers::DestroyTree_61f550);
