#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#endif
#if defined(__i386__)
#include "core/original_data/shared/damping_budget_scale.h"
#endif
#include "game/math/transforms/transform.h"
#include "game/car/physics/simple_body_frame.h"

#include "game/car/physics/simple_body_interfaces.h"
#include "game/car/physics/simplerigidbody.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::attrib {
void Normalise4_4884a0(const float*, float*);
}

namespace nfs::car {
namespace {
float Operand_sharedGeneralHalf() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
#else
    return 0.5f;
#endif
}
float Operand_sharedAngularDampingAndSpeechBudgetScale() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedAngularDampingAndSpeechBudgetScale));
#else
    return 0.98f;
#endif
}
float Operand_sharedFloat0p99() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloat0p99));
#else
    return 0.99f;
#endif
}
using Float = float __attribute__((may_alias));
using Normalise = void(const float*, float*);

SimpleBodyState* Record(SimpleRigidBody& body) {
    void* const holder = body.arenaHolder;
    return *static_cast<SimpleBodyState* const volatile*>(holder);
}
float ReadStep(const float& value) {
    return static_cast<const volatile float&>(value);
}
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile Float*>(address);
}
float Rounded(math::Calculation value) {
    volatile float result = static_cast<float>(value);
    return result;
}
}

void SimpleRigidBodyFrameCycle::Damp() {
    return math::WithPrecision([&]<class Real>() -> void {

    volatile SimpleBodyState& state = *Record(body_);
    const unsigned char flags =
        *reinterpret_cast<const volatile unsigned char*>(&state.flags);
    if ((flags & 4u) == 0) return;
    for (unsigned i = 0; i != 3; ++i) {
        const Real velocity = state.linearVelocity[i];
        const float damping = Operand_sharedFloat0p99();
        state.linearVelocity[i] = Rounded(velocity * damping);
    }
    for (unsigned i = 0; i != 3; ++i) {
        const Real velocity = state.angularVelocity[i];
        const float damping = Operand_sharedAngularDampingAndSpeechBudgetScale();
        state.angularVelocity[i] = Rounded(velocity * damping);
    }

    });
}

void SimpleRigidBodyFrameCycle::Integrate(float timeStep) {
    IntegrateArgument(timeStep);
}

void SimpleRigidBodyFrameCycle::IntegrateArgument(const float& timeStep) {
    return math::WithPrecision([&]<class Real>() -> void {

    SimpleBodyState* const record = Record(body_);
    volatile SimpleBodyState& state = *record;
    // Damping captures its own current record; integration retains the earlier one.
    Damp();
    const unsigned char linearFlags =
        *reinterpret_cast<const volatile unsigned char*>(&state.flags);
    if ((linearFlags & 8u) != 0) {
        for (unsigned i = 0; i != 3; ++i) {
            const Real step = ReadStep(timeStep);
            const Real velocity = state.linearVelocity[i];
            const Real product = step * velocity;
            const float position = state.position[i];
            state.position[i] = Rounded(product + position);
        }
    }
    const unsigned char angularFlags =
        reinterpret_cast<const volatile unsigned char*>(&state.flags)[1];
    if ((angularFlags & 2u) == 0) return;

    float spin[4];
    const Real firstStep = ReadStep(timeStep);
    const float firstRate = state.angularVelocity[0];
    spin[0] = Rounded(firstStep * firstRate);
    spin[3] = 0.0f;
    const Real secondStep = ReadStep(timeStep);
    const float secondRate = state.angularVelocity[1];
    spin[1] = Rounded(secondStep * secondRate);
    const Real thirdStep = ReadStep(timeStep);
    const float thirdRate = state.angularVelocity[2];
    spin[2] = Rounded(thirdStep * thirdRate);

    float turned[4];
    reinterpret_cast<const math::Quaternion*>(record->orientation)->Compose(
        *reinterpret_cast<const math::Quaternion*>(spin),
        *reinterpret_cast<math::Quaternion*>(turned));
    for (unsigned i = 0; i != 4; ++i) {
        const Real component = turned[i];
        const float half = Operand_sharedGeneralHalf();
        const Real product = component * half;
        const float previous = state.orientation[i];
        state.orientation[i] = Rounded(product + previous);
    }
    Named<Normalise>(&attrib::Normalise4_4884a0)(record->orientation,
                                              record->orientation);

    });
}
}  // namespace nfs::car
