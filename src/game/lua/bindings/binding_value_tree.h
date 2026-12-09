#pragma once

#include "core/original.h"
#include "game/containers/ordered_tree.h"

namespace nfs::lua {

// The subscription tree owns argument records in 0x24-byte nodes. Its sentinel
// remains allocated when the records are cleared.
class BindingValueTree {
public:
    static void Clear(containers::OrderedTreeStorage& records);
    static void DestroySubtree(containers::OrderedTreeLinks* root);

    // Native callers supply a tree owner in ECX and one root on the stack.
    // The subtree operation does not read the owner.
    static void NFS_THISCALL DestroyIncoming(void* owner, void* root);

private:
    struct Node;
};

}  // namespace nfs::lua
