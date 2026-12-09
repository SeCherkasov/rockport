#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_FASTCALL MatrixToQuaternionFast(const float* matrix, float* result);
void SplitMatrixRows(const void* source, void* rows, void* translation);
}  // namespace nfs::math



// A matrix split into rotation and position, zFoundation.obj neighbours.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005C8BF0, 52 bytes. Nothing in the image refers to it. The matrix is
// split (0x005C89D0, cdecl: matrix, rows, position) into three packed
// rows in a 0x24-byte local and the position; the rows become a
// quaternion (0x005C8A30, fastcall: rows, quaternion) and the position's
// w is 1.0. Cdecl (matrix, quaternion, position), bare `ret`.
using Decompose5c8bf0SplitFn = void(const void* matrix, void* rows,
                                    void* position);
using Decompose5c8bf0RotateFn = void NFS_FASTCALL(const float* rows,
                                                  float* quaternion);

void Decompose_5c8bf0(const void* matrix, float* quaternion,
                      void* position) {
    float rows[9];
    ::nfs::Named<Decompose5c8bf0SplitFn>(&::nfs::math::SplitMatrixRows)(matrix, rows, position);
    ::nfs::Named<Decompose5c8bf0RotateFn>(&::nfs::math::MatrixToQuaternionFast)(rows, quaternion);
    At<unsigned>(position, 0xc) = 0x3f800000u;
}

// 0x005C8BC0, 40 bytes. Nothing in the image refers to it. The same split
// as Decompose_5c8bf0 without touching the position's w afterwards. Cdecl
// (matrix, quaternion, position), bare `ret`.
void DecomposeKeepW_5c8bc0(const void* matrix, float* quaternion,
                           void* position) {
    float rows[9];
    ::nfs::Named<Decompose5c8bf0SplitFn>(&::nfs::math::SplitMatrixRows)(matrix, rows, position);
    ::nfs::Named<Decompose5c8bf0RotateFn>(&::nfs::math::MatrixToQuaternionFast)(rows, quaternion);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x005c8bf0, nfs::math::Decompose_5c8bf0);
NFS_DIAGNOSTIC_CODE(0x005c8bf0, nfs::math::Decompose_5c8bf0);
NFS_BIND_CODE(0x005c8bc0, nfs::math::DecomposeKeepW_5c8bc0);
NFS_DIAGNOSTIC_CODE(0x005c8bc0, nfs::math::DecomposeKeepW_5c8bc0);
