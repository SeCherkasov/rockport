#if defined(__x86_64__)
#include "game/camera/controllers/cubic_camera_numeric_runtime.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include "core/hook.h"
#include <bit>
#include <cstdint>
#include <cstring>

namespace nfs::camera {
namespace {
CubicCameraCurveTables* tables;
template<class T> T Read(const void* object, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(object) + offset, sizeof value);
    return value;
}
}
void SetCubicCameraCurveTables(CubicCameraCurveTables& value) { tables = &value; }

void CubicCameraMover::SampleAcceleration(float* result) {
    auto* fields = static_cast<volatile CubicCameraMover*>(this);
    CubicCameraSampleTable curve{5, -30, 30, std::bit_cast<float>(0x3d888889u), tables->acceleration};
    for (unsigned i = 0; i < 3; ++i) {
        void* const anchor = fields->field_80;
        const float time = Read<float>(anchor, 0x40 + 4 * i);
        world::Sample_46f410(&curve, result + i, time);
    }
    math::WithPrecision([&]<class Real>() {
        auto* output = static_cast<volatile float*>(result);
        for (unsigned i = 0; i < 3; ++i)
            output[i] = math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(output[i]) * 30.0));
    });
}
void NFS_THISCALL CubicCameraMover_CameraAccelCurve(void* self, float* result) {
    static_cast<CubicCameraMover*>(self)->SampleAcceleration(result);
}

std::uintptr_t CubicCameraMover::ScaleByCurveBorrowed(CubicCameraMover* self,
    float* const volatile& actualVector, std::uintptr_t incomingReply) {
    auto* fields = static_cast<volatile CubicCameraMover*>(self);
    void* const anchor = fields->receiverAnchor;
    return math::WithPrecision([&]<class Real>() {
        const auto range = math::Calculation(Read<float>(anchor, 0x14));
        // The unordered branch samples; an ordered nonpositive range exits.
        if (range <= 0) return incomingReply;
        CubicCameraSampleTable curve{5, 0, math::StoreCalculation32(range),
            math::StoreCalculation32(math::RoundCalculation<Real>(4.0 / range)), tables->rangeScale};
        float factors[2];
        CubicCameraSampleTable::ReadVector2(&curve, factors, Read<float>(anchor, 0x10));
        const auto first = math::Calculation(factors[0]);
        float* const vector = actualVector;
        vector[0] = math::StoreCalculation32(math::RoundCalculation<Real>(first * math::Calculation(vector[0])));
        vector[2] = math::StoreCalculation32(math::RoundCalculation<Real>(math::Calculation(factors[1]) * vector[2]));
        return reinterpret_cast<std::uintptr_t>(vector);
    });
}
std::uintptr_t CubicCameraMover::ScaleByCurve(float* vector, std::uintptr_t incomingReply) {
    float* volatile cell = vector;
    return ScaleByCurveBorrowed(this, cell, incomingReply);
}
std::uintptr_t NFS_THISCALL CubicCameraMover::ScaleByCurveEntry(CubicCameraMover* self, float* vector) {
    return self->ScaleByCurve(vector);
}

void NFS_THISCALL PublishCameraFovMotion(CameraMover* owner, CameraMotionCurve* receiver) {
    const void* const source = owner->target;
    const auto wide = math::Calculation(Read<unsigned short>(source, 0x284));
    const auto narrow = math::Calculation(Read<unsigned short>(source, 0xc4));
    math::WithPrecision([&]<class Real>() {
        const auto product = math::RoundCalculation<Real>(wide * math::Calculation(std::bit_cast<float>(0x3d088889u)));
        const auto first = math::RoundCalculation<Real>(narrow + product);
        const float second = math::StoreCalculation32(math::RoundCalculation<Real>(wide *
            math::Calculation(std::bit_cast<float>(static_cast<unsigned>(receiver->valueWord)))));
        receiver->currentValueWord = std::bit_cast<unsigned>(math::StoreCalculation32(first));
        if (first != math::Calculation(std::bit_cast<float>(static_cast<unsigned>(receiver->targetValueWord))))
            receiver->phase = 2;
        const float targetSlope = std::bit_cast<float>(static_cast<unsigned>(receiver->targetSlopeWord));
        receiver->currentSlopeWord = std::bit_cast<unsigned>(second);
        if (second != targetSlope) receiver->phase = 2;
    });
}
}
namespace nfs::math {
void NFS_THISCALL PublishViewportMetrics(void* self, void* target) {
    camera::PublishCameraFovMotion(static_cast<camera::CameraMover*>(self), static_cast<camera::CameraMotionCurve*>(target));
}
}
NFS_BIND_CODE(0x0047cdd0, nfs::camera::CubicCameraMover_CameraAccelCurve);
NFS_DIAGNOSTIC_CODE(0x0047cdd0, nfs::camera::CubicCameraMover_CameraAccelCurve);
NFS_BIND_CODE(0x0047ce80, nfs::camera::CubicCameraMover::ScaleByCurveEntry);
NFS_DIAGNOSTIC_CODE(0x0047ce80, nfs::camera::CubicCameraMover::ScaleByCurveEntry);
NFS_BIND_CODE(0x00468be0, nfs::math::PublishViewportMetrics);
NFS_DIAGNOSTIC_CODE(0x00468be0, nfs::math::PublishViewportMetrics);
NFS_BIND_CODE(0x0046dca0, nfs::math::PublishViewportMetrics);
NFS_DIAGNOSTIC_CODE(0x0046dca0, nfs::math::PublishViewportMetrics);
#endif
