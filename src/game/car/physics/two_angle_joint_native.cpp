#if defined(__x86_64__)
#include "game/car/physics/two_angle_joint.h"
#include "game/car/physics/articulation_binding.h"
#include "game/car/physics/collision_frame_builder.h"
#include "game/car/physics/pair_contact_solver.h"
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/transforms/transform.h"
#include "game/math/vectors/vector_normalization.h"
#include <bit>
#include <cfenv>
#include <cmath>

namespace nfs::math {
bool ApplyPairCorrection_48b290(void*, const void*, const void*, const void*, float, const void*,
                                const void*);
}

namespace nfs::car {
namespace {
using VectorQuery = const float*(void*);
using MatrixQuery = const void*(void*);
using Publish = void(void*, const float*);
using WeightQuery = math::Calculation(void*);
float PublishedSine(math::Calculation angle, math::Calculation value) {
    volatile float rounded = value;
    // When binary64 rounds sin(x) back to an exact F32 x, retain the strict
    // magnitude inequality at the original directed FSIN/FSTP32 seam.
    const double magnitude = std::fabs(angle);
    if (value == angle && magnitude > 0 && magnitude < 0x1p-24 && static_cast<double>(rounded) == angle) {
        const int rounding = std::fegetround();
        if (rounding == FE_TOWARDZERO || (rounding == FE_DOWNWARD && angle > 0) ||
            (rounding == FE_UPWARD && angle < 0)) {
            return std::nextafter(static_cast<float>(angle), 0.0f);
        }
    }
    return rounded;
}
float PublishedCosine(math::Calculation angle) {
    const math::Calculation value = nfs::Cosine(angle);
    volatile float rounded = value;
    const double magnitude = std::fabs(angle);
    if (value == 1.0 && magnitude > 0 && magnitude < 0x1p-24) {
        const int rounding = std::fegetround();
        if (rounding == FE_DOWNWARD || rounding == FE_TOWARDZERO) {
            return std::nextafter(1.0f, 0.0f);
        }
    }
    return rounded;
}
void Compose(const float* first, const float* second, float* result) {
    reinterpret_cast<const math::Quaternion*>(first)->Compose(
        *reinterpret_cast<const math::Quaternion*>(second), *reinterpret_cast<math::Quaternion*>(result));
}
template <class Fn> Fn* Slot(void* object, unsigned slot) {
    const auto* table = *static_cast<void* const* const volatile*>(object);
    return reinterpret_cast<Fn*>(table[slot]);
}
void Copy3(float* to, const float* from) {
    auto* output = reinterpret_cast<volatile unsigned*>(to);
    const auto* input = reinterpret_cast<const volatile unsigned*>(from);
    output[0] = input[0];
    output[1] = input[1];
    output[2] = input[2];
}
template <class Real> void Inverse(const float* from, float* to) {
    const unsigned w = std::bit_cast<unsigned>(from[3]);
    to[0] = -Real(from[0]);
    to[1] = -Real(from[1]);
    to[2] = -Real(from[2]);
    to[3] = std::bit_cast<float>(w);
}
} // namespace

// 48B190: the i686 entry retains its borrowed stack packet. Native arguments
// carry real pointers while the same rounding seams precede each publication.
void TwoAngleJoint::DriveAnchor(TwoAngleJoint*, ArticulationAnchor* anchor, const float* first,
                                const float* second, const float* worldPoint, float angle) {
    math::WithPrecision([&]<class Real>() {
        Real radians = Real(angle) * Real(0.5f);
        void* const body = anchor->body;
        radians *= Real(0x1.921fb6p+2f);
        const auto* heldTable = *static_cast<void* const* const volatile*>(body);
        volatile float rounded = radians;
        const math::Calculation sine = nfs::Sine(radians);
        float turn[4];
        turn[3] = PublishedCosine(rounded);
        turn[0] = Real(0) * static_cast<Real>(sine);
        turn[1] = PublishedSine(radians, sine);
        turn[2] = Real(0) * static_cast<Real>(sine);

        float result[4], scratch[4];
        const float* current = reinterpret_cast<VectorQuery*>(heldTable[8])(body);
        Compose(current, second, result);
        Compose(result, turn, scratch);
        Compose(scratch, first, result);
        attrib::Normalise4_4884a0(result, result);
        Slot<Publish>(body, 9)(body, result);

        void* const freshBody = anchor->body;
        const void* matrix = Slot<MatrixQuery>(freshBody, 6)(freshBody);
        reinterpret_cast<const math::Matrix4*>(matrix)->Rotate(
            reinterpret_cast<const float*>(const_cast<const unsigned*>(anchor->pointWords)), scratch);
        const Real x = worldPoint[0];
        void* const placeBody = anchor->body;
        const Real px = x - scratch[0];
        const Real py = Real(worldPoint[1]) - scratch[1];
        volatile float pz = Real(worldPoint[2]) - scratch[2];
        turn[2] = pz;
        turn[0] = px;
        turn[1] = py;
        Slot<Publish>(placeBody, 1)(placeBody, turn);
    });
}

// 48C270: limits select one of the constructor's two constraint rows, then
// the correction path below publishes actual body positions and velocities.
void TwoAngleJoint::EnforceLimits(TwoAngleJoint* joint, const float* place) {
    if (joint->enabled == 0)
        return;
    math::WithPrecision([&]<class Real>() {
        ArticulationAnchor* const secondAnchor = joint->secondAnchor;
        ArticulationAnchor* const firstAnchor = joint->firstAnchor;
        void* const firstBody = firstAnchor->body;
        void* const secondBody = secondAnchor->body;
        float position[3], local[3], turned[4], offset[3];
        Copy3(position, Slot<VectorQuery>(secondBody, 0)(secondBody));
        ArticulationAnchor* const anchor = joint->secondAnchor;
        const auto* point = reinterpret_cast<const volatile float*>(anchor->pointWords);
        const auto* axis = reinterpret_cast<const volatile float*>(joint->axisWords);
        const Real lx = Real(point[0]) + axis[0];
        const Real ly = Real(point[1]) + axis[1];
        const Real lz = Real(point[2]) + axis[2];
        const auto* table = *static_cast<void* const* const volatile*>(secondBody);
        local[2] = lz;
        local[0] = lx;
        local[1] = ly;
        const void* matrix = reinterpret_cast<MatrixQuery*>(table[6])(secondBody);
        reinterpret_cast<const math::Matrix4*>(matrix)->Rotate(local, turned);
        const Real ox = Real(turned[0]) + position[0];
        const Real oy = Real(turned[1]) + position[1];
        volatile float oz = Real(turned[2]) + position[2];
        offset[0] = ox - place[0];
        offset[1] = oy - place[1];
        offset[2] = Real(oz) - place[2];

        const float* orientation = Slot<VectorQuery>(firstBody, 8)(firstBody);
        const auto* own = reinterpret_cast<const float*>(const_cast<const unsigned*>(joint->quaternionWords));
        float relative[4], inverse[4];
        Compose(own, orientation, relative);
        Inverse<Real>(relative, inverse);
        const unsigned mode = joint->limitMode;
        if (mode != 0) {
            float turnedAxis[3]{};
            math::RotateByQuaternion(inverse, offset, turnedAxis);
            Real angle = math::TableAngleScrubbed(turnedAxis[1], turnedAxis[2]);
            angle *= Real(-0.5f);
            const unsigned freshMode = joint->limitMode;
            angle *= Real(0x1.921fb6p+2f);
            const math::Calculation wideSine = nfs::Sine(angle);
            volatile float sine = PublishedSine(angle, wideSine);
            float twist[4] = {sine, 0, 0, PublishedCosine(angle)};
            twist[1] = Real(sine) * Real(0);
            twist[2] = Real(sine) * Real(0);
            if (freshMode == 2) {
                Real leanAngle = math::TableAngleScrubbed(turnedAxis[1], turnedAxis[0]);
                leanAngle *= Real(0.5f);
                leanAngle *= Real(0x1.921fb6p+2f);
                volatile float rounded = leanAngle;
                const math::Calculation leanSine = nfs::Sine(leanAngle);
                float lean[4];
                lean[3] = PublishedCosine(rounded);
                lean[0] = Real(0) * static_cast<Real>(leanSine);
                lean[1] = Real(0) * static_cast<Real>(leanSine);
                lean[2] = PublishedSine(leanAngle, leanSine);
                Compose(twist, lean, twist);
            }
            float combined[4];
            Compose(twist, own, combined);
            Compose(combined, orientation, relative);
            Inverse<Real>(relative, inverse);
        }
        math::RotateByQuaternion(inverse, offset, offset);
        const Real angle = math::TableAngleScrubbed(offset[0], offset[2]);
        const TwoAngleConstraintRow* row;
        volatile float correction;
        if (angle > joint->firstLimit) {
            correction = Real(joint->firstLimit) - angle;
            row = &joint->firstRow;
        } else if (angle < -Real(joint->secondLimit)) {
            correction = -Real(joint->secondLimit) - angle;
            row = &joint->secondRow;
        } else {
            return;
        }
        math::ApplyPairCorrection_48b290(joint, const_cast<const float*>(&row->signedCosine),
                                         const_cast<const float*>(&row->sineProjection), place, correction,
                                         relative, inverse);
    });
}
} // namespace nfs::car

namespace nfs::math {
// 48B290: the pinned branches suppress the blocked angular component. With
// two mobile bodies the existing contact solver supplies both velocity pairs.
bool ApplyPairCorrection_48b290(void* self, const void* axis, const void* offset, const void* place,
                                float amount, const void* turn, const void* otherTurn) {
    using namespace car;
    return WithPrecision([&]<class Real>() -> bool {
        auto* joint = static_cast<TwoAngleJoint*>(self);
        ArticulationAnchor* firstAnchor = joint->firstAnchor;
        const bool firstPinned = firstAnchor->fixed != 0;
        ArticulationAnchor* secondAnchor = joint->secondAnchor;
        void* const second = secondAnchor->body;
        void* const first = firstAnchor->body;
        auto drive = [&](ArticulationAnchor* anchor, float angle) {
            TwoAngleJoint::DriveAnchor(joint, anchor, static_cast<const float*>(turn),
                                       static_cast<const float*>(otherTurn), static_cast<const float*>(place),
                                       angle);
        };
        float carried[3];
        if (firstPinned || secondAnchor->fixed != 0) {
            const bool moveSecond = firstPinned;
            void* const body = moveSecond ? second : first;
            drive(moveSecond ? secondAnchor : firstAnchor, moveSecond ? amount : -Real(amount));
            Copy3(carried, Slot<VectorQuery>(body, 2)(body));
            RotateByQuaternion(otherTurn, carried, carried);
            const Real product = Real(carried[1]) * amount;
            if (moveSecond ? !(product < Real(0)) : !(product > Real(0)))
                return true;
            carried[1] = 0;
            RotateByQuaternion(turn, carried, carried);
            Slot<Publish>(body, 3)(body, carried);
            return true;
        }
        volatile float firstWeight = Slot<WeightQuery>(first, 11)(first);
        volatile float secondWeight = Slot<WeightQuery>(second, 11)(second);
        const Real again = Slot<WeightQuery>(first, 11)(first);
        volatile float share = Real(firstWeight) / (again + secondWeight);
        drive(firstAnchor, -((Real(1) - share) * amount));
        drive(secondAnchor, Real(share) * amount);

        WorldContact contact{};
        Copy3(contact.normal.values, static_cast<const float*>(axis));
        RotateByQuaternion(turn, contact.normal.values, contact.normal.values);
        RotateByQuaternionAndOffset(turn, offset, place, contact.point.values);
        CollisionFrame firstFrame, secondFrame;
        CollisionFrameBuilder(firstFrame).FromSource(first);
        firstFrame.sourceStatus = joint->firstAnchor->fixed;
        firstFrame.unknowncc = 0;
        CollisionFrameBuilder(secondFrame).FromSource(second);
        secondFrame.sourceStatus = joint->secondAnchor->fixed;
        secondFrame.unknowncc = 0;
        if (!PairContactSolver(secondFrame).Resolve(firstFrame, contact, 0x20))
            return true;
        Slot<Publish>(first, 5)(first, firstFrame.linearVelocity.values);
        Slot<Publish>(first, 3)(first, firstFrame.angularVelocity.values);
        Slot<Publish>(second, 5)(second, secondFrame.linearVelocity.values);
        Slot<Publish>(second, 3)(second, secondFrame.angularVelocity.values);
        return true;
    });
}
} // namespace nfs::math
#endif
