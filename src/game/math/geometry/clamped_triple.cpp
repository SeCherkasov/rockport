#include "game/math/geometry/legacy_geometry.h"

namespace nfs::math {
// 0x006E83A0: unordered selects the upper bound, and negative zero survives.
void NFS_MATH_THISCALL PublishClampedTriple(void* self, float value) {
    float held = value;
    if (!(value < 1.0f))
        held = 1.0f;
    else if (0.0f > value)
        held = 0.0f;
    auto* const output = static_cast<float*>(self);
    output[0] = held;
    output[1] = held;
    output[2] = held;
}
} // namespace nfs::math

#if defined(__i386__)
#include "core/hook.h"
NFS_BIND_CODE(0x006e83a0, nfs::math::PublishClampedTriple);
NFS_DIAGNOSTIC_CODE(0x006e83a0, nfs::math::PublishClampedTriple);
#endif
