#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/transforms/transform.h"
#include "game/car/physics/rigidbody_frame.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/inertia_tensor.h"

namespace nfs::car {
namespace {
float ReadStep(const float& step) { return static_cast<const volatile float&>(step); }
float Round(math::Calculation value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
float ClampRange(float value, float upper, float lower) {
    // Native unordered input selects the upper limit.
    if (!(value < upper)) return upper;
    if (lower > value) return lower;
    return value;
}
}

void RigidBodyFrameCycle::Integrate(float timeStep) { IntegrateArgument(timeStep); }

// 0x006978F0. Force scaling remains wide; each velocity publication is F32.
// Quaternion Z is rounded, W's norm term is wide W times its rounded copy.
void RigidBodyFrameCycle::IntegrateArgument(float& step) {
    return math::WithPrecision([&]<class Real>() -> void {

    RigidBodyState* const record = *static_cast<RigidBodyState* volatile*>(body_.state);
    volatile RigidBodyState& state = *record;

    if (state.modelingState != 0) {
        state.linearVelocity[0] = 0.0f;
        state.linearVelocity[1] = 0.0f;
        state.linearVelocity[2] = 0.0f;
        state.angularRate[0] = 0.0f;
        state.angularRate[1] = 0.0f;
        state.angularRate[2] = 0.0f;
        return;
    }

    float* const basis = record->basis;
    float* const torque = record->accumulatedMoment;
    const float* const pivot = body_.pivotOffset;
    float* const frame = body_.frameBasis;

    float before[3];
    reinterpret_cast<const math::Matrix4*>(basis)->Rotate(pivot, before);

    const Real impulse =
        static_cast<Real>(ReadStep(step)) * state.inverseMass;
    state.linearVelocity[0] =
        static_cast<float>(impulse * state.accumulatedForce[0] + state.linearVelocity[0]);
    state.linearVelocity[1] =
        static_cast<float>(impulse * state.accumulatedForce[1] + state.linearVelocity[1]);
    state.linearVelocity[2] =
        static_cast<float>(impulse * state.accumulatedForce[2] + state.linearVelocity[2]);

    state.accumulatedMoment[0] =
        static_cast<float>(static_cast<Real>(ReadStep(step)) * state.accumulatedMoment[0]);
    state.accumulatedMoment[1] =
        static_cast<float>(static_cast<Real>(ReadStep(step)) * state.accumulatedMoment[1]);
    state.accumulatedMoment[2] =
        static_cast<float>(static_cast<Real>(ReadStep(step)) * state.accumulatedMoment[2]);

    state.position[0] = static_cast<float>(static_cast<Real>(ReadStep(step)) *
                                        state.linearVelocity[0] +
                                    state.position[0]);
    state.position[1] = static_cast<float>(static_cast<Real>(ReadStep(step)) *
                                        state.linearVelocity[1] +
                                    state.position[1]);
    state.position[2] = static_cast<float>(static_cast<Real>(ReadStep(step)) *
                                        state.linearVelocity[2] +
                                    state.position[2]);

    reinterpret_cast<const math::Matrix4*>(frame)->Rotate(torque, torque);

    state.angularRate[0] = static_cast<float>(static_cast<Real>(state.angularRate[0]) + state.accumulatedMoment[0]);
    state.angularRate[1] = static_cast<float>(static_cast<Real>(state.accumulatedMoment[1]) + state.angularRate[1]);
    state.angularRate[2] = static_cast<float>(static_cast<Real>(state.accumulatedMoment[2]) + state.angularRate[2]);

    state.linearVelocity[0] = ClampRange(state.linearVelocity[0], 300.0f,
                                        -300.0f);
    state.linearVelocity[1] = ClampRange(state.linearVelocity[1], 300.0f,
                                        -300.0f);
    state.linearVelocity[2] = ClampRange(state.linearVelocity[2], 300.0f,
                                        -300.0f);
    state.angularRate[0] = ClampRange(state.angularRate[0], 30.0f, -30.0f);
    state.angularRate[1] = ClampRange(state.angularRate[1], 30.0f, -30.0f);
    state.angularRate[2] = ClampRange(state.angularRate[2], 30.0f, -30.0f);

    const float spinX = state.angularRate[0];
    const float spinY = state.angularRate[1];
    const float spinZ = state.angularRate[2];
    const Real magnitude = (static_cast<Real>(spinX) * spinX +
                                   static_cast<Real>(spinY) * spinY) +
                                  static_cast<Real>(spinZ) * spinZ;

    if (magnitude != 0.0f) {
        float rate[4];
        rate[0] = static_cast<float>(static_cast<Real>(ReadStep(step)) * spinX);
        rate[3] = 0.0f;
        rate[1] = static_cast<float>(static_cast<Real>(ReadStep(step)) * spinY);
        rate[2] = static_cast<float>(static_cast<Real>(ReadStep(step)) * spinZ);

        float product[4];
        reinterpret_cast<const math::Quaternion*>(record->orientationQuaternion)
            ->Compose(*reinterpret_cast<const math::Quaternion*>(rate),
                      *reinterpret_cast<math::Quaternion*>(product));

        const Real nextX =
            static_cast<Real>(product[0]) * 0.5f + state.orientationQuaternion[0];
        const Real nextY =
            static_cast<Real>(product[1]) * 0.5f + state.orientationQuaternion[1];
        const float nextZ =
            Round(static_cast<Real>(product[2]) * 0.5f +
                   state.orientationQuaternion[2]);
        const Real wide =
            static_cast<Real>(product[3]) * 0.5f + state.orientationQuaternion[3];
        const float nextW = Round(wide);

        const Real total =
            ((wide * nextW + static_cast<Real>(nextZ) * nextZ) +
             nextY * nextY) +
            nextX * nextX;

        Real root;
        #if defined(__i386__)
        asm("fsqrt" : "=t"(root) : "0"(total));
#else
        root = static_cast<Real>(nfs::SquareRoot(total));
#endif
        step = Round(1.0f / root);

        state.orientationQuaternion[0] = static_cast<float>(nextX * ReadStep(step));
        state.orientationQuaternion[1] = static_cast<float>(nextY * ReadStep(step));
        state.orientationQuaternion[2] =
            static_cast<float>(static_cast<Real>(nextZ) * ReadStep(step));
        state.orientationQuaternion[3] =
            static_cast<float>(static_cast<Real>(nextW) * ReadStep(step));

        reinterpret_cast<const math::Quaternion*>(record->orientationQuaternion)
            ->WriteAffine(*reinterpret_cast<math::Matrix4*>(basis));
    }

    reinterpret_cast<InertiaTensor*>(record->referenceVector)
        ->BuildWorldInverse(basis, frame);

    float after[3];
    reinterpret_cast<const math::Matrix4*>(basis)->Rotate(pivot, after);

    const Real driftX = static_cast<Real>(before[0]) - after[0];
    const Real driftY = static_cast<Real>(before[1]) - after[1];
    const float driftZ = Round(static_cast<Real>(before[2]) - after[2]);

    state.position[0] =
        static_cast<float>(driftX + state.position[0]);
    state.position[1] =
        static_cast<float>(driftY + state.position[1]);
    state.position[2] = static_cast<float>(
        static_cast<Real>(driftZ) + state.position[2]);

    });
}
}  // namespace nfs::car
