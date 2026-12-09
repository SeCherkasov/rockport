#include "game/containers/ordered_tree_copy.h"
#include "game/stl/legacy/nodetraits.h"
#include "platform/runtime_cleanup.h"


namespace nfs::containers {
namespace {
bool IsEnd(OrderedTreeLinks* node) {
    return reinterpret_cast<OrderedTreeNode16*>(node)->isEnd != 0;
}

struct Construction {
    OrderedTreeStorage* tree;
    const OrderedTreeStorage* source;
    bool armed;
};

void CopyIntoHead(void* payload) {
    auto& context = *static_cast<Construction*>(payload);
    OrderedTreeCopy::Assign(context.tree, context.source);
    context.armed = false;
}

void ReleaseIncompleteTree(void* payload) {
    auto& context = *static_cast<Construction*>(payload);
    if (context.armed) {
        context.armed = false;
        stl::Tidy<stl::Node10>(
            reinterpret_cast<stl::TreeOf<stl::Node10>*>(context.tree));
    }
}
}  // namespace

OrderedTreeStorage* OrderedTreeCopy::ConstructFromIncoming(
    OrderedTreeStorage* tree, const OrderedTreeStorage* volatile* original) {
    auto* const allocated = reinterpret_cast<OrderedTreeLinks*>(AllocateHead16());
    tree->head = allocated;
    reinterpret_cast<OrderedTreeNode16*>(allocated)->isEnd = 1;
    OrderedTreeLinks* head = tree->head;
    head->parent = head;
    head = tree->head;
    head->left = head;
    head = tree->head;
    head->right = head;
    const OrderedTreeStorage* const source = *original;
    tree->size = 0;
    // Native state 0 begins only after the source word has been captured.
    Construction context{tree, source, true};
    platform::RunWithRuntimeCleanup(CopyIntoHead, ReleaseIncompleteTree, &context);
    return tree;
}

OrderedTreeLinks* OrderedTreeCopy::Assign(OrderedTreeStorage* tree,
                                         const OrderedTreeStorage* source) {
    OrderedTreeLinks* const sourceHead = source->head;
    OrderedTreeLinks* const sourceRoot = sourceHead->parent;
    OrderedTreeLinks* const heldHead = tree->head;
    OrderedTreeLinks* const replacement = CloneSubtree(tree, sourceRoot, heldHead);
    heldHead->parent = replacement;
    tree->size = source->size;
    OrderedTreeLinks* head = tree->head;
    OrderedTreeLinks* node = head->parent;
    if (IsEnd(node)) {
        head->left = head;
        head = tree->head;
        head->right = head;
        return node;
    }
    OrderedTreeLinks* probe = node->left;
    while (!IsEnd(probe)) {
        node = probe;
        probe = node->left;
    }
    head->left = node;
    head = tree->head;
    node = head->parent;
    probe = node->right;
    while (!IsEnd(probe)) {
        node = probe;
        probe = node->right;
    }
    head->right = node;
    return probe;
}
}  // namespace nfs::containers
