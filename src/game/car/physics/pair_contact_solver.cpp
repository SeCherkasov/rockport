#include "game/math/calculation.h"
#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#endif
#include "game/car/physics/pair_contact_solver.h"

#include "game/car/physics/collision_frame_dynamics.h"
#include "game/car/physics/inertia_tensor.h"
#include "game/math/vectors/vector_normalization.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::car {
namespace {
float Operand_earlySharedFloatNegativeOne() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT_INT(earlySharedFloatNegativeOne));
#else
    return -1.0f;
#endif
}
float Operand_sharedFloatZero() {
#if defined(__i386__)
    return *reinterpret_cast<const volatile float*>(NFS_AT_INT(sharedFloatZero));
#else
    return 0.0f;
#endif
}
using Wide = math::Calculation;
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));

float Rounded(math::Calculation value) {
    volatile float result = static_cast<float>(value);
    return result;
}

float Constant(unsigned address) {
    return *reinterpret_cast<const volatile Float*>(address);
}

// Integer transport keeps the original representations until arithmetic starts.
void CopyVector(void* destination, const void* source) {
    const auto* from = static_cast<const volatile Word*>(source);
    auto* to = static_cast<volatile Word*>(destination);
    const unsigned x = from[0];
    const unsigned y = from[1];
    const unsigned z = from[2];
    to[0] = x;
    to[1] = y;
    to[2] = z;
}

struct Motion {
    ContactVector angular;
    ContactVector linear;
};

struct ImpulseSum {
    volatile float linear[3] = {0.0f, 0.0f, 0.0f};
    volatile float angular[3] = {0.0f, 0.0f, 0.0f};
};

void PointVelocity(const float* arm, const Motion& motion, float* output) {
    return math::WithPrecision([&]<class Real>() -> void {

    const float* angular = motion.angular.values;
    const float* linear = motion.linear.values;
    const float x = Rounded(static_cast<Real>(arm[2]) * angular[1] -
                            static_cast<Real>(arm[1]) * angular[2]);
    const float y = Rounded(static_cast<Real>(angular[2]) * arm[0] -
                            static_cast<Real>(arm[2]) * angular[0]);
    const float z = Rounded(static_cast<Real>(arm[1]) * angular[0] -
                            static_cast<Real>(angular[1]) * arm[0]);
    output[0] = Rounded(static_cast<Real>(x) + linear[0]);
    output[1] = Rounded(static_cast<Real>(y) + linear[1]);
    output[2] = Rounded(static_cast<Real>(z) + linear[2]);

    });
}

float Blend(const volatile CollisionFrame& first,
            const volatile CollisionFrame& other) {
    return math::WithPrecision([&]<class Real>() -> float {

    const Real otherProduct = other.velocityScale.value;
    const Real product = otherProduct * first.velocityScale.value;
    const Real otherSum = other.velocityScale.value;
    const Real sum = otherSum + first.velocityScale.value;
    return Rounded(product / sum);

    });
}

void Apply(CollisionFrame& body, const float* impulse, const float* friction,
           const float* arm, const float* tensor, Motion& motion,
           ImpulseSum& sum) {
    return math::WithPrecision([&]<class Real>() -> void {

    // ApplyImpulse publishes all six output words before returning.
    float scaledNormal[3];
    float scaledFriction[3];
    float crossedNormal[3];
    float crossedFriction[3];
    CollisionFrameDynamics dynamics(body);
    dynamics.ApplyImpulse(impulse, arm, tensor, scaledNormal, crossedNormal);
    dynamics.ApplyImpulse(friction, arm, tensor, scaledFriction, crossedFriction);

    const Real movedX = static_cast<Real>(scaledFriction[0]) + scaledNormal[0];
    const unsigned char response =
        static_cast<volatile CollisionFrame&>(body).responseStatus;
    const float moved0 = Rounded(movedX);
    const float moved1 = Rounded(static_cast<Real>(scaledFriction[1]) + scaledNormal[1]);
    const float moved2 = Rounded(static_cast<Real>(scaledFriction[2]) + scaledNormal[2]);
    const Real turned0 = static_cast<Real>(crossedFriction[0]) + crossedNormal[0];
    const float turned1 = Rounded(static_cast<Real>(crossedFriction[1]) + crossedNormal[1]);
    const float turned2 = Rounded(static_cast<Real>(crossedFriction[2]) + crossedNormal[2]);

    float* linear = motion.linear.values;
    float* angular = motion.angular.values;
    auto& fields = static_cast<volatile CollisionFrame&>(body);
    if (response == 0) {
        linear[0] = Rounded(static_cast<Real>(moved0) + linear[0]);
        linear[1] = Rounded(static_cast<Real>(moved1) + linear[1]);
        linear[2] = Rounded(static_cast<Real>(moved2) + linear[2]);
        const Real weight = fields.responseWeight;
        const Real x = static_cast<Real>(scaledNormal[0]) * weight + moved0;
        const float y1 = Rounded(static_cast<Real>(scaledNormal[1]) * weight);
        const float z1 = Rounded(static_cast<Real>(scaledNormal[2]) * weight);
        const Real y = static_cast<Real>(y1) + moved1;
        const float z = Rounded(static_cast<Real>(z1) + moved2);
        sum.linear[0] = Rounded(static_cast<Real>(sum.linear[0]) + x);
        sum.linear[1] = Rounded(static_cast<Real>(sum.linear[1]) + y);
        sum.linear[2] = Rounded(static_cast<Real>(sum.linear[2]) + z);
    }

    angular[0] = Rounded(static_cast<Real>(angular[0]) + turned0);
    angular[1] = Rounded(static_cast<Real>(turned1) + angular[1]);
    angular[2] = Rounded(static_cast<Real>(turned2) + angular[2]);
    const Real weight = fields.responseWeight;
    const float y1 = Rounded(static_cast<Real>(crossedNormal[1]) * weight);
    const float z1 = Rounded(static_cast<Real>(crossedNormal[2]) * weight);
    const Real x = turned0 + static_cast<Real>(crossedNormal[0]) * weight;
    const Real y = static_cast<Real>(y1) + turned1;
    const float z = Rounded(static_cast<Real>(z1) + turned2);
    sum.angular[0] = Rounded(static_cast<Real>(sum.angular[0]) + x);
    sum.angular[1] = Rounded(static_cast<Real>(sum.angular[1]) + y);
    sum.angular[2] = Rounded(static_cast<Real>(sum.angular[2]) + z);

    });
}

float Threshold(const volatile CollisionFrame& frame) {
    return *reinterpret_cast<const volatile Float*>(&frame.unknowncc);
}
}  // namespace

bool PairContactSolver::Resolve(CollisionFrame& other, WorldContact& contact,
                                int passes) {
    void* otherCell = &other;
    void* contactCell = &contact;
    return ResolveArguments(otherCell, contactCell, passes) != 0;
}

unsigned char PairContactSolver::ResolveArguments(
    void* const& otherCell, void* const& contactCell, const int& passes) {
    return math::WithPrecision([&]<class Real>() -> unsigned char {

    using Pointer = void*;
    WorldContact* const initialContact = static_cast<WorldContact*>(
        static_cast<Pointer const volatile&>(contactCell));
    ContactVector normal;
    CopyVector(&normal, &initialContact->normal);
    float armFirst[3] = {0.0f, 0.0f, 0.0f};
    float armOther[3] = {0.0f, 0.0f, 0.0f};
    math::VectorNormalization::ThreeInPlace(normal.values);

    auto& first = static_cast<volatile CollisionFrame&>(first_);
    const unsigned char pinnedFirst = first.sourceStatus;
    CollisionFrame& otherBody = *static_cast<CollisionFrame*>(
        static_cast<Pointer const volatile&>(otherCell));
    auto& other = static_cast<volatile CollisionFrame&>(otherBody);
    unsigned char onlyFirst =
        (pinnedFirst != 0 && other.sourceStatus != 0) ? 0 : pinnedFirst;
    unsigned char onlyOther =
        (pinnedFirst != 0 && other.sourceStatus != 0) ? 0 : other.sourceStatus;
    if (onlyFirst != 0 && onlyOther != 0) {
        onlyFirst = 0;
        onlyOther = 0;
    }

    InertiaTensor inertia;
    float inverseFirst[16];
    float inverseOther[16];
    CollisionFrameDynamics(first_).ContactArm(initialContact->point.values,
                                             armFirst);
    const Real firstInertiaX = first.inertiaScale[0];
    inertia.x = Rounded(firstInertiaX * first.inertiaDiagonal[0]);
    const Real firstInertiaY = first.inertiaScale[1];
    inertia.y = Rounded(firstInertiaY * first.inertiaDiagonal[1]);
    const Real firstInertiaZ = first.inertiaScale[2];
    inertia.z = Rounded(firstInertiaZ * first.inertiaDiagonal[2]);
    inertia.BuildWorldInverse(&first_, inverseFirst);
    CopyVector(&inertia, armFirst);
    math::VectorNormalization::ThreeInPlace(&inertia.x);
    CollisionFrameDynamics(otherBody).ContactArm(initialContact->point.values,
                                                armOther);
    const Real otherInertiaX = other.inertiaScale[0];
    inertia.x = Rounded(otherInertiaX * other.inertiaDiagonal[0]);
    const Real otherInertiaY = other.inertiaScale[1];
    inertia.y = Rounded(otherInertiaY * other.inertiaDiagonal[1]);
    const Real otherInertiaZ = other.inertiaScale[2];
    inertia.z = Rounded(otherInertiaZ * other.inertiaDiagonal[2]);
    inertia.BuildWorldInverse(&otherBody, inverseOther);
    CopyVector(&inertia, armOther);
    math::VectorNormalization::ThreeInPlace(&inertia.x);

    Motion firstMotion;
    Motion otherMotion;
    CopyVector(&firstMotion.angular, &first_.angularVelocity);
    CopyVector(&firstMotion.linear, &first_.linearVelocity);
    CopyVector(&otherMotion.angular, &otherBody.angularVelocity);
    CopyVector(&otherMotion.linear, &otherBody.linearVelocity);

    float factor;
    if (onlyFirst != 0) {
        factor = __builtin_bit_cast(float, other.velocityScale.word);
    } else if (onlyOther != 0) {
        factor = __builtin_bit_cast(float, first.velocityScale.word);
    } else {
        factor = Blend(first, other);
    }

    const int initialPasses = static_cast<const volatile int&>(passes);
    volatile float rest = 0.0f;
    ImpulseSum firstSum;
    ImpulseSum otherSum;
    if (initialPasses <= 0) return 0;

    volatile float normalImpulse[3];
    float impulse[3];
    float friction[3];
    float origin[3];
    int pass = 0;
    for (;;) {
        float firstPoint[3];
        float otherPoint[3];
        PointVelocity(armFirst, firstMotion, firstPoint);
        PointVelocity(armOther, otherMotion, otherPoint);

        const Real dx = static_cast<Real>(firstPoint[0]) - otherPoint[0];
        const float dx32 = Rounded(dx);
        const Real dy = static_cast<Real>(firstPoint[1]) - otherPoint[1];
        const float dy32 = Rounded(dy);
        const float dz32 = Rounded(static_cast<Real>(firstPoint[2]) - otherPoint[2]);
        const float px = Rounded(dx * factor);
        const Real py = dy * factor;
        const Real pz = static_cast<Real>(dz32) * factor;
        origin[0] = px;
        origin[1] = Rounded(py);
        origin[2] = Rounded(pz);
        const float dot = Rounded(
            (static_cast<Real>(px) * normal.values[0] + static_cast<Real>(normal.values[2]) * pz) +
            static_cast<Real>(normal.values[1]) * py);
        if (dot >= Operand_sharedFloatZero()) break;

        const Real negative = -static_cast<Real>(dot);
        const float against = Rounded(negative);
        normalImpulse[0] = Rounded(static_cast<Real>(normal.values[0]) * negative);
        normalImpulse[1] = Rounded(static_cast<Real>(normal.values[1]) * negative);
        normalImpulse[2] = Rounded(static_cast<Real>(normal.values[2]) * negative);
        impulse[1] = normalImpulse[1];
        impulse[2] = normalImpulse[2];
        impulse[0] = normalImpulse[0];
        friction[0] = 0.0f;
        friction[1] = 0.0f;
        friction[2] = 0.0f;
        WorldContact* const currentContact = static_cast<WorldContact*>(
            static_cast<Pointer const volatile&>(contactCell));
        const int answer = currentContact->constraints.Project(
            origin, dot, normal.values, friction);

        if (pass == 0) {
            const Real along =
                (static_cast<Real>(dz32) * normal.values[2] + static_cast<Real>(dy32) * normal.values[1]) +
                static_cast<Real>(dx32) * normal.values[0];
            first.normalVelocity[0] = Rounded(static_cast<Real>(normal.values[0]) * along);
            first.normalVelocity[1] = Rounded(static_cast<Real>(normal.values[1]) * along);
            first.normalVelocity[2] = Rounded(static_cast<Real>(normal.values[2]) * along);
            const float tx = Rounded(static_cast<Real>(dx32) - first.normalVelocity[0]);
            const float ty = Rounded(static_cast<Real>(dy32) - first.normalVelocity[1]);
            const float tz = Rounded(static_cast<Real>(dz32) - first.normalVelocity[2]);
            first.limitKind = answer;
            first.tangentVelocity[0] = tx;
            const float firstThreshold = Threshold(first);
            first.tangentVelocity[1] = ty;
            const volatile bool firstThresholdPositive =
                firstThreshold > Operand_sharedFloatZero();
            first.tangentVelocity[2] = tz;
            CopyVector(first_.limitedImpulse, friction);
            if (firstThresholdPositive && against > Threshold(first)) {
                first.sourceStatus = 0;
                const Real otherProduct = other.velocityScale.value;
                const Real product = otherProduct * first.velocityScale.value;
                onlyFirst = 0;
                const Real otherSum = other.velocityScale.value;
                factor = Rounded(product / (otherSum + first.velocityScale.value));
            }

            const Real ex = static_cast<Real>(otherPoint[0]) - firstPoint[0];
            const float ex32 = Rounded(ex);
            const Real ey = static_cast<Real>(otherPoint[1]) - firstPoint[1];
            const Real ez = static_cast<Real>(otherPoint[2]) - firstPoint[2];
            const float ez32 = Rounded(ez);
            const Real across =
                (ez * normal.values[2] + ey * normal.values[1]) +
                static_cast<Real>(ex32) * normal.values[0];
            other.normalVelocity[0] = Rounded(static_cast<Real>(normal.values[0]) * across);
            other.normalVelocity[1] = Rounded(static_cast<Real>(normal.values[1]) * across);
            other.normalVelocity[2] = Rounded(static_cast<Real>(normal.values[2]) * across);
            const float ey32 = Rounded(ey);
            const float ux = Rounded(static_cast<Real>(ex32) - other.normalVelocity[0]);
            const float uy = Rounded(static_cast<Real>(ey32) - other.normalVelocity[1]);
            const float uz = Rounded(static_cast<Real>(ez32) - other.normalVelocity[2]);
            other.limitKind = answer;
            other.tangentVelocity[0] = ux;
            other.tangentVelocity[1] = uy;
            const float fx = Rounded(static_cast<Real>(friction[0]) *
                                     Operand_earlySharedFloatNegativeOne());
            other.tangentVelocity[2] = uz;
            const float fy = Rounded(static_cast<Real>(friction[1]) *
                                     Operand_earlySharedFloatNegativeOne());
            const float fz = Rounded(static_cast<Real>(friction[2]) *
                                     Operand_earlySharedFloatNegativeOne());
            other.limitedImpulse[0] = fx;
            other.limitedImpulse[1] = fy;
            const float otherThreshold = Threshold(other);
            other.limitedImpulse[2] = fz;
            if (otherThreshold > Operand_sharedFloatZero() &&
                against > Threshold(other)) {
                const Real otherProduct = other.velocityScale.value;
                other.sourceStatus = 0;
                const Real product = otherProduct * first.velocityScale.value;
                onlyOther = 0;
                const Real otherSum = other.velocityScale.value;
                factor = Rounded(product / (otherSum + first.velocityScale.value));
            }
        } else {
            const Real numerator = pass;
            const unsigned char skipFirst = onlyFirst;
            const Real share = numerator / static_cast<const volatile int&>(passes);
            impulse[0] = Rounded(static_cast<Real>(normalImpulse[0]) * share);
            impulse[1] = Rounded(static_cast<Real>(normalImpulse[1]) * share);
            impulse[2] = Rounded(static_cast<Real>(normalImpulse[2]) * share);
            friction[0] = Rounded(static_cast<Real>(friction[0]) * share);
            friction[1] = Rounded(static_cast<Real>(friction[1]) * share);
            friction[2] = Rounded(static_cast<Real>(friction[2]) * share);
            rest = Rounded(static_cast<Real>(rest) - share * dot);

            if (skipFirst == 0) {
                Apply(first_, impulse, friction, armFirst, inverseFirst,
                      firstMotion, firstSum);
            }
            if (onlyOther == 0) {
                impulse[0] = Rounded(-static_cast<Real>(impulse[0]));
                impulse[1] = Rounded(-static_cast<Real>(impulse[1]));
                impulse[2] = Rounded(-static_cast<Real>(impulse[2]));
                friction[0] = Rounded(-static_cast<Real>(friction[0]));
                friction[1] = Rounded(-static_cast<Real>(friction[1]));
                friction[2] = Rounded(-static_cast<Real>(friction[2]));
                Apply(otherBody, impulse, friction, armOther, inverseOther,
                      otherMotion, otherSum);
            }
        }

        const int limit = static_cast<const volatile int&>(passes);
        pass = __builtin_bit_cast(int, static_cast<unsigned>(pass) + 1u);
        if (pass >= limit) break;
    }
    if (pass == 0) return 0;

    const Real amount = rest;
    const float sz = Rounded(static_cast<Real>(normal.values[2]) * amount);
    const float sx = Rounded(static_cast<Real>(normal.values[0]) * amount);
    const float sy = Rounded(static_cast<Real>(normal.values[1]) * amount);
    first.normalImpulse[0] = sx;
    first.normalImpulse[1] = sy;
    first.normalImpulse[2] = sz;
    const Real negative = -static_cast<Real>(rest);
    const float oz = Rounded(static_cast<Real>(normal.values[2]) * negative);
    const float ox = Rounded(static_cast<Real>(normal.values[0]) * negative);
    const float oy = Rounded(static_cast<Real>(normal.values[1]) * negative);
    other.normalImpulse[0] = ox;
    other.normalImpulse[1] = oy;
    other.normalImpulse[2] = oz;
    first.linearVelocity.values[0] = Rounded(
        static_cast<Real>(firstSum.linear[0]) + first.linearVelocity.values[0]);
    first.linearVelocity.values[1] = Rounded(
        static_cast<Real>(firstSum.linear[1]) + first.linearVelocity.values[1]);
    first.linearVelocity.values[2] = Rounded(
        static_cast<Real>(firstSum.linear[2]) + first.linearVelocity.values[2]);
    first.angularVelocity.values[0] = Rounded(
        static_cast<Real>(firstSum.angular[0]) + first.angularVelocity.values[0]);
    first.angularVelocity.values[1] = Rounded(
        static_cast<Real>(firstSum.angular[1]) + first.angularVelocity.values[1]);
    first.angularVelocity.values[2] = Rounded(
        static_cast<Real>(firstSum.angular[2]) + first.angularVelocity.values[2]);
    other.linearVelocity.values[0] = Rounded(
        static_cast<Real>(otherSum.linear[0]) + other.linearVelocity.values[0]);
    other.linearVelocity.values[1] = Rounded(
        static_cast<Real>(otherSum.linear[1]) + other.linearVelocity.values[1]);
    other.linearVelocity.values[2] = Rounded(
        static_cast<Real>(otherSum.linear[2]) + other.linearVelocity.values[2]);
    other.angularVelocity.values[0] = Rounded(
        static_cast<Real>(otherSum.angular[0]) + other.angularVelocity.values[0]);
    other.angularVelocity.values[1] = Rounded(
        static_cast<Real>(otherSum.angular[1]) + other.angularVelocity.values[1]);
    other.angularVelocity.values[2] = Rounded(
        static_cast<Real>(otherSum.angular[2]) + other.angularVelocity.values[2]);
    return 1;

    });
}
}  // namespace nfs::car
