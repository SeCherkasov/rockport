#include "game/containers/ordered_tree.h"

namespace nfs::containers {

OrderedTreeLinks* OrderedTreeStorage::ClearWith(SubtreeDestructor* destroy) {
    OrderedTreeLinks* const initialHead = head;
    OrderedTreeLinks* const root = initialHead->parent;
    destroy(this, root);

    OrderedTreeLinks* const rootHead = head;
    rootHead->parent = rootHead;
    // Native captures this head before publishing size zero. The header can
    // alias a link, so it is also the physical EAX reply, not the final head.
    OrderedTreeLinks* const leftHead = head;
    size = 0u;
    leftHead->left = leftHead;
    OrderedTreeLinks* const rightHead = head;
    rightHead->right = rightHead;
    return leftHead;
}

}  // namespace nfs::containers
