#if defined(__x86_64__)
#include "game/camera/controllers/cubic_camera_receivers_runtime.h"
#include "game/camera/controllers/camera_motion_curves.h"
#include "game/camera/controllers/cubic_camera_aim_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/geometry/native_legacy_geometry.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/vectors/vector_middle.h"
#include <initializer_list>
#include "game/math/scalar/sine.h"
#include "core/hook.h"
#include <bit>
#include <cstring>
namespace nfs::camera {
void* InvertRigidTransform_6bde60(void*, const void*);
namespace {
template<class T> T Read(const void* object, unsigned offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(object) + offset, sizeof value);
    return value;
}
const float* Vector(const void* object, unsigned offset) {
    return reinterpret_cast<const float*>(static_cast<const char*>(object) + offset);
}
bool Linked(short kind) { return kind == 2 || kind == 3 || kind == 4 || kind == 6 || kind == 5; }
template<class Real> math::Calculation R(math::Calculation value) { return math::RoundCalculation<Real>(value); }
float F(math::Calculation value) { return math::StoreCalculation32(value); }
void RewindAim(CameraMotionCurves3& receiver) {
    for (auto& axis : receiver.axis) {
        const unsigned value = axis.targetValueWord;
        const unsigned slope = axis.targetSlopeWord;
        axis.currentValueWord = value;
        axis.currentSlopeWord = slope;
        axis.phase = 0;
    }
}
}
void CubicCameraMover::ResetAimToTarget() {
    void* const anchor = receiverAnchor;
    if (!anchor) return;
    aimReceiver->PublishTargetVector(Vector(anchor, 0x50));
    RewindAim(*aimReceiver);
}
void CubicCameraMover::BlendAimRequest(const CameraReceiverRecord* record,
    const volatile unsigned& actualFinish) {
    if (!record || !Linked(record->kind)) { ResetAimToTarget(); return; }
    const auto* const anchor=receiverAnchor;
    const float velocity[3]{Read<float>(anchor,0),Read<float>(anchor,4),Read<float>(anchor,8)};
    float direction[3];
    BlendLinkedAim(direction,velocity,Vector(anchor,0x50),Read<float>(anchor,0x10),
        receiverRuntime->blendGraph,receiverRuntime->clock,requestStamp);
    aimReceiver->PublishTargetVector(direction);
    if ((actualFinish & 0xffu) != 0) aimReceiver->Rewind();
}
void CubicCameraMover::BuildReceiverTransform(float* const volatile& actualMatrix) {
    const bool linked = receiverRuntime->linked(receiverRuntime->context, *this);
    float* const matrix = actualMatrix;
    if (linked) {
        CameraMotionCurves3* const receiver=aimReceiver;
        const float direction[3]{std::bit_cast<float>(static_cast<unsigned>(receiver->axis[0].currentValueWord)),
            F(std::bit_cast<float>(static_cast<unsigned>(receiver->axis[1].currentValueWord))),
            F(std::bit_cast<float>(static_cast<unsigned>(receiver->axis[2].currentValueWord)))};
        BuildLinkedAimTransform(matrix,direction,Vector(receiverAnchor,0x20));
    } else {
        const void* const anchor = receiverAnchor;
        math::ComposeTransform(matrix, Vector(anchor, 0x50), Vector(anchor, 0x20));
        if (Read<float>(receiverAnchor, 0x78) < 0) {
            math::WithPrecision([&]<class Real>() {
                for (unsigned i = 4; i < 12; ++i) matrix[i] = F(R<Real>(math::Calculation(matrix[i]) * -1.0));
            });
        }
    }
}
void CubicCameraMover::UpdateReceiverStamps() {
    if (Read<unsigned char>(receiverAnchor, 0xc0) != 0) requestStamp = receiverRuntime->clock;
    if (CameraEntryEncloses(*this, *receiverRuntime->enclosure)) enclosureStamp = receiverRuntime->clock;
}
void CubicCameraMover::PublishRoll(const CameraReceiverRecord* record, bool linked) {
    unsigned roll = record->roll;
    if (linked) {
        void* const anchor = receiverAnchor;
        if (Read<unsigned char>(anchor, 0xbc) != 0 && Read<float>(anchor, 0x10) > 0)
            roll += receiverRuntime->rollOffset;
    }
    const auto angle = math::Calculation(static_cast<unsigned short>(roll));
    CameraMotionCurve* const receiver = rollReceiver;
    receiver->targetValueWord = std::bit_cast<unsigned>(F(angle));
    if (angle != math::Calculation(std::bit_cast<float>(static_cast<unsigned>(receiver->currentValueWord)))) receiver->phase = 2;
}
void CubicCameraMover::RewindReceivers(bool linked) {
    if (povTransitionPending != 0 || !linked) {
        upReceiver->Rewind();
        CameraMotionCurve* const roll = rollReceiver;
        roll->currentValueWord = roll->targetValueWord;
        roll->currentSlopeWord = roll->targetSlopeWord;
        roll->phase = 0;
        eyeReceiver->Rewind();
        lookReceiver->Rewind();
    }
    if (povTransitionPending != 0) receiverRuntime->flushAccumulation(receiverRuntime->context);
}
void CubicCameraMover::RefreshReceivers(float* const volatile& actualMatrix,
    const CameraReceiverRecord* record, const CameraReceiverTuning* const volatile& actualTuning,
    const volatile unsigned& actualFinish) {
    const bool linked = Linked(record->kind);
    UpdateReceiverStamps();
    BlendCubicCameraAim(this, record, actualFinish);
    float* const matrix = actualMatrix;
    BuildCubicCameraTransform(this, matrix);
    float inverse[16], carried[4]{};
    InvertRigidTransform_6bde60(inverse, matrix);
    if (field_a0 != 0) {
        const void* const acceleration = field_e0;
        const unsigned x = Read<unsigned>(acceleration, 0x20);
        carried[1] = F(Read<float>(acceleration, 0x24));
        std::memcpy(carried, &x, 4);
        carried[2] = F(Read<float>(acceleration, 0x28));
        math::eMulVector(carried, inverse, carried);
    }
    math::WithPrecision([&]<class Real>() {
        float basis[3];
        unsigned turn;
        if (receiverRuntime->basisOverrideByte != 0 || receiverRuntime->basisOverride != 0) {
            for (unsigned i = 0; i < 3; ++i) basis[i] = receiverRuntime->defaultBasis[i];
            turn = receiverRuntime->defaultTurn;
        } else {
            basis[0] = std::bit_cast<float>(static_cast<unsigned>(record->basisXWord));
            basis[1] = std::bit_cast<float>(static_cast<unsigned>(record->basisYWord));
            basis[2] = std::bit_cast<float>(static_cast<unsigned>(record->basisZWord));
            ScaleByCurve(basis);
            turn = record->turn;
        }
        const float sine = F(math::SineOfPackedAngle(static_cast<unsigned short>(turn)));
        const auto tangent = R<Real>(math::Calculation(sine) / math::CosineOfPackedAngle(turn));
        float lifted, dropped;
        if (linked) { dropped = 0; lifted = F(R<Real>(R<Real>(tangent * basis[0]) + basis[2])); }
        else { lifted = F(R<Real>(math::Calculation(basis[2]) - tangent)); dropped = F(R<Real>(math::Calculation(basis[0]) + 1.0)); }
        const CameraReceiverTuning* const tuning = actualTuning;
        float eye[3], look[3], up[3]{0, 0, 1};
        for (unsigned i = 0; i < 3; ++i) eye[i] = F(R<Real>(math::Calculation(carried[i]) * tuning->eyeScale[i]));
        math::ClampVectorBetween(eye, tuning->eyeLow, tuning->eyeHigh);
        if (linked && field_a1 == 0 && basis[0] < 0 && eye[0] > 0) eye[0] = 0;
        eye[0] = F(R<Real>(math::Calculation(eye[0]) + basis[0]));
        CameraMotionCurves3* const eyeSink = eyeReceiver;
        eye[1] = F(R<Real>(math::Calculation(eye[1]) + basis[1]));
        eye[2] = F(R<Real>(math::Calculation(eye[2]) + basis[2]));
        eyeSink->PublishTargetVector(eye);
        for (unsigned i = 0; i < 3; ++i) look[i] = F(R<Real>(math::Calculation(carried[i]) * tuning->lookScale[i]));
        math::ClampVectorBetween(look, tuning->lookLow, tuning->lookHigh);
        const unsigned lookY = std::bit_cast<unsigned>(look[1]);
        CameraMotionCurves3* const lookSink = lookReceiver;
        look[0] = F(R<Real>(math::Calculation(look[0]) + dropped));
        look[1] = std::bit_cast<float>(lookY);
        look[2] = F(R<Real>(math::Calculation(look[2]) + lifted));
        lookSink->PublishTargetVector(look);
        if (record->useAcceleration != 0) {
            const void* const acceleration = field_e0;
            const auto x = R<Real>(math::Calculation(tuning->upScale[0]) * Read<float>(acceleration, 0x20));
            const float y = F(R<Real>(math::Calculation(tuning->upScale[1]) * Read<float>(acceleration, 0x24)));
            basis[2] = F(R<Real>(math::Calculation(tuning->upScale[2]) * Read<float>(acceleration, 0x28)));
            up[0] = F(x);
            up[1] = y;
            up[2] = F(R<Real>(math::Calculation(basis[2]) + 1.0));
            math::ClampVectorBetween(up, tuning->upLow, tuning->upHigh);
        }
        void* const anchor = receiverAnchor;
        if (Read<float>(anchor, 0x10) > 5) {
            const float* const pull = AccumulateCameraNearbyPull(*receiverRuntime->nearbyPull, Vector(anchor, 0x20), Vector(anchor, 0));
            const auto y = math::Calculation(pull[1]), z = math::Calculation(pull[2]);
            up[0] = F(R<Real>(math::Calculation(up[0]) + pull[0]));
            up[1] = F(R<Real>(math::Calculation(up[1]) + y));
            up[2] = F(R<Real>(math::Calculation(up[2]) + z));
        }
        math::NormaliseThree(up, up);
        upReceiver->PublishTargetVector(up);
    });
    PublishRoll(record, linked);
    RewindReceivers(linked);
}
void NFS_THISCALL BlendCubicCameraAim(CubicCameraMover* owner, const CameraReceiverRecord* record, unsigned finish) { owner->BlendAimRequest(record, finish); }
void NFS_THISCALL BuildCubicCameraTransform(CubicCameraMover* owner, float* matrix) { owner->BuildReceiverTransform(matrix); }
void NFS_THISCALL RefreshCubicCameraReceivers(CubicCameraMover* owner, float* matrix,
    const CameraReceiverRecord* record, const CameraReceiverTuning* tuning, unsigned finish) {
    owner->RefreshReceivers(matrix, record, tuning, finish);
}
}
NFS_BIND_CODE(0x0046b1f0, nfs::camera::BlendCubicCameraAim);
NFS_DIAGNOSTIC_CODE(0x0046b1f0, nfs::camera::BlendCubicCameraAim);
NFS_BIND_CODE(0x0046b410, nfs::camera::BuildCubicCameraTransform);
NFS_DIAGNOSTIC_CODE(0x0046b410, nfs::camera::BuildCubicCameraTransform);
NFS_BIND_CODE(0x0047cf00, nfs::camera::RefreshCubicCameraReceivers);
NFS_DIAGNOSTIC_CODE(0x0047cf00, nfs::camera::RefreshCubicCameraReceivers);
#endif
