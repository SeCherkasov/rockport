#include "game/containers/ordered_tree_navigation.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// FindPlaceShort, zGameplay.obj.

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

// One step back from a node, in place.

}  // namespace

// 0x005F2290 and 0x005F96E0. Where a key belongs, and whether it is new.
//
// The descent keeps the last node it passed and which way it turned there.
// Turning left last means the key belongs before that node, so the node
// before it is the one to compare against -- unless the last node was the
// leftmost, in which case there is nothing before it and the key is new by
// construction. Turning right last means the last node itself is the one to
// compare against.
//
// The answer is `inserted` false and that node when the node is not less than
// the key, and the insert otherwise.
//
// The flag is passed on to the insert as a full word whose upper three bytes
// are whatever the frame slot held -- MSVC wrote only the low byte of it. The
// callee reads a byte, so only the byte matters, and it is spelled as one.
void* NFS_THISCALL FindPlaceShort_5f2290(void* self, void* result,
                                         const short* key) {
    void* head = At<void*>(self, 0x04);
    void* node = At<void*>(head, 0x04);
    void* last = head;
    unsigned char wentLeft = 1u;

    if (At<unsigned char>(node, 0x0f) == 0) {
        const short wanted = *key;
        do {
            wentLeft = wanted < At<short>(node, 0x0c) ? 1u : 0u;
            last = node;
            node = wentLeft != 0u ? At<void*>(node, 0x00) : At<void*>(node, 0x08);
        } while (At<unsigned char>(node, 0x0f) == 0);
    }

    void* standing = last;
    if (wentLeft != 0u) {
        if (last == At<void*>(At<void*>(self, 0x04), 0x00)) {
            void** const placed = ::nfs::CodeAt<InsertAtFn>(0x005ef860u)(
                self, &standing, 1u, last, key);
            At<unsigned char>(result, 0x04) = 1u;
            At<void*>(result, 0x00) = *placed;
            return result;
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor16*>(&standing)->Previous();
    }

    if (At<short>(standing, 0x0c) >= *key) {
        At<unsigned char>(result, 0x04) = 0u;
        At<void*>(result, 0x00) = standing;
        return result;
    }

    void** const placed = ::nfs::CodeAt<InsertAtFn>(0x005ef860u)(
        self, &standing, wentLeft, last, key);
    At<void*>(result, 0x00) = *placed;
    At<unsigned char>(result, 0x04) = 1u;
    return result;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f2290, nfs::race::FindPlaceShort_5f2290);
NFS_DIAGNOSTIC_CODE(0x005f2290, nfs::race::FindPlaceShort_5f2290);
