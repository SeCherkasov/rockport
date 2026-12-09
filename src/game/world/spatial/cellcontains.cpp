#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

// An unreferenced grid test between world/world2helpers2.cpp and
// world/triggertouch.cpp: whether a world point falls inside the cell whose
// integer corner the object holds. Placed by those neighbours.

namespace nfs::world {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

}  // namespace

// 0x00770160, 108 bytes. Each coordinate of the point times 0.2
// (0x00895074), wide, is truncated by _ftol (0x007C4B80) in the order x, y,
// z. With half = 1 << level, the three offsets corner - coordinate + half
// (+0x04 y, +0x08 z, +0x00 x) are or-ed together and shifted right by
// level + 1 (`sar`); the answer is 1 when nothing is left, else 0 (full
// eax; the original leaves it in al). Thiscall, two words, `ret 0x8`.
unsigned NFS_THISCALL Contains_770160(const int* self, const float* point,
                                      int level) {
    const float scale = Global<const float>(NFS_AT(sharedFloat0p2));
    const int x = static_cast<int>(
        ::nfs::math::IntegerConversion::ToInt64(Wide(point[0]) * scale));
    const int y = static_cast<int>(
        ::nfs::math::IntegerConversion::ToInt64(Wide(point[1]) * scale));
    const int z = static_cast<int>(
        ::nfs::math::IntegerConversion::ToInt64(Wide(point[2]) * scale));
    const int half = 1 << (level & 31);
    const int spread =
        (self[1] - y + half) | (self[2] - z + half) | (self[0] - x + half);
    return (spread >> ((level + 1) & 31)) == 0 ? 1u : 0u;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00770160, nfs::world::Contains_770160);
NFS_DIAGNOSTIC_CODE(0x00770160, nfs::world::Contains_770160);

#else
#include "game/world/spatial/grid_queries.h"
namespace nfs::world {
unsigned Contains_770160(const int* corner,const float* point,int level) {
    return GridCellContains(corner,point,level);
}
}
#endif
