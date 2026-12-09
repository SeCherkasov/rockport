#include "game/math/calculation.h"
#include "game/car/physics/world_contact_solver.h"
#include "game/car/physics/collision_frame_dynamics.h"
#include "game/car/physics/inertia_tensor.h"
#include "game/math/vectors/vector_normalization.h"
#include "core/original.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::car {
namespace {

float Round(math::Calculation value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
WorldContact* ReadContact(WorldContact* const& contact) {
    return const_cast<WorldContact* volatile&>(contact);
}
int ReadPasses(const int& passes) { return const_cast<const volatile int&>(passes); }
float Zero() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
#else
    return 0.0f;
#endif
}
}

bool WorldContactSolver::Resolve(WorldContact& contact, int passes) {
    WorldContact* actualContact = &contact;
    return ResolveArguments(actualContact, passes);
}

// 0x00488830: x87 intermediates remain wide until the native FST32 boundaries.
bool WorldContactSolver::ResolveArguments(WorldContact* const& contact,
                                          const int& passes) {
    return math::WithPrecision([&]<class Real>() -> bool {

    volatile CollisionFrame& frame = frame_;
    WorldContact* const capturedContact = ReadContact(contact);

    ContactVector normalCopy;
    normalCopy.words[0] = capturedContact->normal.words[0];
    normalCopy.words[1] = capturedContact->normal.words[1];
    normalCopy.words[2] = capturedContact->normal.words[2];
    float* const normal = normalCopy.values;
    float arm[3] = {0.0f, 0.0f, 0.0f};
    float linearSum[3] = {0.0f, 0.0f, 0.0f};
    float angularSum[3] = {0.0f, 0.0f, 0.0f};
    math::VectorNormalization::ThreeInPlace(normal);

    const unsigned scaleWord = frame.velocityScale.word;
    float normalDistance = 0.0f;
    CollisionFrameDynamics(frame_).ContactArm(capturedContact->point.values, arm);
    float diagonal[3];
    diagonal[0] = Round(static_cast<Real>(frame.inertiaScale[0]) *
                         frame.inertiaDiagonal[0]);
    diagonal[1] = Round(static_cast<Real>(frame.inertiaScale[1]) *
                         frame.inertiaDiagonal[1]);
    diagonal[2] = Round(static_cast<Real>(frame.inertiaScale[2]) *
                         frame.inertiaDiagonal[2]);
    float tensor[16];
    reinterpret_cast<InertiaTensor*>(diagonal)->BuildWorldInverse(&frame_, tensor);

    ContactVector angularCopy;
    angularCopy.words[0] = frame.angularVelocity.words[0];
    angularCopy.words[1] = frame.angularVelocity.words[1];
    angularCopy.words[2] = frame.angularVelocity.words[2];
    ContactVector linearCopy;
    linearCopy.words[0] = frame.linearVelocity.words[0];
    linearCopy.words[1] = frame.linearVelocity.words[1];
    linearCopy.words[2] = frame.linearVelocity.words[2];
    float* const angular = angularCopy.values;
    float* const linear = linearCopy.values;

    int step = 0;
    if (ReadPasses(passes) > 0) {
        do {
            // ApplyImpulse writes all three linear and angular words before
            // returning. These private outputs are never read in pass zero.
            float normalLinearChange[3];
            float limitedLinearChange[3];
            float normalAngularChange[3];
            float limitedAngularChange[3];
            const float cx = Round(
                static_cast<Real>(arm[2]) * angular[1] -
                static_cast<Real>(arm[1]) * angular[2]);
            const float cy = Round(
                static_cast<Real>(angular[2]) * arm[0] -
                static_cast<Real>(arm[2]) * angular[0]);
            const float cz = Round(
                static_cast<Real>(arm[1]) * angular[0] -
                static_cast<Real>(angular[1]) * arm[0]);
            float contactVelocity[3];
            contactVelocity[0] = Round(static_cast<Real>(cx) + linear[0]);
            contactVelocity[1] = Round(static_cast<Real>(cy) + linear[1]);
            contactVelocity[2] = Round(static_cast<Real>(cz) + linear[2]);
            const Real sx = static_cast<Real>(contactVelocity[0]) * __builtin_bit_cast(float, scaleWord);
            const Real sy = static_cast<Real>(contactVelocity[1]) * __builtin_bit_cast(float, scaleWord);
            const Real sz = static_cast<Real>(contactVelocity[2]) * __builtin_bit_cast(float, scaleWord);
            float scaled[3];
            scaled[0] = Round(sx);
            scaled[1] = Round(sy);
            scaled[2] = Round(sz);
            const float normalSpeed = Round(
                (normal[2] * sz + normal[1] * sy) + sx * normal[0]);
            // Unordered projections continue just like negative ones.
            if (normalSpeed >= Zero()) {
                break;
            }

            const float opposingSpeed = -normalSpeed;
            float normalImpulse[3];
            normalImpulse[0] = Round(static_cast<Real>(normal[0]) * opposingSpeed);
            normalImpulse[1] = Round(static_cast<Real>(normal[1]) * opposingSpeed);
            normalImpulse[2] = Round(static_cast<Real>(normal[2]) * opposingSpeed);
            float limitedImpulse[3] = {0.0f, 0.0f, 0.0f};
            const int limitKind = ReadContact(contact)->constraints.Project(
                scaled, normalSpeed,
                normal, limitedImpulse);

            if (step == 0) {
                const Real projection =
                    (static_cast<Real>(normal[2]) * contactVelocity[2] +
                     static_cast<Real>(normal[1]) * contactVelocity[1]) +
                    static_cast<Real>(normal[0]) * contactVelocity[0];
                frame.normalVelocity[0] = Round(normal[0] * projection);
                frame.normalVelocity[1] = Round(normal[1] * projection);
                frame.normalVelocity[2] = Round(normal[2] * projection);
                frame.tangentVelocity[0] = Round(
                    static_cast<Real>(contactVelocity[0]) - frame.normalVelocity[0]);
                frame.tangentVelocity[1] = Round(
                    static_cast<Real>(contactVelocity[1]) - frame.normalVelocity[1]);
                frame.tangentVelocity[2] = Round(
                    static_cast<Real>(contactVelocity[2]) - frame.normalVelocity[2]);
                frame.limitedImpulse[0] = limitedImpulse[0];
                frame.limitKind = limitKind;
                frame.limitedImpulse[1] = limitedImpulse[1];
                frame.limitedImpulse[2] = limitedImpulse[2];
            } else {
                const Real fraction =
                    static_cast<Real>(step) / ReadPasses(passes);
                float impulse[3];
                impulse[0] = Round(normalImpulse[0] * fraction);
                impulse[1] = Round(normalImpulse[1] * fraction);
                impulse[2] = Round(normalImpulse[2] * fraction);
                limitedImpulse[0] = Round(limitedImpulse[0] * fraction);
                limitedImpulse[1] = Round(limitedImpulse[1] * fraction);
                limitedImpulse[2] = Round(limitedImpulse[2] * fraction);
                normalDistance = Round(normalDistance - fraction * normalSpeed);
                CollisionFrameDynamics(frame_).ApplyImpulse(
                    impulse, arm, tensor, normalLinearChange, normalAngularChange);
                CollisionFrameDynamics(frame_).ApplyImpulse(
                    limitedImpulse, arm, tensor, limitedLinearChange, limitedAngularChange);
                const Real ax = static_cast<Real>(limitedAngularChange[0]) + normalAngularChange[0];
                const Real ay = static_cast<Real>(limitedAngularChange[1]) + normalAngularChange[1];
                const float az = Round(static_cast<Real>(limitedAngularChange[2]) + normalAngularChange[2]);
                const Real lx = static_cast<Real>(limitedLinearChange[0]) + normalLinearChange[0];
                const Real ly = static_cast<Real>(limitedLinearChange[1]) + normalLinearChange[1];
                const float lz = Round(static_cast<Real>(limitedLinearChange[2]) + normalLinearChange[2]);
                linear[0] = Round(lx + linear[0]);
                linear[1] = Round(linear[1] + ly);
                linear[2] = Round(static_cast<Real>(lz) + linear[2]);
                angular[0] = Round(ax + angular[0]);
                angular[1] = Round(ay + angular[1]);
                angular[2] = Round(static_cast<Real>(az) + angular[2]);
                const float weightL = frame.responseWeight;
                const float lx2 = Round(
                    static_cast<Real>(normalLinearChange[0]) * weightL + lx);
                const float ly1 = Round(static_cast<Real>(normalLinearChange[1]) * weightL);
                const float lz1 = Round(static_cast<Real>(normalLinearChange[2]) * weightL);
                const Real ly2 = static_cast<Real>(ly1) + ly;
                const Real lz2 = static_cast<Real>(lz1) + lz;
                linearSum[0] = Round(static_cast<Real>(linearSum[0]) + lx2);
                linearSum[1] = Round(linearSum[1] + ly2);
                linearSum[2] = Round(linearSum[2] + lz2);
                const float weightA = frame.responseWeight;
                const float ax2 = Round(
                    static_cast<Real>(normalAngularChange[0]) * weightA + ax);
                const float ay1 = Round(static_cast<Real>(normalAngularChange[1]) * weightA);
                const float az1 = Round(static_cast<Real>(normalAngularChange[2]) * weightA);
                const Real ay2 = static_cast<Real>(ay1) + ay;
                const Real az2 = static_cast<Real>(az1) + az;
                angularSum[0] =
                    Round(static_cast<Real>(angularSum[0]) + ax2);
                angularSum[1] = Round(angularSum[1] + ay2);
                angularSum[2] = Round(angularSum[2] + az2);
            }
            const int nextLimit = ReadPasses(passes);
            ++step;
            if (step >= nextLimit) {
                break;
            }
        } while (true);
    }

    if (step == 0) {
        return false;
    }
    frame.normalImpulse[0] = Round(static_cast<Real>(normal[0]) * normalDistance);
    frame.normalImpulse[1] = Round(static_cast<Real>(normal[1]) * normalDistance);
    frame.normalImpulse[2] = Round(static_cast<Real>(normal[2]) * normalDistance);
    frame.linearVelocity.values[0] =
        Round(static_cast<Real>(linearSum[0]) + frame.linearVelocity.values[0]);
    frame.linearVelocity.values[1] =
        Round(static_cast<Real>(linearSum[1]) + frame.linearVelocity.values[1]);
    frame.linearVelocity.values[2] =
        Round(static_cast<Real>(linearSum[2]) + frame.linearVelocity.values[2]);
    frame.angularVelocity.values[0] =
        Round(static_cast<Real>(angularSum[0]) + frame.angularVelocity.values[0]);
    frame.angularVelocity.values[1] =
        Round(static_cast<Real>(angularSum[1]) + frame.angularVelocity.values[1]);
    frame.angularVelocity.values[2] =
        Round(static_cast<Real>(angularSum[2]) + frame.angularVelocity.values[2]);
    return true;

    });
}
}  // namespace nfs::car
