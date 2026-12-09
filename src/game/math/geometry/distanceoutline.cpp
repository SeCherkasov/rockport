#include "game/math/geometry/geometry_kernels.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {

// 0x007248A0: thiscall, one stack word, RET4, ST0 loaded from the best FLOAT slot.
// Keep the original x87 evaluation and each FLOAT spill in order. C++ float
// intermediates retained excess precision and changed seven installed-ring
// fractional queries. Calls retain the original bbox, ring and normalization ABI.
float NFS_THISCALL DistanceToOutline_7248a0(void* self,const float* point) {
    const auto* shape=static_cast<const unsigned char*>(self);
    return geometry::OutlineDistance(reinterpret_cast<const float*>(shape+0x0c),
        reinterpret_cast<const float*>(shape+0x14),reinterpret_cast<const signed char*>(shape+0x0a),
        shape+0x24,point,false,0.0f);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x007248a0, nfs::math::DistanceToOutline_7248a0);
NFS_DIAGNOSTIC_CODE(0x007248a0, nfs::math::DistanceToOutline_7248a0);
