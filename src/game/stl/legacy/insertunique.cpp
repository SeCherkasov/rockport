#include "game/containers/ordered_tree_cursor.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// InsertUnique, zPhysics.obj.

namespace nfs::stl {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
using InsertFn = void** NFS_THISCALL(void*, void**, int, void*, const int*);

}  // namespace

// 0x00683350. Insert one key unless it is already there.
//
// The descent remembers the last turn it took. Having gone left at the end
// means the leaf's parent is the first key past the new one, so the key that
// would come before it is one step back from there -- and when there is no
// step back to take, the new key is the smallest and goes straight in.
//
// The answer is the pair written into the caller's slot: the node, and one or
// zero for whether it is new.
void* NFS_THISCALL InsertUnique_683350(void* self, void* answer,
                                       const int* key) {
    void* node = At<void*>(At<void*>(self, 0x04), 0x04);
    void* y = At<void*>(self, 0x04);
    int went_left = 1;

    while (At<unsigned char>(node, 0x15) == 0) {
        went_left = (*key < At<int>(node, 0x0c)) ? 1 : 0;
        y = node;
        node = went_left ? At<void*>(node, 0x00) : At<void*>(node, 0x08);
    }

    void* before = y;
    if (went_left != 0) {
        if (y == At<void*>(At<void*>(self, 0x04), 0x00)) {
            void* fresh;
            At<void*>(answer, 0x00) = *::nfs::CodeAt<InsertFn>(0x00681c70u)(
                self, &fresh, 1, y, key);
            At<unsigned char>(answer, 0x04) = 1;
            return answer;
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&before)->Previous(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    }

    if (At<int>(before, 0x0c) < *key) {
        void* fresh;
        At<void*>(answer, 0x00) = *::nfs::CodeAt<InsertFn>(0x00681c70u)(
            self, &fresh, went_left, y, key);
        At<unsigned char>(answer, 0x04) = 1;
        return answer;
    }

    At<void*>(answer, 0x00) = before;
    At<unsigned char>(answer, 0x04) = 0;
    return answer;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00683350, nfs::stl::InsertUnique_683350);
NFS_DIAGNOSTIC_CODE(0x00683350, nfs::stl::InsertUnique_683350);
