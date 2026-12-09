#if defined(__x86_64__)
#include "game/camera/controllers/cubic_camera_frame_runtime.h"
#include "game/camera/controllers/camera_receiver_records.h"
#include "game/camera/controllers/camera_motion_curves.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/curves/curve_search.h"
#include "game/math/matrices/matrix.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/sine.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/vectors/vector_normalization.h"
#include "game/math/vectors/vector_transform.h"
#include "core/hook.h"
#include <bit>
#include <cstring>
namespace nfs::math {
Calculation Distance3(const float*, const float*);
} // namespace nfs::math
namespace nfs::camera {
namespace {
using math::Calculation;
using math::StoreCalculation32;
template <class Real> Calculation R(Calculation v) { return math::RoundCalculation<Real>(v); }
template <class T> T Read(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(static_cast<const unsigned char*>(base) + offset);
}
const float* Vector(const void* base, unsigned offset) {
    return reinterpret_cast<const float*>(static_cast<const unsigned char*>(base) + offset);
}
float Word(unsigned value) { return std::bit_cast<float>(value); }
unsigned Bits(float value) { return std::bit_cast<unsigned>(value); }
// The sampler's 44-word record starts with four targets, followed by tuning
// at +0x10; the last three words are the aim durations at +0xa0.
struct PoseRecord {
    float words[44];
};
static_assert(sizeof(PoseRecord) == 0xb0);
float Clamp(Calculation wide, float rounded, float top) {
    if (!(wide > 0))
        return 0;
    return top < rounded ? top : rounded;
}
float Scalar(const float* keys, unsigned count, float last, float step, float time) {
    CubicCameraSampleTable table{count, 0, last, step, keys};
    float result;
    CameraSampleArguments args{&result, time};
    table.SampleScalar(args);
    return result;
}
float Current(const CameraMotionCurve& curve) { return Word(curve.currentValueWord); }
float Current(const CameraMotionCurves3* curve, unsigned axis) { return Current(curve->axis[axis]); }
void Duration(CameraMotionCurves3* curve, float value) {
    curve->axis[0].valueWord = Bits(value);
    curve->axis[1].valueWord = Bits(value);
    curve->axis[2].valueWord = Bits(value);
}
template <class Real> unsigned short ProjectionAngle(unsigned short receiverAngle) {
    const unsigned half = receiverAngle >> 1;
    const float sine = StoreCalculation32(math::SineOfPackedAngle(static_cast<unsigned short>(half)));
    const auto cosine = math::CosineOfPackedAngle(half);
    const float tangent = StoreCalculation32(R<Real>(Calculation(sine) / cosine));
    return static_cast<unsigned short>(unsigned(math::TableAngle(1, tangent)) * 2);
}
template <class Real> void Run(CubicCameraMover& owner, const volatile unsigned& delta) {
    auto& rt = *owner.frameRuntime;
    auto& fx = rt.effects;
    auto* mover = static_cast<volatile CubicCameraMover*>(&owner);
    if (fx.Ready() && mover->field_a4 == 0)
        return;
    mover->field_a4 = 0;
    if (mover->field_b4 > 0)
        mover->field_b4 = StoreCalculation32(R<Real>(Calculation(mover->field_b4) - Word(delta)));
    const unsigned mode = mover->requestedPov;
    mover->currentPov = mode;
    const CameraReceiverRecord* pov = fx.SelectPov(mover->receiverAnchor, mode);
    const void* anchor = mover->receiverAnchor;
    const auto speed = R<Real>(Calculation(Read<float>(anchor, 0x10)) * 0.014084507f);
    const float bias[2]{Read<float>(anchor, 0xac), Read<float>(anchor, 0xb0)};
    PoseRecord pose;
    CubicCameraSampleTable::ReadPose(const_cast<CubicCameraSampleTable*>(rt.poses + mover->currentPov), &pose,
                                     Clamp(speed, StoreCalculation32(speed), 1));
    if (rt.race41 != 0 || rt.raceOverride != 0 || rt.race42 != 0 || rt.basisOverride != 0)
        pose.words[16] = pose.words[17] = pose.words[18] = 0;
    float acceleration[3]{};
    if (mover->field_b4 <= 0)
        owner.SampleAcceleration(acceleration);
    fx.PushAcceleration(mover->field_e0, acceleration);
    const float larger = __builtin_fabsf(acceleration[0]) > __builtin_fabsf(acceleration[1])
                             ? __builtin_fabsf(acceleration[0])
                             : __builtin_fabsf(acceleration[1]);
    if (larger >= rt.accelerationThreshold) {
        anchor = mover->receiverAnchor;
        if (Read<float>(anchor, 0xac) > 0 && Read<float>(anchor, 0xac) > mover->field_d0) {
            mover->field_d0 = Read<float>(anchor, 0xac);
            mover->field_d8 = 1;
        }
    }
    if (acceleration[2] >= rt.accelerationThreshold) {
        auto ratio = R<Real>(Calculation(acceleration[2]) - rt.accelerationThreshold);
        ratio = R<Real>(ratio / R<Real>(30.0 - rt.accelerationThreshold));
        const float level = Clamp(ratio, StoreCalculation32(ratio), 1);
        if (level > mover->field_d4) {
            mover->field_d4 = level;
            mover->field_dc = 1;
        }
    }
    Duration(mover->upReceiver, pose.words[3]);
    mover->rollReceiver->valueWord = Bits(pose.words[2]);
    Duration(mover->lookReceiver, pose.words[1]);
    const unsigned heldStep = delta;
    for (unsigned axis = 0; axis < 3; ++axis)
        mover->aimReceiver->axis[axis].valueWord = Bits(
            StoreCalculation32(R<Real>(R<Real>(Calculation(pose.words[40 + axis]) + bias[1]) + bias[0])));
    Duration(mover->eyeReceiver, pose.words[0]);
    const float step = Word(heldStep);
    math::tCubic3D_Update(mover->upReceiver, step, 0, 0);
    math::tCubic1D_Update(mover->rollReceiver, step, 0, 0);
    math::tCubic3D_Update(mover->eyeReceiver, step, 0, 0);
    math::tCubic3D_Update(mover->lookReceiver, step, 0, 0);
    math::tCubic3D_Update(mover->aimReceiver, step, 0, 0);
    const int kind = pov->kind;
    const bool follows = kind >= 2 && kind <= 6;
    auto* output = static_cast<CameraFrame*>(mover->field_1c);
    anchor = mover->receiverAnchor;
    const auto distance = math::Distance3(Vector(output, 0x40), Vector(anchor, 0x20));
    if (rt.publication.gate == 0)
        output->focusDistance = StoreCalculation32(distance);
    if (mover->field_a3 == 0) {
        if (rt.publication.gate == 0) {
            output->unknownB4 = Bits(15.f);
            if (rt.publication.gate == 0)
                output->unknownB8 = Bits(65.f);
        }
    } else if (rt.publication.gate == 0) {
        output->unknownB4 = 0;
        if (rt.publication.gate == 0)
            output->unknownB8 = 0;
    }
    float matrix[16];
    RefreshCubicCameraReceivers(&owner, matrix, pov, reinterpret_cast<const CameraReceiverTuning*>(&pose),
                                mover->povTransitionPending);
    const float sign = mover->settledPov ? -1.f : 1.f;
    mover->povTransitionPending = 0;
    float up[3]{Current(mover->upReceiver, 0), Current(mover->upReceiver, 1), 1};
    if (!follows) {
        anchor = mover->receiverAnchor;
        for (unsigned i = 0; i < 3; ++i)
            up[i] = Read<float>(anchor, 0x70 + 4 * i);
    }
    float eye[4], look[4];
    for (unsigned i = 0; i < 3; ++i) {
        eye[i] = i == 2 ? Current(mover->eyeReceiver, i)
                        : StoreCalculation32(R<Real>(Calculation(sign) * Current(mover->eyeReceiver, i)));
        look[i] = i == 2 ? Current(mover->lookReceiver, i)
                         : StoreCalculation32(R<Real>(Calculation(sign) * Current(mover->lookReceiver, i)));
    }
    if (mover->field_d0 > 0 && mover->field_d8 > 0) {
        auto pull = R<Real>(Calculation(Scalar(rt.sideCurve, 5, 1, 4, mover->field_d8)) * mover->field_d0);
        pull = R<Real>(pull * .25f);
        eye[0] = StoreCalculation32(R<Real>(R<Real>(1 - pull) * eye[0]));
        look[0] = StoreCalculation32(R<Real>(R<Real>(pull + 1) * look[0]));
    }
    if (mover->field_d8 > 0)
        mover->field_d8 = StoreCalculation32(R<Real>(Calculation(mover->field_d8) - Word(delta)));
    if (mover->field_d8 <= 0)
        mover->field_d0 = 0;
    if (mover->field_d4 > 0 && mover->field_dc > 0) {
        auto pull =
            R<Real>(Calculation(Scalar(rt.verticalCurve, 5, 1, 4, mover->field_dc)) * mover->field_d4);
        pull = R<Real>(pull * .25f);
        eye[2] = StoreCalculation32(R<Real>(R<Real>(1 - pull) * eye[2]));
    }
    if (mover->field_dc > 0)
        mover->field_dc = StoreCalculation32(R<Real>(Calculation(mover->field_dc) - Word(delta)));
    if (mover->field_dc <= 0)
        mover->field_d4 = 0;
    unsigned ticks = rt.clock;
    bool settled = false;
    if (follows) {
        const auto since =
            math::IntegerFloatProduct<Real>(std::bit_cast<int>(ticks - unsigned(mover->field_b0)), .00025f);
        const float seconds = StoreCalculation32(since);
        if (since < 1.5f) {
            const float sway = Scalar(rt.swayCurve, 9, 1.5f, 5.33333349f, seconds);
            anchor = mover->receiverAnchor;
            const auto velocity = R<Real>(Calculation(Read<float>(anchor, 0x10)) * .01f);
            const float fast = Clamp(velocity, StoreCalculation32(velocity), 1);
            auto shift = R<Real>(Calculation(__builtin_fabsf(eye[0])) * .2f);
            shift = R<Real>(shift * R<Real>(1.0 - fast));
            shift = R<Real>(shift * sway);
            eye[0] = StoreCalculation32(R<Real>(shift + eye[0]));
            ticks = rt.clock;
        } else {
            anchor = mover->receiverAnchor;
            if (Read<float>(anchor, 0x10) > 10 && Read<unsigned char>(anchor, 0xc2) != 0) {
                mover->field_b0 = std::bit_cast<int>(ticks);
                ticks = rt.clock;
            }
        }
        auto elapsed =
            math::IntegerFloatProduct<Real>(std::bit_cast<int>(ticks - unsigned(mover->field_ac)), .00025f);
        elapsed = R<Real>(elapsed * 1.25f);
        const auto left = R<Real>(Calculation(1.2f) - elapsed);
        const float bounded = Clamp(left, StoreCalculation32(left), 1.2f);
        const auto folded = bounded > 1 ? R<Real>(2.0 - bounded) : Calculation(bounded);
        eye[2] = StoreCalculation32(R<Real>(Calculation(eye[2]) - R<Real>(Calculation(.9f) * folded)));
        settled = folded > 0;
    }
    math::eMulVector3(eye, matrix, eye);
    math::eMulVector3(look, matrix, look);
    const auto dx = R<Real>(Calculation(eye[0]) - look[0]);
    const float dy = StoreCalculation32(R<Real>(Calculation(eye[1]) - look[1]));
    const float dz = StoreCalculation32(R<Real>(Calculation(eye[2]) - look[2]));
    eye[0] = StoreCalculation32(R<Real>(dx + look[0]));
    eye[1] = StoreCalculation32(R<Real>(Calculation(dy) + look[1]));
    eye[2] = StoreCalculation32(R<Real>(Calculation(dz) + look[2]));
    const auto roll =
        static_cast<unsigned short>(math::IntegerConversion::ToInt32(Current(*mover->rollReceiver)));
    const auto angle = ProjectionAngle<Real>(roll);
    if (rt.publication.gate == 0)
        output->projectionAngle = static_cast<unsigned short>(angle);
    float frame[16];
    math::BuildLookAtMatrix(frame, eye, look, up);
    fx.Impact(mover->field_10, frame);
    fx.Scaled(owner, frame, rt.scaledShake[mover->currentPov], 1);
    if (!fx.InTunnel(mover->field_10)) {
        const float base = rt.radialShake[mover->currentPov];
        const auto velocity = R<Real>(Calculation(Read<float>(mover->receiverAnchor, 0x10)) * 0.0333333351f);
        const float fast = Clamp(velocity, StoreCalculation32(velocity), 1);
        const float amount =
            StoreCalculation32(R<Real>(R<Real>(1.0 - R<Real>(Calculation(fast) * .8f)) * base));
        fx.Radial(owner, frame, amount, true);
    }
    const unsigned index = mover->currentPov;
    fx.Prepare(owner, frame, mover->receiverAnchor, rt.firstShake[index], rt.tailShake[index]);
    if (follows) {
        EyePlacementArguments incoming{frame, Vector(mover->receiverAnchor, 0x20)};
        PlaceCameraEye(*rt.eye, incoming);
        if (!settled) {
            GroundSettlementArguments ground{frame, Vector(mover->receiverAnchor, 0x20),
                                             Vector(mover->receiverAnchor, 0)};
            SettleCameraGround(*rt.groundHistory, ground, *rt.clearanceScene);
        }
    }
    PublishCameraFrame(*static_cast<CameraFrame*>(mover->field_1c), frame, heldStep, rt.publication);
}
} // namespace
unsigned short CubicCameraProjectionAngle(unsigned short receiverAngle) {
    return math::WithPrecision([&]<class Real>() { return ProjectionAngle<Real>(receiverAngle); });
}
void CubicCameraMover::UpdateFrameArguments(const volatile unsigned& delta) {
    math::WithPrecision([&]<class Real>() { Run<Real>(*this, delta); });
}
void NFS_THISCALL Update_47d3c0(void* owner, float step) {
    volatile unsigned word = Bits(step);
    static_cast<CubicCameraMover*>(owner)->UpdateFrameArguments(word);
}
} // namespace nfs::camera
NFS_BIND_CODE(0x0047d3c0, nfs::camera::Update_47d3c0);
NFS_DIAGNOSTIC_CODE(0x0047d3c0, nfs::camera::Update_47d3c0);
#endif
