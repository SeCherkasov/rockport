#include "game/containers/ordered_tree_cursor.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// FindPlaceFloat, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// The tree's own insert. It takes the place for the answer, which side of
// `where` the new node hangs on, that node, and the value.
using InsertAtFn = void** NFS_THISCALL(void*, void**, unsigned char, void*,
                                       const void*);


}  // namespace

// 0x005F96E0. The same descent over a float key. The comparison is the x87
// one: a key that is not less than the node's own -- which is where an
// unordered pair lands too -- goes right.
void* NFS_THISCALL FindPlaceFloat_5f96e0(void* self, void* result,
                                         const float* key) {
    void* head = At<void*>(self, 0x04);
    void* node = At<void*>(head, 0x04);
    void* last = head;
    unsigned char wentLeft = 1u;

    while (At<unsigned char>(node, 0x1d) == 0) {
        last = node;
        if (*key < At<float>(node, 0x0c)) {
            node = At<void*>(node, 0x00);
            wentLeft = 1u;
        } else {
            node = At<void*>(node, 0x08);
            wentLeft = 0u;
        }
    }

    void* standing = last;
    if (wentLeft != 0u) {
        if (last == At<void*>(At<void*>(self, 0x04), 0x00)) {
            void** const placed = ::nfs::CodeAt<InsertAtFn>(0x005f9000u)(
                self, &standing, 1u, last, key);
            At<void*>(result, 0x00) = *placed;
            At<unsigned char>(result, 0x04) = 1u;
            return result;
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&standing)->Previous(
            ::nfs::containers::OrderedTreeNilByte::Byte1D);
    }

    // Not less, which is where an unordered pair lands too -- the original
    // reaches this branch on the same `jp` the descent uses.
    if (!(At<float>(standing, 0x0c) < *key)) {
        At<void*>(result, 0x00) = standing;
        At<unsigned char>(result, 0x04) = 0u;
        return result;
    }

    void** const placed = ::nfs::CodeAt<InsertAtFn>(0x005f9000u)(
        self, &standing, wentLeft, last, key);
    At<void*>(result, 0x00) = *placed;
    At<unsigned char>(result, 0x04) = 1u;
    return result;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f96e0, nfs::race::FindPlaceFloat_5f96e0);
NFS_DIAGNOSTIC_CODE(0x005f96e0, nfs::race::FindPlaceFloat_5f96e0);
