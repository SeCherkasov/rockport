#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/memory/formatting/release_printf.h"
#include "platform/debug_break.h"

namespace nfs::containers {

// Shared links only. Payload, color, nil marker and allocation policy belong
// to the individual tree and are not part of this observed prefix.
struct __attribute__((may_alias)) OrderedTreeLinks {
    OrderedTreeLinks* volatile left;
    OrderedTreeLinks* volatile parent;
    OrderedTreeLinks* volatile right;
};

struct OrderedTreeConstructionPolicy;
enum class OrderedTreeNilByte : unsigned;

struct __attribute__((may_alias)) OrderedTreeStorage {
    void* unknown00;
    OrderedTreeLinks* volatile head;
    unsigned volatile size;

    // Return the head captured for the final right-link publication.
    OrderedTreeLinks* __attribute__((force_align_arg_pointer, noinline))
    ConstructEmpty(const OrderedTreeConstructionPolicy& policy);

    // Unsigned key at node+0x0c; an empty tree does not dereference key.
    OrderedTreeLinks* LowerBound(const unsigned* key, OrderedTreeNilByte nil) const;

    using SubtreeDestructor = void NFS_THISCALL(void* owner, void* root);
    OrderedTreeLinks* ClearWith(SubtreeDestructor* destroy);
};
static_assert(sizeof(OrderedTreeLinks) == 0x0c);
static_assert(offsetof(OrderedTreeLinks, parent) == 4);
static_assert(offsetof(OrderedTreeLinks, right) == 8);
static_assert(sizeof(OrderedTreeStorage) == 0x0c);
static_assert(offsetof(OrderedTreeStorage, head) == 4);
static_assert(offsetof(OrderedTreeStorage, size) == 8);

}  // namespace nfs::containers

namespace nfs::stl {

template <typename V>
struct TreeNode {
    TreeNode*     left;
    TreeNode*     parent;
    TreeNode*     right;
    V             value;
    unsigned char color;
    unsigned char is_nil;
};

template <typename V>
struct InsertResult {
    TreeNode<V>* node;
    bool         inserted;
};

inline constexpr unsigned char kRed = 0;
inline constexpr unsigned char kBlack = 1;

// Error reporting remains compatible with existing runtime consumers.
inline void ReportTooLong() {
    ::nfs::memory::ReleasePrintf("map/set<T> too long\n");
    ::nfs::platform::BreakIntoDebugger();
}

inline void ReportInvalidIterator() {
    ::nfs::memory::ReleasePrintf("invalid map/set<T> iterator\n");
    ::nfs::platform::BreakIntoDebugger();
}

template <typename V>
inline constexpr unsigned kMaxSize = 0xffffffffu / sizeof(V) - 1u;

struct SignedKey {
    template <class Value>
    static bool Less(const Value* left, const Value* right) {
        return static_cast<int>(left->key) < static_cast<int>(right->key);
    }
};

// Preserve the game's asymmetric pair ordering; this is not lexicographic.
struct PairKey {
    template <class Value>
    static bool Less(const Value* left, const Value* right) {
        if (left->rest[0] < right->rest[0]) {
            return true;
        }
        return left->key < right->key;
    }
};

// Owns the sentinel, node links, size and ordered-map operations.
// Layout and per-operation allocation policy remain compatible with game data.
template <typename V>
struct Tree {
    void* unknown_00;
    TreeNode<V>* head;
    unsigned size;

    TreeNode<V>* End() const volatile { return head; }

    template <typename T>
    static TreeNode<V>* AllocateNode(TreeNode<V>* left, TreeNode<V>* parent,
                                     TreeNode<V>* right, const V* value,
                                     unsigned char color);

    template <typename T>
    void RotateLeft(TreeNode<V>* node);

    template <typename T>
    void RotateRight(TreeNode<V>* node);

    template <typename T>
    static void Previous(TreeNode<V>** iter);

    template <typename T>
    TreeNode<V>** InsertAt(TreeNode<V>** result, bool add_left,
                           TreeNode<V>* where, const V* value);

    template <typename T>
    InsertResult<V>* InsertUnique(InsertResult<V>* result, const V* value);

    template <typename T, typename C>
    InsertResult<V>* InsertUniqueBy(InsertResult<V>* result, const V* value);

    template <typename T>
    TreeNode<V>** InsertWithHint(TreeNode<V>** result, TreeNode<V>* hint,
                                 const V* value);

    template <typename T>
    TreeNode<V>** Find(TreeNode<V>** result, const unsigned* key);

    template <typename T>
    TreeNode<V>** FindSigned(TreeNode<V>** result, const int* key);

    template <typename T>
    static TreeNode<V>* AllocateSentinel();

    template <typename T>
    void Initialize();

    template <typename T>
    static TreeNode<V>* Minimum(TreeNode<V>* node);

    template <typename T>
    static TreeNode<V>* Maximum(TreeNode<V>* node);

    template <typename T>
    static void Next(TreeNode<V>** iter);

    template <typename T>
    static void ReleaseSubtree(TreeNode<V>* root);

    template <typename T>
    void Clear();

    template <typename T>
    TreeNode<V>** Erase(TreeNode<V>** result, TreeNode<V>* pos);

    template <typename T>
    TreeNode<V>** EraseRange(TreeNode<V>** result, TreeNode<V>* first,
                             TreeNode<V>* last);

    template <typename T>
    void Release();
};

template <typename V>
template <typename T>
TreeNode<V>* Tree<V>::AllocateNode(TreeNode<V>* left, TreeNode<V>* parent,
                                TreeNode<V>* right, const V* value,
                                unsigned char color) {
    auto* const node = static_cast<TreeNode<V>*>(T::Allocate(sizeof(TreeNode<V>)));
    if (node == nullptr) {
        return nullptr;
    }
    node->left = left;
    node->right = right;
    node->parent = parent;
    node->value = *value;
    node->color = color;
    node->is_nil = 0;
    return node;
}

template <typename V>
template <typename T>
void Tree<V>::RotateLeft(TreeNode<V>* node) {
    TreeNode<V>* const pivot = node->right;
    node->right = pivot->left;
    if (pivot->left->is_nil == 0) {
        pivot->left->parent = node;
    }
    pivot->parent = node->parent;

    if (node == this->head->parent) {
        this->head->parent = pivot;
    } else if (node == node->parent->left) {
        node->parent->left = pivot;
    } else {
        node->parent->right = pivot;
    }

    pivot->left = node;
    node->parent = pivot;
}

template <typename V>
template <typename T>
void Tree<V>::RotateRight(TreeNode<V>* node) {
    TreeNode<V>* const pivot = node->left;
    node->left = pivot->right;
    if (pivot->right->is_nil == 0) {
        pivot->right->parent = node;
    }
    pivot->parent = node->parent;

    if (node == this->head->parent) {
        this->head->parent = pivot;
    } else if (node == node->parent->right) {
        node->parent->right = pivot;
    } else {
        node->parent->left = pivot;
    }

    pivot->right = node;
    node->parent = pivot;
}

template <typename V>
template <typename T>
void Tree<V>::Previous(TreeNode<V>** iter) {
    TreeNode<V>* const node = *iter;
    if (node->is_nil != 0) {
        *iter = node->right;
        return;
    }

    if (node->left->is_nil == 0) {
        TreeNode<V>* candidate = node->left;
        for (TreeNode<V>* next = candidate->right; next->is_nil == 0;
             next = candidate->right) {
            candidate = next;
        }
        *iter = candidate;
        return;
    }

    TreeNode<V>* parent = node->parent;
    if (parent->is_nil != 0) {
        return;
    }
    while (*iter == parent->left) {
        *iter = parent;
        parent = parent->parent;
        if (parent->is_nil != 0) {
            break;
        }
    }
    if (parent->is_nil == 0) {
        *iter = parent;
    }
}

template <typename V>
template <typename T>
TreeNode<V>** Tree<V>::InsertAt(TreeNode<V>** result,
                                bool add_left, TreeNode<V>* where,
                                const V* value) {
    if (this->size >= kMaxSize<V>) {
        T::TooLong();
    }

    TreeNode<V>* const node =
        Tree<V>::template AllocateNode<T>(this->head, where, this->head, value, kRed);
    ++this->size;

    if (where == this->head) {
        // The first node is the root, the leftmost and the rightmost at once.
        this->head->parent = node;
        this->head->left = node;
        this->head->right = node;
    } else if (add_left) {
        where->left = node;
        if (where == this->head->left) {
            this->head->left = node;
        }
    } else {
        where->right = node;
        if (where == this->head->right) {
            this->head->right = node;
        }
    }

    TreeNode<V>* current = node;
    while (current->parent->color == kRed) {
        TreeNode<V>* const parent = current->parent;
        TreeNode<V>* const grand = parent->parent;

        if (parent == grand->left) {
            TreeNode<V>* const uncle = grand->right;
            if (uncle->color == kRed) {
                current->parent->color = kBlack;
                uncle->color = kBlack;
                current->parent->parent->color = kRed;
                current = current->parent->parent;
            } else {
                if (current == parent->right) {
                    current = parent;
                    this->template RotateLeft<T>(current);
                }
                current->parent->color = kBlack;
                current->parent->parent->color = kRed;
                this->template RotateRight<T>(current->parent->parent);
            }
        } else {
            TreeNode<V>* const uncle = grand->left;
            if (uncle->color == kRed) {
                current->parent->color = kBlack;
                uncle->color = kBlack;
                current->parent->parent->color = kRed;
                current = current->parent->parent;
            } else {
                if (current == parent->left) {
                    current = parent;
                    this->template RotateRight<T>(current);
                }
                current->parent->color = kBlack;
                current->parent->parent->color = kRed;
                this->template RotateLeft<T>(current->parent->parent);
            }
        }
    }

    // The root is read again here, not remembered from before: the rotations
    // above may have replaced it.
    this->head->parent->color = kBlack;
    *result = node;
    return result;
}

template <typename V>
template <typename T>
InsertResult<V>* Tree<V>::InsertUnique(InsertResult<V>* result,
                                           const V* value) {
    TreeNode<V>* where = this->head;
    TreeNode<V>* node = where->parent;
    bool add_left = true;

    while (node->is_nil == 0) {
        add_left = value->key < node->value.key;
        where = node;
        node = add_left ? node->left : node->right;
    }

    TreeNode<V>* previous = where;
    if (add_left) {
        if (where == this->head->left) {
            // The place is begin(): there is nothing before it, so there is
            // nothing to compare against and the key cannot already be there.
            TreeNode<V>* inserted = nullptr;
            this->template InsertAt<T>(&inserted, true, where, value);
            result->inserted = true;
            result->node = inserted;
            return result;
        }
        Tree<V>::template Previous<T>(&previous);
    }

    if (!(previous->value.key < value->key)) {
        result->inserted = false;
        result->node = previous;
        return result;
    }

    TreeNode<V>* inserted = nullptr;
    this->template InsertAt<T>(&inserted, add_left, where, value);
    result->node = inserted;
    result->inserted = true;
    return result;
}

template <typename V>
template <typename T, typename C>
InsertResult<V>* Tree<V>::InsertUniqueBy(InsertResult<V>* result,
                                             const V* value) {
    TreeNode<V>* where = this->head;
    TreeNode<V>* node = where->parent;
    bool add_left = true;

    while (node->is_nil == 0) {
        add_left = C::Less(value, &node->value);
        where = node;
        node = add_left ? node->left : node->right;
    }

    TreeNode<V>* previous = where;
    if (add_left) {
        if (where == this->head->left) {
            TreeNode<V>* inserted = nullptr;
            this->template InsertAt<T>(&inserted, true, where, value);
            result->inserted = true;
            result->node = inserted;
            return result;
        }
        Tree<V>::template Previous<T>(&previous);
    }

    if (!C::Less(&previous->value, value)) {
        result->inserted = false;
        result->node = previous;
        return result;
    }

    TreeNode<V>* inserted = nullptr;
    this->template InsertAt<T>(&inserted, add_left, where, value);
    result->node = inserted;
    result->inserted = true;
    return result;
}

template <typename V>
template <typename T>
TreeNode<V>** Tree<V>::InsertWithHint(TreeNode<V>** result,
                                    TreeNode<V>* hint,
                                    const V* value) {
    if (this->size == 0) {
        return this->template InsertAt<T>(result, true, this->head, value);
    }

    if (hint == this->head->left) {
        if (value->key < hint->value.key) {
            return this->template InsertAt<T>(result, true, hint, value);
        }
    } else if (hint == this->head) {
        TreeNode<V>* const largest = this->head->right;
        if (largest->value.key < value->key) {
            return this->template InsertAt<T>(result, false, largest, value);
        }
    } else if (value->key < hint->value.key) {
        TreeNode<V>* previous = hint;
        Tree<V>::template Previous<T>(&previous);
        if (previous->value.key < value->key) {
            if (previous->right->is_nil != 0) {
                return this->template InsertAt<T>(result, false, previous, value);
            }
            return this->template InsertAt<T>(result, true, hint, value);
        }
    } else if (hint->value.key < value->key) {
        TreeNode<V>* next = hint;
        Tree<V>::template Next<T>(&next);
        if (next == this->head || value->key < next->value.key) {
            if (hint->right->is_nil != 0) {
                return this->template InsertAt<T>(result, false, hint, value);
            }
            return this->template InsertAt<T>(result, true, next, value);
        }
    }

    // The hint was no use. The pair the plain insert answers with is a local
    // here and only its first half is kept: the caller of this form is not
    // told whether the key was already there.
    InsertResult<V> pair;
    this->template InsertUnique<T>(&pair, value);
    *result = pair.node;
    return result;
}

template <typename V>
template <typename T>
TreeNode<V>** Tree<V>::Find(TreeNode<V>** result,
                              const unsigned* key) {
    TreeNode<V>* candidate = this->head;
    TreeNode<V>* node = candidate->parent;

    while (node->is_nil == 0) {
        if (node->value.key < *key) {
            node = node->right;
        } else {
            candidate = node;
            node = node->left;
        }
    }

    // Two ways to miss: the descent never went left at all, or it did but
    // stopped on a key strictly greater than the one asked for. Both answer
    // with the sentinel, which is end().
    if (candidate == this->head || *key < candidate->value.key) {
        *result = this->head;
    } else {
        *result = candidate;
    }
    return result;
}

template <typename V>
template <typename T>
TreeNode<V>** Tree<V>::FindSigned(TreeNode<V>** result,
                                    const int* key) {
    TreeNode<V>* candidate = this->head;
    TreeNode<V>* node = candidate->parent;

    while (node->is_nil == 0) {
        if (static_cast<int>(node->value.key) < *key) {
            node = node->right;
        } else {
            candidate = node;
            node = node->left;
        }
    }

    if (candidate == this->head ||
        *key < static_cast<int>(candidate->value.key)) {
        *result = this->head;
    } else {
        *result = candidate;
    }
    return result;
}

template <typename V>
template <typename T>
TreeNode<V>* Tree<V>::AllocateSentinel() {
    auto* const node = static_cast<TreeNode<V>*>(T::Allocate(sizeof(TreeNode<V>)));
    if (node != nullptr) {
        node->left = nullptr;
    }
    node->parent = nullptr;
    node->right = nullptr;
    node->color = kBlack;
    node->is_nil = 0;
    return node;
}

template <typename V>
template <typename T>
void Tree<V>::Initialize() {
    TreeNode<V>* const head = Tree<V>::template AllocateSentinel<T>();
    this->head = head;
    head->is_nil = 1;
    this->head->parent = this->head;
    this->head->left = this->head;
    this->head->right = this->head;
    this->size = 0;
}

template <typename V>
template <typename T>
TreeNode<V>* Tree<V>::Minimum(TreeNode<V>* node) {
    for (TreeNode<V>* next = node->left; next->is_nil == 0; next = node->left) {
        node = next;
    }
    return node;
}

template <typename V>
template <typename T>
TreeNode<V>* Tree<V>::Maximum(TreeNode<V>* node) {
    for (TreeNode<V>* next = node->right; next->is_nil == 0; next = node->right) {
        node = next;
    }
    return node;
}

template <typename V>
template <typename T>
void Tree<V>::Next(TreeNode<V>** iter) {
    TreeNode<V>* const node = *iter;
    if (node->is_nil != 0) {
        return;
    }

    if (node->right->is_nil == 0) {
        TreeNode<V>* candidate = node->right;
        for (TreeNode<V>* next = candidate->left; next->is_nil == 0;
             next = candidate->left) {
            candidate = next;
        }
        *iter = candidate;
        return;
    }

    TreeNode<V>* parent = node->parent;
    while (parent->is_nil == 0 && *iter == parent->right) {
        *iter = parent;
        parent = parent->parent;
    }
    *iter = parent;
}

template <typename V>
template <typename T>
void Tree<V>::ReleaseSubtree(TreeNode<V>* root) {
    TreeNode<V>* node = root;
    while (node->is_nil == 0) {
        Tree<V>::template ReleaseSubtree<T>(node->right);
        TreeNode<V>* const dead = node;
        node = node->left;
        if (dead != nullptr) {
            T::Free(dead, sizeof(TreeNode<V>));
        }
    }
}

template <typename V>
template <typename T>
void Tree<V>::Clear() {
    Tree<V>::template ReleaseSubtree<T>(this->head->parent);
    this->head->parent = this->head;
    this->size = 0;
    this->head->left = this->head;
    this->head->right = this->head;
}

template <typename V>
template <typename T>
TreeNode<V>** Tree<V>::Erase(TreeNode<V>** result,
                               TreeNode<V>* pos) {
    if (pos->is_nil != 0) {
        ReportInvalidIterator();
    }

    TreeNode<V>* const dead = pos;
    Tree<V>::template Next<T>(&pos);

    TreeNode<V>* x = nullptr;
    TreeNode<V>* xparent = nullptr;
    bool replaced = false;

    if (dead->left->is_nil != 0) {
        x = dead->right;
    } else if (dead->right->is_nil != 0) {
        x = dead->left;
    } else {
        TreeNode<V>* const successor = pos;
        x = successor->right;
        if (successor != dead) {
            replaced = true;

            dead->left->parent = successor;
            successor->left = dead->left;
            if (successor == dead->right) {
                xparent = successor;
            } else {
                xparent = successor->parent;
                if (x->is_nil == 0) {
                    x->parent = successor->parent;
                }
                successor->parent->left = x;
                successor->right = dead->right;
                dead->right->parent = successor;
            }

            if (this->head->parent == dead) {
                this->head->parent = successor;
            } else if (dead->parent->left == dead) {
                dead->parent->left = successor;
            } else {
                dead->parent->right = successor;
            }
            successor->parent = dead->parent;

            const unsigned char color = successor->color;
            successor->color = dead->color;
            dead->color = color;
        }
    }

    if (!replaced) {
        xparent = dead->parent;
        if (x->is_nil == 0) {
            x->parent = xparent;
        }
        if (this->head->parent == dead) {
            this->head->parent = x;
        } else if (xparent->left == dead) {
            xparent->left = x;
        } else {
            xparent->right = x;
        }

        if (this->head->left == dead) {
            this->head->left = x->is_nil != 0 ? xparent : Tree<V>::template Minimum<T>(x);
        }
        if (this->head->right == dead) {
            this->head->right = x->is_nil != 0 ? xparent : Tree<V>::template Maximum<T>(x);
        }
    }

    // The rebalance. It runs only when the link that went away was black, and
    // the root is re-read from the tree on every step because the rotations
    // below move it.
    if (dead->color == kBlack) {
        while (x != this->head->parent && x->color == kBlack) {
            if (x == xparent->left) {
                TreeNode<V>* sibling = xparent->right;
                if (sibling->color == kRed) {
                    sibling->color = kBlack;
                    xparent->color = kRed;
                    this->template RotateLeft<T>(xparent);
                    sibling = xparent->right;
                }
                if (sibling->is_nil == 0) {
                    if (sibling->left->color == kBlack &&
                        sibling->right->color == kBlack) {
                        sibling->color = kRed;
                    } else {
                        if (sibling->right->color == kBlack) {
                            sibling->left->color = kBlack;
                            sibling->color = kRed;
                            this->template RotateRight<T>(sibling);
                            sibling = xparent->right;
                        }
                        sibling->color = xparent->color;
                        xparent->color = kBlack;
                        sibling->right->color = kBlack;
                        this->template RotateLeft<T>(xparent);
                        break;
                    }
                }
            } else {
                TreeNode<V>* sibling = xparent->left;
                if (sibling->color == kRed) {
                    sibling->color = kBlack;
                    xparent->color = kRed;
                    this->template RotateRight<T>(xparent);
                    sibling = xparent->left;
                }
                if (sibling->is_nil == 0) {
                    if (sibling->right->color == kBlack &&
                        sibling->left->color == kBlack) {
                        sibling->color = kRed;
                    } else {
                        if (sibling->left->color == kBlack) {
                            sibling->right->color = kBlack;
                            sibling->color = kRed;
                            this->template RotateLeft<T>(sibling);
                            sibling = xparent->left;
                        }
                        sibling->color = xparent->color;
                        xparent->color = kBlack;
                        sibling->left->color = kBlack;
                        this->template RotateRight<T>(xparent);
                        break;
                    }
                }
            }
            x = xparent;
            xparent = xparent->parent;
        }
        x->color = kBlack;
    }

    // The value goes before the node does. For every instantiation whose value
    // is words the traits leave this empty and nothing is emitted; the two
    // whose value carries a vector give its buffer back here, which is what
    // the original does between the rebalance and the node's own free.
    T::Destroy(&dead->value);
    T::Free(dead, sizeof(TreeNode<V>));
    if (this->size != 0) {
        --this->size;
    }
    *result = pos;
    return result;
}

template <typename V>
template <typename T>
TreeNode<V>** Tree<V>::EraseRange(TreeNode<V>** result,
                                    TreeNode<V>* first, TreeNode<V>* last) {
    if (first == this->head->left && last == this->head) {
        this->template Clear<T>();
        *result = this->head->left;
        return result;
    }

    while (first != last) {
        TreeNode<V>* const node = first;
        Tree<V>::template Next<T>(&first);
        TreeNode<V>* ignored = nullptr;
        this->template Erase<T>(&ignored, node);
    }
    *result = first;
    return result;
}

template <typename V>
template <typename T>
void Tree<V>::Release() {
    TreeNode<V>* ignored = nullptr;
    this->template EraseRange<T>(&ignored, this->head->left, this->head);

    TreeNode<V>* const head = this->head;
    if (head != nullptr) {
        T::Free(head, sizeof(TreeNode<V>));
    }
    this->head = nullptr;
    this->size = 0;
}

}  // namespace nfs::stl
