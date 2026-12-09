#include "core/hook.h"
#include "core/original.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"

// 0x005F9850 -- _Tree::erase(iterator) over a value the twelve traits in
// game/stl/legacy/nodetraits.h do not cover: the value owns a map of its own, and
// that map is emptied before the node goes back.
//
// thiscall with two stack words and `ret 0x8`, which is the signature every
// erase(iterator) in the game carries: the tree in ecx, the iterator the
// caller wants back in the first word, the node to remove in the second.
//
// What says this is that function: it is the family's body instruction for
// instruction -- the guard on end() at 0x005F986F, the successor computed
// into the argument slot itself before anything is unhooked (0x005F98C9 takes
// the address of the second argument and hands it to the iterator increment
// at 0x005E6390), the colour swap when the successor takes the removed node's
// place, the leftmost/rightmost fixup through _Min at 0x005DF980 and _Max at
// 0x005E0250, and the rebalance through _Lrotate at 0x005E6830 and _Rrotate
// at 0x005E6890.
//
// What the traits below are read off:
//
//   * the colour byte is at +0x1C and the nil flag at +0x1D, so the value runs
//     from +0x0C to +0x1C: sixteen bytes;
//   * the node handed back to gFastMem is 0x20 bytes with a nought tag, so
//     these are the untagged traits;
//   * the teardown between the rebalance and the free is a _Tree::_Tidy
//     written out: 0x005F9AD5 takes the head out of the value's own +0x04,
//     hands (head->left, head) to 0x005F2CD0 -- which is ours, registered as
//     EraseRange<Node10> -- then gives the sentinel back as 0x10 bytes and
//     clears the head and the size. A head of 0x10 bytes is TreeNode<Half>,
//     which is what pins the nested map's own value at two bytes.
//
// The nested map is emptied through the address rather than by name: the
// original makes a plain `call` there, and the call has to land on whatever
// stands at that address, ours or a neighbouring plugin's.

namespace nfs::stl {

// 0x005F2CD0 -- ours, EraseRange<Node10>. thiscall, three stack words.
using EraseRangeFn = TreeNode<Half>** NFS_THISCALL(Tree<Half>* self,
                                                   TreeNode<Half>** result,
                                                   TreeNode<Half>* first,
                                                   TreeNode<Half>* last);

// The value: a key and a map of its own.
struct KeyAndTree {
    unsigned key;       // +0x00
    Tree<Half> nested;  // +0x04
};

struct Node20Tree : PoolTraits<KeyAndTree, false> {
    static void Destroy(KeyAndTree* value) {
        TreeNode<Half>* ignored = nullptr;
        ::nfs::CodeAt<EraseRangeFn>(0x005f2cd0u)(&value->nested, &ignored,
                                                 value->nested.head->left,
                                                 value->nested.head);
        if (value->nested.head != nullptr) {
            memory::PoolFree(value->nested.head, sizeof(TreeNode<Half>),
                             nullptr);
        }
        value->nested.head = nullptr;
        value->nested.size = 0;
    }
};

static_assert(sizeof(TreeNode<KeyAndTree>) == 0x20);
static_assert(offsetof(TreeNode<KeyAndTree>, color) == 0x1c);
static_assert(offsetof(TreeNode<KeyAndTree>, value) == 0x0c);
static_assert(sizeof(TreeNode<Half>) == 0x10);

}  // namespace nfs::stl

NFS_BIND_CODE(0x005f9850, nfs::stl::Erase<nfs::stl::Node20Tree>);
NFS_DIAGNOSTIC_CODE(0x005f9850, nfs::stl::Erase<nfs::stl::Node20Tree>);
