#include "core/hook.h"
#include "core/original.h"

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

}  // namespace

namespace nfs::race {

// 0x005DC260 -- one cell of a grid of sixteen columns held inside the object
// at +0x19BC. Neither index is checked, and the row is scaled by sixteen
// rather than by the row length the object carries elsewhere: the grid is
// fixed-width by construction.
void NFS_THISCALL StoreGridCell_5dc260(void* self, unsigned row,
                                       unsigned column, float value) {
    At<float>(self, 0x19bcu + (row * 16u + column) * 4u) = value;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005dc260, nfs::race::StoreGridCell_5dc260);
NFS_DIAGNOSTIC_CODE(0x005dc260, nfs::race::StoreGridCell_5dc260);
