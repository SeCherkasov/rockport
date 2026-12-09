#include "game/math/geometry/geometry_kernels.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// TouchSpheres, zSim.obj.

namespace nfs::math {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The x87 keeps everything at stack width until a store rounds it.
inline long double Wide(float value) { return value; }

}  // namespace

// 0x006EC950. Two spheres asked whether they touch, and where. The answer is
// written into the third argument and the returned byte is zero on every path.
//
// Distance nothing at all is its own case: no direction can be worked out, so
// the normal is set to straight down and the depth is the whole of the first
// radius. What that case writes into +0x70 is written three times over, at the
// same offset each time, and only the last of the three survives -- the two
// before it are dead where they stand. They are kept because they are there.
//
// Otherwise the two must be closer than their radii together, and the point is
// walked back from the second centre along the normal by the overlap. The
// overlap is stored where it stands, four bytes wide, while the register stack
// keeps it whole for the multiplication that follows -- which is why it is not
// read back out of the field.
unsigned char TouchSpheres_6ec950(const void* first, const void* second,
                                  void* out) {
    return ::nfs::math::geometry::TouchSpheres(first,second,out);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006ec950, nfs::math::TouchSpheres_6ec950);
NFS_DIAGNOSTIC_CODE(0x006ec950, nfs::math::TouchSpheres_6ec950);
