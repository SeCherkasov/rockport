#include "platform/render/math.h"
#if defined(__i386__)
#include "core/hook.h"
#endif
#include "core/original.h"

// Native matrix-transpose bridge used by bTransposeMatrix (0x0045ED30).
// Keep the original two-word stdcall boundary and output aliasing.

namespace nfs::math {

// 0x007E7D58: out, matrix; answers out. stdcall, two words.
void* NFS_STDCALL MatrixTranspose_7e7d58(void* out, const void* matrix) {
    return ::nfs::platform::render::MatrixTranspose(out, matrix);
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x007e7d58, nfs::math::MatrixTranspose_7e7d58);
NFS_DIAGNOSTIC_CODE(0x007e7d58, nfs::math::MatrixTranspose_7e7d58);
#endif
