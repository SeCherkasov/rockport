#include "game/math/matrices/matrix.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {

void CopyMatrix4x4_444fe0(void* destination, const void* source) {
    Matrix4::CopyArguments(destination, source);
}

void* NFS_THISCALL CopyMatrixInto(void* destination, const void* source) {
    CopyMatrix4x4_444fe0(destination, source);
    return destination;
}

void Transpose4x4_4665b0(const void* source, void* destination) {
    static_cast<const Matrix4*>(source)->TransposeTo(
        *static_cast<Matrix4*>(destination));
}

void ComposeQuaternions(const float* first, const float* second, float* result) {
    Quaternion::ComposeArguments(first, second, result);
}

// Unlike the older copied-argument preserve thunk, these are addresses of the
// caller's actual cells. The first cell is writable F32 scratch; EDX stays live.
#if defined(__x86_64__)
void QuaternionToAffine(const void* source, void* result) {
    Quaternion::WriteAffineArguments(source, result);
}
#else
__attribute__((naked)) void QuaternionToAffine(const void*, void*) {
    __asm__ volatile(
        "push %%edx\n\t"
        "lea 0xc(%%esp),%%eax\n\t"
        "push %%eax\n\t"
        "lea 0xc(%%esp),%%eax\n\t"
        "push %%eax\n\t"
        "call %P0\n\t"
        "lea 0x8(%%esp),%%esp\n\t"
        "pop %%edx\n\t"
        "ret"
        : : "i"(&Quaternion::WriteAffineArguments));
    __builtin_unreachable();
}

#endif

void MultiplyMatricesBuffered(const void* left, const void* right, void* result) {
    Matrix4::MultiplyArguments(left, right, result);
}

void TransformVector_401670(const void* vector, const void* matrix, void* result) {
    Matrix4::RotateArguments(vector, matrix, result);
}

void TransformPoint(const float* point, const void* matrix, float* result) {
    Matrix4::TransformPointArguments(point, matrix, result);
}

void RotateDirection_5c8c90(const void* matrix, const void* vector, void* result) {
    static_cast<const Matrix4*>(matrix)->RotateDirection(
        static_cast<const float*>(vector), static_cast<float*>(result));
}

void TransformFourVector(const float* vector, const void* matrix, float* result) {
    Matrix4::TransformFourArguments(vector, matrix, result);
}

void NFS_THISCALL TransformArray(const float* matrix, int count,
                                const float* source, float* result) {
    reinterpret_cast<const Matrix4*>(matrix)->TransformPoints3To4(
        static_cast<unsigned>(count), source, result);
}

void NFS_THISCALL TransformArrayNarrowing(const void* matrix, unsigned count,
                                         const void* source, void* result) {
    static_cast<const Matrix4*>(matrix)->TransformPoints4To3(
        count, static_cast<const float*>(source), static_cast<float*>(result));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004665b0, nfs::math::Transpose4x4_4665b0);
NFS_DIAGNOSTIC_CODE(0x004665b0, nfs::math::Transpose4x4_4665b0);
NFS_BIND_CODE(0x004866c0, nfs::math::ComposeQuaternions);
NFS_DIAGNOSTIC_CODE(0x004866c0, nfs::math::ComposeQuaternions);
NFS_BIND_CODE(0x005ca910, nfs::math::QuaternionToAffine);
NFS_DIAGNOSTIC_CODE(0x005ca910, nfs::math::QuaternionToAffine);
NFS_BIND_CODE(0x005ce240, nfs::math::QuaternionToAffine);
NFS_DIAGNOSTIC_CODE(0x005ce240, nfs::math::QuaternionToAffine);
NFS_BIND_CODE(0x005cab00, nfs::math::MultiplyMatricesBuffered);
NFS_DIAGNOSTIC_CODE(0x005cab00, nfs::math::MultiplyMatricesBuffered);

NFS_BIND_CODE(0x00401670, nfs::math::TransformVector_401670);
NFS_DIAGNOSTIC_CODE(0x00401670, nfs::math::TransformVector_401670);
NFS_BIND_CODE(0x00486610, nfs::math::TransformPoint);
NFS_DIAGNOSTIC_CODE(0x00486610, nfs::math::TransformPoint);
NFS_BIND_CODE(0x005c8c90, nfs::math::RotateDirection_5c8c90);
NFS_DIAGNOSTIC_CODE(0x005c8c90, nfs::math::RotateDirection_5c8c90);

NFS_BIND_CODE(0x004fa510, nfs::math::TransformFourVector);
NFS_DIAGNOSTIC_CODE(0x004fa510, nfs::math::TransformFourVector);
NFS_BIND_CODE(0x004fa5d0, nfs::math::TransformFourVector);
NFS_DIAGNOSTIC_CODE(0x004fa5d0, nfs::math::TransformFourVector);

NFS_BIND_CODE(0x00444fe0, nfs::math::CopyMatrix4x4_444fe0);
NFS_DIAGNOSTIC_CODE(0x00444fe0, nfs::math::CopyMatrix4x4_444fe0);
NFS_BIND_CODE(0x00445070, nfs::math::CopyMatrixInto);
NFS_DIAGNOSTIC_CODE(0x00445070, nfs::math::CopyMatrixInto);
NFS_BIND_CODE(0x00445090, nfs::math::CopyMatrixInto);
NFS_DIAGNOSTIC_CODE(0x00445090, nfs::math::CopyMatrixInto);

NFS_BIND_CODE(0x004933e0, nfs::math::TransformArray);
NFS_DIAGNOSTIC_CODE(0x004933e0, nfs::math::TransformArray);
NFS_BIND_CODE(0x00493530, nfs::math::TransformArrayNarrowing);
NFS_DIAGNOSTIC_CODE(0x00493530, nfs::math::TransformArrayNarrowing);
