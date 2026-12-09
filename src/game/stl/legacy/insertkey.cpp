#include "game/containers/ordered_tree_navigation.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::stl {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x00438750. Puts a key into the ordered tree at +0x04 of the object unless
// the tree already holds it, and answers the place and whether it was put
// there -- the pointer at +0x00 of the answer, the byte at +0x04. MSVC hands
// an answer this size back through a pointer the caller passes first, which is
// why eight bytes come off the stack and not four.
//
// The keys are half words, compared as signed. The walk down keeps the last
// step it took: gone left, the place to put the key is before the node it
// stopped at, and either that node is the leftmost -- where it goes straight
// in -- or the node before it has to be looked at instead, which is what
// 0x0041C8E0 steps back to. Gone right, the node it stopped at is that one
// already.
//
// Whether the key belongs there at all is then one comparison: it does when
// the node it stopped at is below the key, and nothing is put in when it is
// not. Putting it in is 0x004358B0, which takes the answer of its own through
// a pointer the same way.
void* NFS_THISCALL InsertKey_438750(void* self, void* result,
                                    const short* key) {
    using InsertFn = void** NFS_THISCALL(void*, void**, int, void*,
                                         const short*);

    unsigned char* const head = At<unsigned char*>(self, 0x4);
    unsigned char* at = At<unsigned char*>(head, 0x4);
    unsigned char* stopped = head;
    int went_left = 1;

    while (At<unsigned char>(at, 0xf) == 0) {
        went_left = *key < At<short>(at, 0xc) ? 1 : 0;
        stopped = at;
        at = went_left ? At<unsigned char*>(at, 0x0)
                       : At<unsigned char*>(at, 0x8);
    }

    void* place = stopped;
    if (went_left != 0) {
        if (stopped == At<unsigned char*>(At<unsigned char*>(self, 0x4), 0x0)) {
            void** const made = ::nfs::CodeAt<InsertFn>(0x004358B0)(
                self, &place, 1, stopped, key);
            At<void*>(result, 0x0) = *made;
            At<unsigned char>(result, 0x4) = 1;
            return result;
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor16*>(&place)->Previous();
    }

    if (At<short>(place, 0xc) < *key) {
        void** const made = ::nfs::CodeAt<InsertFn>(0x004358B0)(
            self, &place, went_left, stopped, key);
        At<void*>(result, 0x0) = *made;
        At<unsigned char>(result, 0x4) = 1;
        return result;
    }

    At<unsigned char>(result, 0x4) = 0;
    At<void*>(result, 0x0) = place;
    return result;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00438750, nfs::stl::InsertKey_438750);
NFS_DIAGNOSTIC_CODE(0x00438750, nfs::stl::InsertKey_438750);
