#include "game/containers/ordered_tree_copy.h"
#include "game/memory/legacy/memory.h"

namespace nfs::containers {
__attribute__((noipa))
OrderedTreeNode16* OrderedTreeNode16::PurchaseFromIncoming(
    volatile OrderedTreeNodePurchase* arguments) {
    auto* const node = static_cast<OrderedTreeNode16*>(
        memory::FastMemAlloc(memory::kFastMem, sizeof(OrderedTreeNode16), nullptr));
    if (node != nullptr) {
        OrderedTreeLinks* const left = arguments->left;
        OrderedTreeLinks* const parent = arguments->parent;
        node->links.left = left;
        OrderedTreeLinks* const right = arguments->right;
        node->links.parent = parent;
        const volatile unsigned short* const value = arguments->value;
        node->links.right = right;
        const unsigned short heldValue = *value;
        const unsigned char color = arguments->color;
        node->value = heldValue;
        node->color = color;
        node->isEnd = 0;
    }
    return node;
}

OrderedTreeNode16* OrderedTreeNode16::Purchase(OrderedTreeLinks* left,
    OrderedTreeLinks* parent, OrderedTreeLinks* right,
    const volatile unsigned short* value, unsigned char color) {
    OrderedTreeNodePurchase arguments{left, parent, right, value, color, {}};
    return PurchaseFromIncoming(&arguments);
}

__attribute__((noipa))
void OrderedTreeNode16::ReleaseSubtree(OrderedTreeLinks* root) {
    auto* node = reinterpret_cast<OrderedTreeNode16*>(root);
    while (node->isEnd == 0) {
        ReleaseSubtree(node->links.right);
        auto* const dead = node;
        node = reinterpret_cast<OrderedTreeNode16*>(node->links.left);
        if (dead != nullptr) {
            memory::PoolFree(dead, sizeof(OrderedTreeNode16), nullptr);
        }
    }
}
}  // namespace nfs::containers
