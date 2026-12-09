#include "platform/render/math.h"
#include "core/original.h"
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::render {

// 0x007E7D5E: matrix multiply.
// out, first, second; answers out. stdcall, three words.
void* NFS_STDCALL MatrixMultiply_7e7d5e(void* out, const void* first,
                                        const void* second) {
    return ::nfs::platform::render::MatrixMultiply(out, first, second);
}

// 0x007E7D64: vector transform.
// out, vector, matrix; answers out. stdcall, three words.
void* NFS_STDCALL Vec4Transform_7e7d64(void* out, const void* vector,
                                       const void* matrix) {
    return ::nfs::platform::render::Vec4Transform(out, vector, matrix);
}

} // namespace nfs::render

#if defined(__i386__)
NFS_BIND_CODE(0x007e7d5e, nfs::render::MatrixMultiply_7e7d5e);
NFS_DIAGNOSTIC_CODE(0x007e7d5e, nfs::render::MatrixMultiply_7e7d5e);
NFS_BIND_CODE(0x007e7d64, nfs::render::Vec4Transform_7e7d64);
NFS_DIAGNOSTIC_CODE(0x007e7d64, nfs::render::Vec4Transform_7e7d64);
#endif
