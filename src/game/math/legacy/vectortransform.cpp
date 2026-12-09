#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"

// Native vector-transform bridge used by eMulVector3 (0x006BD940).
// Keep the original three-word stdcall boundary.

namespace nfs::math {

// 0x007E7D6A: out, vector, matrix; answers out. stdcall, ret 0xC.
void* NFS_STDCALL Vec3Transform_7e7d6a(void* out, const void* vector,
                                       const void* matrix) {
    return ::nfs::platform::render::Vec3Transform(out, vector, matrix);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x007e7d6a, nfs::math::Vec3Transform_7e7d6a);
NFS_DIAGNOSTIC_CODE(0x007e7d6a, nfs::math::Vec3Transform_7e7d6a);
