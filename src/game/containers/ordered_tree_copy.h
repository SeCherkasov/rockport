#pragma once

#include "game/containers/ordered_tree.h"

namespace nfs::containers {
struct __attribute__((may_alias)) OrderedTreeNodePurchase {
    OrderedTreeLinks* volatile left;
    OrderedTreeLinks* volatile parent;
    OrderedTreeLinks* volatile right;
    const volatile unsigned short* volatile value;
    unsigned char volatile color;
    unsigned char padding[3];
};
static_assert(sizeof(OrderedTreeNodePurchase) == 0x14);
static_assert(offsetof(OrderedTreeNodePurchase, value) == 0x0c);
static_assert(offsetof(OrderedTreeNodePurchase, color) == 0x10);

struct __attribute__((may_alias)) OrderedTreeNode16 {
    OrderedTreeLinks links;
    unsigned short volatile value;
    unsigned char volatile color;
    unsigned char volatile isEnd;

    static OrderedTreeNode16* Purchase(OrderedTreeLinks* left,
        OrderedTreeLinks* parent, OrderedTreeLinks* right,
        const volatile unsigned short* value, unsigned char color);
    static void ReleaseSubtree(OrderedTreeLinks* root);

private:
    friend struct OrderedTreeNodeEntries;
    static OrderedTreeNode16* PurchaseFromIncoming(
        volatile OrderedTreeNodePurchase* arguments);
};

struct OrderedTreeNodeEntries {
    static OrderedTreeNode16* NFS_STDCALL Purchase(OrderedTreeLinks* left,
        OrderedTreeLinks* parent, OrderedTreeLinks* right,
        const volatile unsigned short* value, unsigned char color);
    static void NFS_THISCALL ReleaseSubtree(OrderedTreeStorage* tree,
                                           OrderedTreeLinks* root);
};
static_assert(sizeof(OrderedTreeNode16) == 0x10);
static_assert(offsetof(OrderedTreeNode16, value) == 0x0c);
static_assert(offsetof(OrderedTreeNode16, color) == 0x0e);
static_assert(offsetof(OrderedTreeNode16, isEnd) == 0x0f);

class OrderedTreeCopy {
public:
    static OrderedTreeNode16* AllocateHead16();
    static OrderedTreeLinks* CloneSubtree(OrderedTreeStorage* tree,
        OrderedTreeLinks* root, OrderedTreeLinks* parent);
    // The source word belongs to the incoming caller packet and is read after
    // the head allocation and sentinel publications.
    static OrderedTreeStorage* ConstructFromIncoming(
        OrderedTreeStorage* tree, const OrderedTreeStorage* volatile* source);
    static OrderedTreeLinks* Assign(OrderedTreeStorage* tree,
                                    const OrderedTreeStorage* source);
};

struct OrderedTreeCopyEntries {
    static OrderedTreeLinks* NFS_THISCALL CloneSubtree(
        OrderedTreeStorage* tree, OrderedTreeLinks* root, OrderedTreeLinks* parent);
    static OrderedTreeStorage* NFS_THISCALL Construct(
        OrderedTreeStorage* tree, const OrderedTreeStorage* source);
    static OrderedTreeLinks* NFS_THISCALL Assign(
        OrderedTreeStorage* tree, const OrderedTreeStorage* source);
};
}  // namespace nfs::containers
