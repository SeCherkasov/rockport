#include "game/car/physics/body_separation.h"
#include "game/car/physics/rigidbody.h"
#include "game/math/calculation.h"

namespace nfs::math { void Scale3(const float*, float, float*); }

namespace nfs::car {
namespace {
using Scale = void(const float*, float, float*);
float Round(math::Calculation value) {
    volatile float rounded = value;
    return rounded;
}
float ReadMagnitude(const float& value) {
    return static_cast<const volatile float&>(value);
}
template<class Real>
struct Shares {
    float first[3];
    float second[3];
    Real lastSecond;
};
}

// The final second-body component remains wide on the fixed/mass paths.
// The velocity path instead takes the float stored by Scale3.
bool BodySeparation::ApplyArguments(unsigned char fixedA, RigidBody& second,
    unsigned char fixedB, const float* direction, float* const& out,
    const float& magnitude, const unsigned char& pick) {
    return math::WithPrecision([&]<class Real>() -> bool {
    // Unordered magnitude proceeds, matching the original x87 branch.
    if (ReadMagnitude(magnitude) <= 1.0e-6f) {
        return false;
    }

    auto* const firstHolder = static_cast<volatile RigidBody&>(first_).state;
    auto* const secondHolder = static_cast<volatile RigidBody&>(second).state;
    auto* const bodyB = static_cast<volatile RigidBodyState*>(
        *static_cast<RigidBodyState* volatile*>(secondHolder));
    auto* const bodyA = static_cast<volatile RigidBodyState*>(
        *static_cast<RigidBodyState* volatile*>(firstHolder));

    Shares<Real> shares;

    if (fixedB != fixedA) {
        const float weightA = (fixedB != 0) ? 1.0f : 0.0f;
        const float weightB = (fixedB != 0) ? 0.0f : 1.0f;

        const Real scaleA = static_cast<Real>(ReadMagnitude(magnitude)) * weightA;
        shares.first[0] = Round(scaleA * direction[0]);
        shares.first[1] = Round(scaleA * direction[1]);
        shares.first[2] = Round(scaleA * direction[2]);

        const Real scaleB = static_cast<Real>(weightB) * ReadMagnitude(magnitude) * -1.0f;
        shares.second[0] = Round(scaleB * direction[0]);
        shares.second[1] = Round(scaleB * direction[1]);
        shares.lastSecond = scaleB * direction[2];
    } else if (fixedA != 0) {
        return false;
    } else {
        const Real alongA =
            (static_cast<Real>(bodyA->linearVelocity[2]) * direction[2] +
             static_cast<Real>(bodyA->linearVelocity[1]) * direction[1]) +
            static_cast<Real>(direction[0]) * bodyA->linearVelocity[0];
        const float negatedA = Round(-alongA);

        const Real alongB =
            (static_cast<Real>(bodyB->linearVelocity[2]) * direction[2] +
             static_cast<Real>(bodyB->linearVelocity[1]) * direction[1]) +
            static_cast<Real>(bodyB->linearVelocity[0]) * direction[0];
        const float storedB = Round(alongB);

        // The closing speed.  It is stored rounded and kept unrounded; the
        // sign test below is on the unrounded value and the absolute value on the
        // rounded one, which is what `fst` followed by `fcomp` does.
        const Real closing = alongB + negatedA;
        const float storedClosing = Round(closing);
        const float absolute = (closing < Real(0)) ? -storedClosing : storedClosing;

        bool splitByVelocity = false;
        if (absolute > 1.0e-6f) {
            const int firstKind = static_cast<const volatile RigidBody&>(first_).kind;
            splitByVelocity = firstKind == static_cast<const volatile RigidBody&>(second).kind &&
                              firstKind == 2;
        }
        if (splitByVelocity) {

            const Real perUnit = static_cast<Real>(ReadMagnitude(magnitude)) / storedClosing;
            const float termA =
                Round(static_cast<Real>(negatedA) * perUnit);
            const float termB = Round(perUnit * storedB);

            const Real reciprocal = Real(1) / ReadMagnitude(magnitude);
            const float storedReciprocal = Round(reciprocal);

            Real first;
            float second;
            if (storedClosing > 0.0f) {
                first = reciprocal * termA;
                second =
                    Round(static_cast<Real>(storedReciprocal) * termB);
            } else {
                first = reciprocal * termB;
                second =
                    Round(static_cast<Real>(storedReciprocal) * termA);
            }

            if (first > 1.0f) {
                second = 0.0f;
                first = Real(1);
            } else if (second > 1.0f) {
                second = 1.0f;
                first = Real(0);
            }

            Named<Scale>(&::nfs::math::Scale3)(
                direction, Round(first * ReadMagnitude(magnitude)), shares.first);
            Named<Scale>(&::nfs::math::Scale3)(
                direction,
                Round(static_cast<Real>(second) * ReadMagnitude(magnitude) * -1.0f),
                shares.second);
            shares.lastSecond = shares.second[2];
        }

        if (!splitByVelocity) {
            const Real totalMass =
                static_cast<Real>(bodyB->mass) + bodyA->mass;
            const Real ratio =
                static_cast<Real>(bodyA->mass) / totalMass;

            const Real portion = (Real(1) - ratio) * ReadMagnitude(magnitude);
            shares.first[0] = Round(portion * direction[0]);
            shares.first[1] = Round(portion * direction[1]);
            shares.first[2] = Round(portion * direction[2]);

            const Real counter = ratio * ReadMagnitude(magnitude) * -1.0f;
            shares.second[0] = Round(counter * direction[0]);
            shares.second[1] = Round(counter * direction[1]);
            shares.lastSecond = counter * direction[2];
        }
    }

    const bool pickFirst = static_cast<const volatile unsigned char&>(pick) != 0;
    float* const output = static_cast<float* const volatile&>(out);
    bodyA->position[0] =
        Round(static_cast<Real>(shares.first[0]) + bodyA->position[0]);
    bodyA->position[1] =
        Round(static_cast<Real>(shares.first[1]) + bodyA->position[1]);
    bodyA->position[2] =
        Round(static_cast<Real>(shares.first[2]) + bodyA->position[2]);
    bodyB->position[0] =
        Round(static_cast<Real>(shares.second[0]) + bodyB->position[0]);
    bodyB->position[1] =
        Round(static_cast<Real>(shares.second[1]) + bodyB->position[1]);
    bodyB->position[2] = Round(shares.lastSecond + bodyB->position[2]);

    if (pickFirst) {
        output[0] = Round(static_cast<Real>(shares.first[0]) + output[0]);
        output[1] = Round(static_cast<Real>(shares.first[1]) + output[1]);
        output[2] = Round(static_cast<Real>(shares.first[2]) + output[2]);
    } else {
        output[0] = Round(static_cast<Real>(shares.second[0]) + output[0]);
        output[1] = Round(static_cast<Real>(shares.second[1]) + output[1]);
        output[2] = Round(shares.lastSecond + output[2]);
    }
    return true;

    });
}

bool BodySeparation::Apply(unsigned char firstFixed, RigidBody& second,
    unsigned char secondFixed, const float* direction, float* correction,
    float magnitude, unsigned char pickFirst) {
    return ApplyArguments(firstFixed, second, secondFixed, direction, correction,
                          magnitude, pickFirst);
}
}  // namespace nfs::car
