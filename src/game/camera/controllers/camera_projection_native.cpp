#if defined(__x86_64__)
#include "core/hook.h"
#include "game/camera/controllers/camera_motion_projection.h"
#include "game/camera/legacy/tcubic3d.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstdint>
namespace nfs::math {
float* MultiplyAdd3IntoFirst(float*, const float*, const float*, float);
void* eMulVector(void*, const void*, const void*);
void* eMulVector3(void*, const void*, const void*);
}
namespace nfs::camera {
namespace {
const float* VectorAt(void* target, unsigned offset) {
    return reinterpret_cast<const float*>(static_cast<unsigned char*>(target) + offset);
}
void Scale(const float* vector, const float* const volatile& referenceCell,
           const volatile unsigned& scaleCell, float* output) {
    math::WithPrecision([&]<class Real>() {
        const auto* input = static_cast<const volatile float*>(vector);
        math::Calculation x = input[0];
        unsigned zWord = std::bit_cast<unsigned>(static_cast<float>(input[2]));
        math::Calculation y = input[1];
        const float* const reference = referenceCell;
        if (reference) {
            x = math::RoundCalculation<Real>(x - math::Calculation(reference[0]));
            y = math::RoundCalculation<Real>(y - math::Calculation(reference[1]));
            volatile float z = static_cast<float>(math::RoundCalculation<Real>(
                math::Calculation(std::bit_cast<float>(zWord)) - math::Calculation(reference[2])));
            zWord = std::bit_cast<unsigned>(static_cast<float>(z));
        }
        const float scale = std::bit_cast<float>(static_cast<unsigned>(scaleCell));
        auto* out = static_cast<volatile float*>(output);
        out[3] = 0.0f;
        out[0] = static_cast<float>(math::RoundCalculation<Real>(x * math::Calculation(scale)));
        out[1] = static_cast<float>(math::RoundCalculation<Real>(y * math::Calculation(scale)));
        out[2] = static_cast<float>(math::RoundCalculation<Real>(math::Calculation(std::bit_cast<float>(zWord)) * math::Calculation(scale)));
    });
}
}
void CameraMotionProjection::Extrapolate(unsigned position, unsigned direction) {
    void* const target = owner_.target;
    for (float& component : extrapolated_) component = 0.0f;
    math::MultiplyAdd3IntoFirst(extrapolated_, VectorAt(target, position), VectorAt(target, direction), 0.033333335f);
    basis_ = incoming_.basis;
    if (basis_) math::eMulVector3(extrapolated_, basis_, extrapolated_);
}
void CameraMotionProjection::PublishPosition() {
    sink_ = incoming_.sink;
    sink_->PublishCurrentVector(extrapolated_);
}
void CameraMotionProjection::ScaleDirection(unsigned direction) {
    const float* const vector = VectorAt(owner_.target, direction);
    Scale(vector, incoming_.reference, sink_->axis[0].valueWord, slope_);
    if (basis_) math::eMulVector(slope_, basis_, slope_);
}
void CameraMotionProjection::PublishSlope() { sink_->PublishSlopeVector(slope_); }
void CameraMotionProjection::Publish(Channel channel) {
    const unsigned position = channel == Channel::Eye ? 0x40 : 0x60;
    const unsigned direction = channel == Channel::Eye ? 0x200 : 0x220;
    Extrapolate(position, direction); PublishPosition(); ScaleDirection(direction); PublishSlope();
}
void NFS_THISCALL ProjectCameraEyeMotion(CameraMover* owner, CameraMotionCurves3* sink,
                                       const void* basis, const float* reference) {
    CameraProjectionArguments args{sink, basis, reference};
    CameraMotionProjection(*owner, args).Publish(CameraMotionProjection::Channel::Eye);
}
void NFS_THISCALL ProjectCameraLookMotion(CameraMover* owner, CameraMotionCurves3* sink,
                                        const void* basis, const float* reference) {
    CameraProjectionArguments args{sink, basis, reference};
    CameraMotionProjection(*owner, args).Publish(CameraMotionProjection::Channel::Look);
}
unsigned CameraMover::AnchorId() {
    struct Record { unsigned char unknown00[0x94]; volatile unsigned id; };
    using Reply = Record* (*)(void*);
    auto* const callbacks = reinterpret_cast<const Reply*>(table);
    Record* const anchor = callbacks[4](this);
    return anchor ? anchor->id : 0;
}
void CameraMover::SeedCubic(CubicChannel channel, tCubic3D* const volatile& cubicCell,
        const void* const volatile& matrixCell, const float* const volatile& offsetCell) {
    const unsigned position = channel == CubicChannel::Eye ? 0x40 : 0x60;
    const unsigned direction = channel == CubicChannel::Eye ? 0x200 : 0x220;
    void* const initial = target;
    float value[4];
    math::MultiplyAdd3IntoFirst(value, VectorAt(initial, position), VectorAt(initial, direction), 0.033333335f);
    const void* const matrix = matrixCell;
    if (matrix) math::eMulVector3(value, matrix, value);
    auto* const cubic = reinterpret_cast<CameraMotionCurves3*>(cubicCell);
    cubic->PublishCurrentVector(value);
    const float* const velocity = VectorAt(target, direction);
    float slope[4];
    Scale(velocity, offsetCell, cubic->axis[0].valueWord, slope);
    if (matrix) math::eMulVector(slope, matrix, slope);
    cubic->PublishSlopeVector(slope);
}
void CameraMover::SeedEyeCubic(tCubic3D* const volatile& cubic,
        const void* const volatile& matrix, const float* const volatile& offset) {
    SeedCubic(CubicChannel::Eye, cubic, matrix, offset);
}
void CameraMover::SeedLookCubic(tCubic3D* const volatile& cubic,
        const void* const volatile& matrix, const float* const volatile& offset) {
    SeedCubic(CubicChannel::Look, cubic, matrix, offset);
}
float* NFS_THISCALL GetCameraLookPosition(const CameraMover* mover) {
    return const_cast<float*>(VectorAt(mover->target, 0x60));
}
unsigned NFS_THISCALL GetAnchorID_468bc0(void* self) { return static_cast<CameraMover*>(self)->AnchorId(); }
void NFS_THISCALL SeedEyeCubic_468c50(void* self, tCubic3D* cubic, const void* matrix, const float* offset) {
    tCubic3D* volatile cubicCell = cubic; const void* volatile matrixCell = matrix; const float* volatile offsetCell = offset;
    static_cast<CameraMover*>(self)->SeedEyeCubic(cubicCell, matrixCell, offsetCell);
}
void NFS_THISCALL SeedLookCubic_468d30(void* self, tCubic3D* cubic, const void* matrix, const float* offset) {
    tCubic3D* volatile cubicCell = cubic; const void* volatile matrixCell = matrix; const float* volatile offsetCell = offset;
    static_cast<CameraMover*>(self)->SeedLookCubic(cubicCell, matrixCell, offsetCell);
}
} // namespace nfs::camera
NFS_BIND_CODE(0x0046DA10, nfs::camera::ProjectCameraEyeMotion);
NFS_DIAGNOSTIC_CODE(0x0046DA10, nfs::camera::ProjectCameraEyeMotion);
NFS_BIND_CODE(0x0046DB30, nfs::camera::ProjectCameraLookMotion);
NFS_DIAGNOSTIC_CODE(0x0046DB30, nfs::camera::ProjectCameraLookMotion);
NFS_BIND_CODE(0x00468020, nfs::camera::GetCameraLookPosition);
NFS_DIAGNOSTIC_CODE(0x00468020, nfs::camera::GetCameraLookPosition);
NFS_BIND_CODE(0x00468BC0, nfs::camera::GetAnchorID_468bc0);
NFS_DIAGNOSTIC_CODE(0x00468BC0, nfs::camera::GetAnchorID_468bc0);
NFS_BIND_CODE(0x00468C50, nfs::camera::SeedEyeCubic_468c50);
NFS_DIAGNOSTIC_CODE(0x00468C50, nfs::camera::SeedEyeCubic_468c50);
NFS_BIND_CODE(0x00468D30, nfs::camera::SeedLookCubic_468d30);
NFS_DIAGNOSTIC_CODE(0x00468D30, nfs::camera::SeedLookCubic_468d30);
#endif
