#include "core/hook.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"

// std::map::operator[] as MSVC 7.1 emitted it, on the eight-byte value.
//
// Fourteen of these, all on the same node: a four-byte key and a four-byte
// mapped value, in a node of 0x18 bytes. Thirteen take their nodes from the
// small-block pool untagged and one takes them tagged, which is the only
// difference between the two instantiations below.
//
// The function is lower_bound followed by an insert, both inlined, and the
// lower_bound is written out here rather than called because that is how it is
// in the image — there is no call in the descent, only the loop. It walks down
// from the root remembering the last node it did not pass to the right of;
// that node is the answer when the loop ends, and the sentinel stands in for
// "nothing was smaller".
//
// Two comparisons decide whether the key is already there, and they are not
// the same comparison written twice. The descent asks `node->key < wanted` and
// goes right when it holds. The test afterwards asks the other way round —
// `wanted < candidate->key` — and only when that fails is the key considered
// found. That is the strict-weak-ordering equivalence std::map is defined in
// terms of, and it is why the candidate has to be checked against the sentinel
// first: the sentinel's value is uninitialised memory and comparing against it
// would be reading it.
//
// The pair handed to the insert is a local, and both of its halves are
// written: the key from the argument and the mapped value zeroed. The zero is
// what makes `m[k]` on a missing key answer zero rather than whatever the pool
// last had in that block, and it is the value-initialisation the standard asks
// for, emitted as a plain store.
//
// What comes back is the address of the mapped half, node + 0x10 — the node's
// value is at +0x0C and the key takes the first four bytes of it. Both exits
// return that address, one from the node that was already there and one from
// the node the insert made.

namespace nfs::stl {

template <class T>
unsigned* NFS_THISCALL MapIndex(TreeOf<T>* self, const unsigned* key) {
    NodeOf<T>* candidate = self->head;
    for (NodeOf<T>* node = candidate->parent; node->is_nil == 0;) {
        if (node->value.key < *key) {
            node = node->right;
        } else {
            candidate = node;
            node = node->left;
        }
    }

    if (candidate != self->head && !(*key < candidate->value.key)) {
        return candidate->value.rest;
    }

    typename T::Value value;
    value.key = *key;
    value.rest[0] = 0;

    NodeOf<T>* position = nullptr;
    return (*InsertHint<T>(self, &position, candidate, &value))->value.rest;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0050bc20, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050bc20, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_BIND_CODE(0x0050bce0, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050bce0, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_BIND_CODE(0x005f5240, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005f5240, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_BIND_CODE(0x005f53d0, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005f53d0, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_BIND_CODE(0x0061d350, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0061d350, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_BIND_CODE(0x00647eb0, nfs::stl::MapIndex<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x00647eb0, nfs::stl::MapIndex<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x00684710, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00684710, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_BIND_CODE(0x006847d0, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006847d0, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_BIND_CODE(0x006bb8f0, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006bb8f0, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_BIND_CODE(0x00730f40, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00730f40, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_BIND_CODE(0x00783390, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00783390, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_BIND_CODE(0x00783490, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00783490, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_BIND_CODE(0x007835e0, nfs::stl::MapIndex<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x007835e0, nfs::stl::MapIndex<nfs::stl::Node18>);
