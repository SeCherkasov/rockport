#pragma once

#include "platform/legacy_abi.h"

namespace nfs::platform::render {

// Matrix/vector records are float arrays. Projection/translation scalars pass
// as their original 32-bit float words, without an intermediate FPU load.
void* NFS_PLATFORM_CALL MatrixMultiply(void* out, const void* first,
                                      const void* second);
void* NFS_PLATFORM_CALL MatrixTranspose(void* out, const void* matrix);
void* NFS_PLATFORM_CALL MatrixInverse(void* out, void* determinant,
                                     const void* matrix);
void* NFS_PLATFORM_CALL Vec3Transform(void* out, const void* vector,
                                     const void* matrix);
void* NFS_PLATFORM_CALL Vec4Transform(void* out, const void* vector,
                                     const void* matrix);
void* NFS_PLATFORM_CALL MatrixOrthoLH(void* out, unsigned width,
                                    unsigned height, unsigned nearZ,
                                    unsigned farZ);
void* NFS_PLATFORM_CALL MatrixPerspectiveLH(void* out, unsigned width,
                                          unsigned height, unsigned nearZ,
                                          unsigned farZ);
void* NFS_PLATFORM_CALL MatrixTranslation(void* out, unsigned x, unsigned y,
                                        unsigned z);
void* NFS_PLATFORM_CALL Vec3TransformCoordArray(void* out, unsigned outStride,
                                              const void* vectors,
                                              unsigned stride,
                                              const void* matrix,
                                              unsigned count);
void* NFS_PLATFORM_CALL Vec3Normalize(void* out, const void* vector);
void* NFS_PLATFORM_CALL Vec3TransformNormal(void* out, const void* vector,
                                           const void* matrix);

} // namespace nfs::platform::render
