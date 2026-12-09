#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// SplitCell, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

// A coordinate that fell outside the grid. Everything below 0x7FFFFFFF is read
// as "past the far edge" and snaps to the last cell; the rest is a negative
// number seen through unsigned eyes and snaps to zero. The original spells the
// pair twice in each of the two functions below.
inline void ClampToExtent(unsigned* value, unsigned extent) {
    if (*value < extent) { return; }
    *value = *value < 0x7fffffffu ? extent - 1u : 0u;
}

}  // namespace

// 0x00763700. A flat index split into column and row, then both clamped the
// same way. The remainder is taken by subtraction because the original takes it
// by subtraction -- the division's own remainder is gone by then.
void NFS_THISCALL SplitCell_763700(const void* self, unsigned index, unsigned* column,
                                   unsigned* row) {
    const unsigned extent = At<unsigned>(self, 0x1c);
    const unsigned quotient = index / extent;
    *column = quotient;
    *row = index - quotient * extent;
    ClampToExtent(row, At<unsigned>(self, 0x1c));
    ClampToExtent(column, At<unsigned>(self, 0x18));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00763700, nfs::world::SplitCell_763700);
NFS_DIAGNOSTIC_CODE(0x00763700, nfs::world::SplitCell_763700);
