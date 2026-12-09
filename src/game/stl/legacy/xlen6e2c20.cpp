#include "core/hook.h"
#include "core/original.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// 0x006E2C20 -- _Tree::erase(iterator) once more, over a value the eleven
// traits in game/stl/legacy/nodetraits.h do not cover: it owns an attribute-collection
// handle, and the handle is released before the node goes back.
//
// thiscall with two stack words and `ret 0x8`, which is the signature every
// other erase(iterator) in the game carries: the tree in ecx, the iterator the
// caller wants back in the first word, the node to remove in the second.
//
// What says this is that function and not another: it is the same body,
// instruction for instruction, as the thirty registrations in
// game/stl/trees/treeinst.cpp -- the guard on end(), the successor computed before
// anything is unhooked, the colour swap when the successor takes the removed
// node's place, the leftmost/rightmost fixup only in the at-most-one-child
// branch, and the rebalance that reads the root back out of the tree on every
// step. The five helpers it calls are that family's five: 0x006CDE50 is the
// iterator increment, 0x006CC810 and 0x006CC7F0 are _Min and _Max (they walk
// +0x00 and +0x08 to the sentinel), and 0x006D9C90 and 0x006D9CF0 are
// _Lrotate and _Rrotate.
//
// What the traits below are read off, and it is read twice over:
//
//   * the colour byte is at +0x24 and the nil flag at +0x25, so the value ends
//     at +0x24 and begins at +0x0C: twenty-four bytes;
//   * the node handed back to gFastMem is 0x28 bytes, which is that value
//     padded out to a multiple of four. The tag pushed with it is 0x00890F10,
//     "STL", so the traits are the tagged ones;
//   * the teardown between the rebalance and the free is
//     `mov ecx,[node]; add ecx,0x10; call 0x0045A430` -- that is
//     nfs::attrib::HandleRelease on the value's own +0x04, and a
//     CollectionHandle is exactly 0x14 bytes. Four for the key and twenty for
//     the handle is the whole twenty-four, with nothing left over.
//
// 0x006E19D0 is registered as Find<Node28> and walks a node of this same
// width; only the destructor separates the two traits, and Find never
// allocates or destroys, so nothing there contradicts the tag or the handle.
//
// What is deliberately not reproduced: the SEH frame -- `mov eax,fs:0;
// push -1; push 0x87E608; ... mov fs:0,esp` at the head and the restore at the
// tail. It exists to take the std::string this function builds when it is
// handed end() apart again while the throw unwinds; this module is built with
// -fno-exceptions and cannot produce that throw. The throw itself is not lost:
// the guard stays, and nfs::stl::ReportInvalidIterator prints the same literal
// from 0x00892920 and traps, which is what all thirty of the other erase
// registrations do.

namespace nfs::stl {

// The value: a key and an attribute-collection handle. The handle is spelled
// as five words rather than as nfs::attrib::CollectionHandle so that this
// translation unit does not have to pull the attribute headers in for a type
// nothing here looks inside; its size is what matters, and the static_assert
// below is the check.
struct KeyAndHandle {
    unsigned key;         // +0x00
    unsigned handle[5];   // +0x04  nfs::attrib::CollectionHandle, 0x14 bytes
};

// 0x0045A430 -- ours, nfs::attrib::HandleRelease. thiscall of none. The
// original reaches it by address, and so does this: a call by name would walk
// past a neighbouring plugin that has written over that address.

struct Node28Handle : PoolTraits<KeyAndHandle, true> {
    static void Destroy(KeyAndHandle* value) {
        ::nfs::attrib::HandleRelease(
       reinterpret_cast<::nfs::attrib::CollectionHandle*>(value->handle));
    }
};

static_assert(sizeof(TreeNode<KeyAndHandle>) == 0x28);
static_assert(offsetof(TreeNode<KeyAndHandle>, color) == 0x24);
static_assert(offsetof(TreeNode<KeyAndHandle>, value) == 0x0c);
static_assert(kMaxSize<KeyAndHandle> == 0x0aaaaaa9);

}  // namespace nfs::stl

NFS_BIND_CODE(0x006e2c20, nfs::stl::Erase<nfs::stl::Node28Handle>);
NFS_DIAGNOSTIC_CODE(0x006e2c20, nfs::stl::Erase<nfs::stl::Node28Handle>);
