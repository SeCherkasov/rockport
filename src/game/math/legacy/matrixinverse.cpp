#include "platform/render/math.h"
#if defined(__i386__)
#include "core/hook.h"
#endif
#include "core/original.h"

// Native matrix-inverse bridge. The original entry takes three stdcall
// words; the determinant output is optional and may be null.

namespace nfs::math {

// 0x007E7D70: out, determinant out (0x006BDE40 passes null), matrix.
// Answers out or null; stdcall, three words, ret 0xC.
void* NFS_STDCALL MatrixInverse_7e7d70(void* out, void* determinant,
                                       const void* matrix) {
    return ::nfs::platform::render::MatrixInverse(out, determinant, matrix);
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x007e7d70, nfs::math::MatrixInverse_7e7d70);
NFS_DIAGNOSTIC_CODE(0x007e7d70, nfs::math::MatrixInverse_7e7d70);
#endif
