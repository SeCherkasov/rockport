#pragma once

#include "game/containers/ordered_tree_copy.h"

namespace nfs::containers {
class OrderedTreeNavigation16 {
public:
    static void RotateLeft(OrderedTreeStorage* tree, OrderedTreeLinks* node);
    static void RotateRight(OrderedTreeStorage* tree, OrderedTreeLinks* node);
};

// A cursor can alias any link word; each publication precedes the next climb.
struct __attribute__((may_alias)) OrderedTreeCursor16 {
    OrderedTreeLinks* volatile current;
    void Next();
    void Previous();
};
static_assert(sizeof(OrderedTreeCursor16) == 4);
static_assert(offsetof(OrderedTreeCursor16, current) == 0);

struct OrderedTreeNavigationEntries {
    static void NFS_THISCALL RotateLeft(OrderedTreeStorage* tree, OrderedTreeLinks* node);
    static void NFS_THISCALL RotateRight(OrderedTreeStorage* tree, OrderedTreeLinks* node);
    static void NFS_THISCALL Next(OrderedTreeCursor16* cursor);
    static void NFS_THISCALL Previous(OrderedTreeCursor16* cursor);
};
}  // namespace nfs::containers
