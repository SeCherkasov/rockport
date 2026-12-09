#include "game/containers/ordered_tree_copy.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::containers {
namespace {
using RawWord = unsigned __attribute__((may_alias));
using RawByte = unsigned char __attribute__((may_alias));

struct Cloning {
    OrderedTreeStorage* tree;
    OrderedTreeLinks* source;
    OrderedTreeLinks* node;
    OrderedTreeLinks* answer;
    OrderedTreeLinks* left;
    bool armed;
};

void CloneChildren(void* payload) {
    auto& copy = *static_cast<Cloning*>(payload);
    copy.node->left = OrderedTreeCopy::CloneSubtree(copy.tree, copy.left, copy.node);
    OrderedTreeLinks* const right = copy.source->right;
    copy.node->right = OrderedTreeCopy::CloneSubtree(copy.tree, right, copy.node);
    copy.armed = false;
}

void ReleaseIncompleteClone(void* payload) {
    auto& copy = *static_cast<Cloning*>(payload);
    if (copy.armed) {
        copy.armed = false;
        OrderedTreeNode16::ReleaseSubtree(copy.answer);
    }
}
}  // namespace

OrderedTreeNode16* OrderedTreeCopy::AllocateHead16() {
    auto* const node = static_cast<OrderedTreeNode16*>(
        memory::FastMemAlloc(memory::kFastMem, sizeof(OrderedTreeNode16), nullptr));
    const unsigned address = reinterpret_cast<unsigned>(node);
    // Native helper tests each wrapped link address before its DWORD store.
    for (unsigned link = 0; link < sizeof(OrderedTreeLinks); link += sizeof(RawWord)) {
        const unsigned destination = address + link;
        if (destination != 0) {
            *reinterpret_cast<volatile RawWord*>(destination) = 0;
        }
    }
    *reinterpret_cast<volatile RawByte*>(address + offsetof(OrderedTreeNode16, color)) = 1;
    *reinterpret_cast<volatile RawByte*>(address + offsetof(OrderedTreeNode16, isEnd)) = 0;
    return node;
}

OrderedTreeLinks* OrderedTreeCopy::CloneSubtree(OrderedTreeStorage* tree,
    OrderedTreeLinks* root, OrderedTreeLinks* parent) {
    OrderedTreeLinks* answer = tree->head;
    auto* const source = reinterpret_cast<OrderedTreeNode16*>(root);
    if (source->isEnd != 0) {
        return answer;
    }
    OrderedTreeLinks* const head = tree->head;
    const unsigned char color = source->color;
    auto* const node = reinterpret_cast<OrderedTreeLinks*>(OrderedTreeNode16::Purchase(
        head, parent, head, &source->value, color));
    if (reinterpret_cast<OrderedTreeNode16*>(answer)->isEnd != 0) {
        answer = node;
    }
    OrderedTreeLinks* const left = root->left;
    // Native state0 starts after node purchase, answer selection and left read.
    Cloning copy{tree, root, node, answer, left, true};
    platform::RunWithRuntimeCleanup(CloneChildren, ReleaseIncompleteClone, &copy);
    return answer;
}
}  // namespace nfs::containers
