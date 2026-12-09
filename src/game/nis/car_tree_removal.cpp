#include "game/nis/nisactivity.h"

#include "core/original.h"

namespace nfs::stl { void NFS_THISCALL EraseSubtree_6efc40(void*, void*); }

namespace nfs::nis {
namespace {
using Word = unsigned __attribute__((may_alias));
using EraseSubtree = void NFS_THISCALL(void*, void*);
using EraseNode = volatile unsigned* NFS_THISCALL(
    NISCarTree*, volatile unsigned*, NISCarNode*);

void ClearNodesFrom(NISCarTree& tree, NISCarNode* sentinel) {
    NISCarNode* const root = sentinel->parent;
    Named<EraseSubtree>(&stl::EraseSubtree_6efc40)(&tree, root);
    NISCarNode* target = tree.head;
    target->parent = target;
    target = tree.head;
    // This target is captured before count=0, even if those fields alias.
    tree.count = 0u;
    target->left = target;
    target = tree.head;
    target->right = target;
}
}  // namespace

void NISCarTree::ClearNodes() {
    NISCarNode* const sentinel = head;
    ClearNodesFrom(*this, sentinel);
}

volatile unsigned* NISCarTree::RemoveRangeIncoming(
    volatile NISCarRangeArguments* arguments) {
    NISCarNode* const last = arguments->last;
    NISCarNode* first = arguments->first;
    NISCarNode* const sentinel = head;
    if (first == sentinel->left && last == sentinel) {
        ClearNodesFrom(*this, sentinel);
        NISCarNode* const currentHead = head;
        NISCarNode* const selected = currentHead->left;
        volatile unsigned* const result = arguments->result;
        *reinterpret_cast<volatile Word*>(result) = reinterpret_cast<unsigned>(selected);
        return result;
    }
    while (first != last) {
        NISCarNode* const dead = first;
        // Native snapshots the successor before Erase, without an iterator call.
        if (first->isNil == 0u) {
            NISCarNode* step = first->right;
            if (step->isNil == 0u) {
                first = step;
                for (NISCarNode* next = first->left; next->isNil == 0u;
                     next = first->left) {
                    first = next;
                }
            } else {
                step = first->parent;
                while (step->isNil == 0u && first == step->right) {
                    first = step;
                    step = step->parent;
                }
                first = step;
            }
        }
        // Erase writes its output through the physical incoming S8 cell.
        auto* const erased = reinterpret_cast<volatile unsigned*>(&arguments->first);
        CodeAt<EraseNode>(0x006fb250u)(this, erased, dead);
    }
    volatile unsigned* const result = arguments->result;
    *reinterpret_cast<volatile Word*>(result) = reinterpret_cast<unsigned>(first);
    return result;
}

volatile unsigned* NISCarTree::RemoveRange(volatile unsigned* result,
                                          NISCarNode* first,
                                          NISCarNode* last) {
    volatile NISCarRangeArguments outgoing{result, first, last};
    return RemoveRangeIncoming(&outgoing);
}
}  // namespace nfs::nis
