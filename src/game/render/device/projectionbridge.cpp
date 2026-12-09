#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"

// Native projection/vector bridges used by view setup 0x006E44C0.
// Float scalars retain their raw word arguments at the stdcall boundary;
// these bridges never load them into the FPU.

namespace nfs::render {

// 0x007E7D82, 6 bytes. MatrixOrthoLH: out, width,
// height, near, far (floats); answers out. stdcall, five words, `ret 0x14`.
void* NFS_STDCALL MatrixOrthoLH_7e7d82(void* out, unsigned width,
                                       unsigned height, unsigned near_z,
                                       unsigned far_z) {
    return ::nfs::platform::render::MatrixOrthoLH(out, width, height, near_z,
                                               far_z);
}

// 0x007E7D88, 6 bytes. MatrixPerspectiveLH: out,
// width, height, near, far (floats); answers out. stdcall, five words,
// `ret 0x14`.
void* NFS_STDCALL MatrixPerspectiveLH_7e7d88(void* out, unsigned width,
                                             unsigned height,
                                             unsigned near_z,
                                             unsigned far_z) {
    return ::nfs::platform::render::MatrixPerspectiveLH(out, width, height,
                                                     near_z, far_z);
}

// 0x007E7D8E, 6 bytes. MatrixTranslation: out, x,
// y, z (floats); answers out. stdcall, four words, `ret 0x10`.
void* NFS_STDCALL MatrixTranslation_7e7d8e(void* out, unsigned x,
                                           unsigned y, unsigned z) {
    return ::nfs::platform::render::MatrixTranslation(out, x, y, z);
}

// 0x007E7D94, 6 bytes. Vec3TransformCoordArray:
// out, out stride, vectors, vector stride, matrix, count; answers out.
// stdcall, six words, `ret 0x18`.
void* NFS_STDCALL Vec3TransformCoordArray_7e7d94(void* out,
                                                 unsigned out_stride,
                                                 const void* vectors,
                                                 unsigned stride,
                                                 const void* matrix,
                                                 unsigned count) {
    return ::nfs::platform::render::Vec3TransformCoordArray(out, out_stride, vectors,
                                                    stride, matrix, count);
}

// 0x007E7D9A, 6 bytes. Vec3Normalize: out, vector;
// answers out. stdcall, two words, `ret 0x8`.
void* NFS_STDCALL Vec3Normalize_7e7d9a(void* out, const void* vector) {
    return ::nfs::platform::render::Vec3Normalize(out, vector);
}

// 0x007E7DA0, 6 bytes. Vec3TransformNormal: out,
// vector, matrix; answers out (writes twelve bytes). stdcall, three words,
// `ret 0xC`.
void* NFS_STDCALL Vec3TransformNormal_7e7da0(void* out, const void* vector,
                                             const void* matrix) {
    return ::nfs::platform::render::Vec3TransformNormal(out, vector, matrix);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x007e7d82, nfs::render::MatrixOrthoLH_7e7d82);
NFS_DIAGNOSTIC_CODE(0x007e7d82, nfs::render::MatrixOrthoLH_7e7d82);
NFS_BIND_CODE(0x007e7d88, nfs::render::MatrixPerspectiveLH_7e7d88);
NFS_DIAGNOSTIC_CODE(0x007e7d88, nfs::render::MatrixPerspectiveLH_7e7d88);
NFS_BIND_CODE(0x007e7d8e, nfs::render::MatrixTranslation_7e7d8e);
NFS_DIAGNOSTIC_CODE(0x007e7d8e, nfs::render::MatrixTranslation_7e7d8e);
NFS_BIND_CODE(0x007e7d94, nfs::render::Vec3TransformCoordArray_7e7d94);
NFS_DIAGNOSTIC_CODE(0x007e7d94, nfs::render::Vec3TransformCoordArray_7e7d94);
NFS_BIND_CODE(0x007e7d9a, nfs::render::Vec3Normalize_7e7d9a);
NFS_DIAGNOSTIC_CODE(0x007e7d9a, nfs::render::Vec3Normalize_7e7d9a);
NFS_BIND_CODE(0x007e7da0, nfs::render::Vec3TransformNormal_7e7da0);
NFS_DIAGNOSTIC_CODE(0x007e7da0, nfs::render::Vec3TransformNormal_7e7da0);
