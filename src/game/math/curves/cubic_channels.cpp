#include "core/hook.h"
#include "core/original.h"
#include "game/math/curves/curve_search.h"

namespace nfs::math {

// 0x00651980 updates the three adjacent cubic channels in axis order.
void NFS_THISCALL tCubic3D_Update(void* self, float step, float speed, float acceleration) {
    auto* channel = static_cast<unsigned char*>(self);
    for (unsigned axis = 0; axis < 3; ++axis) {
        tCubic1D_Update(channel + axis * 0x2c, step, speed, acceleration);
    }
}
} // namespace nfs::math

NFS_BIND_CODE(0x00651980, nfs::math::tCubic3D_Update);
NFS_DIAGNOSTIC_CODE(0x00651980, nfs::math::tCubic3D_Update);
