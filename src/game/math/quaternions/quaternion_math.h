#pragma once

#if defined(__i386__)
#define NFS_QUAT_THISCALL __attribute__((thiscall))
#else
#define NFS_QUAT_THISCALL
#endif

namespace nfs::math {

// Borrowed quaternion/vector/matrix storage retains the original float layout.
void MultiplyQuaternions(const float* left, const float* right, float* result);
void NormaliseQuaternionInPlace(float* quaternion);
void RestoreQuaternionScalar(int negative, float* quaternion);
void QuaternionFromEulerAngles(const float* angles, float* result);
float* NFS_QUAT_THISCALL PublishQuaternionProduct(const void* self, float* result,
                                                const float* other);
void CombineQuaternions(float* result, const float* first, const float* second);
void QuaternionToRows(const void* quaternion, void* result);
void QuaternionToColumns(const void* quaternion, void* result);
void TurnVectorByQuaternion(const void* quaternion, const void* vector,
                            void* result);
void TurnPointByQuaternion(const void* quaternion, const void* vector,
                           void* result);
void NFS_QUAT_THISCALL QuaternionSelfToAffine(const void* self, void* result);
void NFS_QUAT_THISCALL FEQuaternion_GetMatrix(const void* self, void* result);
void ScaledQuaternionToAffine(const void* scale, const void* quaternion,
                              const void* place, void* result);
void NFS_QUAT_THISCALL QuaternionArgsToAffine(
    void* self, float first, float second, float third, float fourth,
    int placeAlong, int placeAcross, int placeThrough);
void NFS_QUAT_THISCALL ScaledQuaternionArgsToAffine(
    void* self, float scaleAlong, float scaleAcross, float scaleThrough,
    float first, float second, float third, float fourth,
    int placeAlong, int placeAcross, int placeThrough);
void QuaternionFromRows(void* result, const void* rows);
void RotateByQuaternion(const void* turn, const void* vector, void* result);
void RotateByQuaternionAndOffset(const void* turn, const void* vector,
                                 const void* place, void* result);

void EulerToQuaternion_6e91c0(const void* angles, void* result);
void QuaternionToAffine_471960(void* result, const void* quaternion);
void QuaternionToTurns(const void* quaternion, void* result);
void MatrixToTurns(const void* affine, void* result);
void SlerpThenTurn_5b54d0(const float* from, const float* to, float mix,
                         const float* turn, float* out);

} // namespace nfs::math

namespace nfs::car {
void* NFS_QUAT_THISCALL Between_48ad40(float* self, const float* from,
                                     const float* to);
}
namespace nfs::world {
void NFS_QUAT_THISCALL BuildDeltaAxis_76c3e0(float* self, const float* from,
                                          const float* to);
}
namespace nfs::sweep39 {
void ReadEulerTripleAsQuaternion_4995d0(const float** cursor, float* result);
}

#undef NFS_QUAT_THISCALL
