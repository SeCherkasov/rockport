#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Leaves between 0x004528F0 and 0x00649A40: two table lookups, a bit run
// written across a dword boundary, three small resets of an object's own
// fields, two searches down an implicit binary tree, a smallest-value scan, a
// held-entry scan and a record copied out of an indexed array. None of them
// calls anything.
//
// 0x00629C60 and 0x00629CC0 differ in the stride of the array and in where the
// key sits inside an entry, so they are one template with those two as its
// parameters.

namespace nfs::stl {

namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x00629C60 and 0x00629CC0. The key looked for down an implicit binary tree:
// the array is the tree laid out level by level, so a step is `index * 2 + 1`
// with one added when the key wanted stands above the one found. The walk stops
// on the key itself or on the first index past the array, and the index is the
// answer either way.
template <unsigned Stride, unsigned KeyAt>
unsigned DescendForKey(unsigned count, const void* table, unsigned key) {
    unsigned index = 0u;
    if (count == 0u) {
        return index;
    }
    do {
        const unsigned found = At<unsigned>(table, index * Stride + KeyAt);
        if (found == key) {
            break;
        }
        index = (found < key ? 1u : 0u) + index * 2u + 1u;
    } while (index < count);
    return index;
}
NFS_BIND_CODE(0x00629c60, (nfs::stl::DescendForKey<0x4u, 0x0u>));
NFS_DIAGNOSTIC_CODE(0x00629c60, (nfs::stl::DescendForKey<0x4u, 0x0u>));
NFS_BIND_CODE(0x00629cc0, (nfs::stl::DescendForKey<0x14u, 0x4u>));
NFS_DIAGNOSTIC_CODE(0x00629cc0, (nfs::stl::DescendForKey<0x14u, 0x4u>));

}  // namespace nfs::stl
