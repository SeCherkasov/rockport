#include "game/containers/ordered_tree_navigation.h"

namespace nfs::containers {
namespace {
bool IsEnd(OrderedTreeLinks* node) {
    return reinterpret_cast<OrderedTreeNode16*>(node)->isEnd != 0;
}
}  // namespace

void OrderedTreeNavigation16::RotateLeft(OrderedTreeStorage* tree,
                                         OrderedTreeLinks* node) {
    OrderedTreeLinks* const pivot = node->right;
    node->right = pivot->left;
    OrderedTreeLinks* const child = pivot->left;
    if (!IsEnd(child)) {
        child->parent = node;
    }
    pivot->parent = node->parent;
    OrderedTreeLinks* const head = tree->head;
    if (node == head->parent) {
        head->parent = pivot;
    } else {
        OrderedTreeLinks* const parent = node->parent;
        if (node == parent->left) {
            parent->left = pivot;
        } else {
            parent->right = pivot;
        }
    }
    pivot->left = node;
    node->parent = pivot;
}

void OrderedTreeNavigation16::RotateRight(OrderedTreeStorage* tree,
                                          OrderedTreeLinks* node) {
    OrderedTreeLinks* const pivot = node->left;
    node->left = pivot->right;
    OrderedTreeLinks* const child = pivot->right;
    if (!IsEnd(child)) {
        child->parent = node;
    }
    pivot->parent = node->parent;
    OrderedTreeLinks* const head = tree->head;
    if (node == head->parent) {
        head->parent = pivot;
    } else {
        OrderedTreeLinks* const parent = node->parent;
        if (node == parent->right) {
            parent->right = pivot;
        } else {
            parent->left = pivot;
        }
    }
    pivot->right = node;
    node->parent = pivot;
}

void OrderedTreeCursor16::Next() {
    OrderedTreeLinks* const node = current;
    if (IsEnd(node)) {
        return;
    }
    OrderedTreeLinks* candidate = node->right;
    if (!IsEnd(candidate)) {
        for (OrderedTreeLinks* next = candidate->left; !IsEnd(next);
             next = candidate->left) {
            candidate = next;
        }
        current = candidate;
        return;
    }
    OrderedTreeLinks* parent = node->parent;
    while (!IsEnd(parent) && current == parent->right) {
        current = parent;
        parent = parent->parent;
    }
    current = parent;
}

void OrderedTreeCursor16::Previous() {
    OrderedTreeLinks* const node = current;
    if (IsEnd(node)) {
        current = node->right;
        return;
    }
    OrderedTreeLinks* candidate = node->left;
    if (!IsEnd(candidate)) {
        for (OrderedTreeLinks* next = candidate->right; !IsEnd(next);
             next = candidate->right) {
            candidate = next;
        }
        current = candidate;
        return;
    }
    OrderedTreeLinks* parent = node->parent;
    if (IsEnd(parent)) {
        return;
    }
    while (current == parent->left) {
        current = parent;
        parent = parent->parent;
        if (IsEnd(parent)) {
            break;
        }
    }
    if (!IsEnd(parent)) {
        current = parent;
    }
}
}  // namespace nfs::containers
