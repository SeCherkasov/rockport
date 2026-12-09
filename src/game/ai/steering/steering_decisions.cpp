#include "game/ai/steering/steering_decisions.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include <bit>

namespace nfs::ai {
namespace {
template <class Real> struct SteeringKernel {
    static Real Wide(float value) { return value; }
    static float Round(Real value) {
        volatile float cell = static_cast<float>(value);
        return cell;
    }
    static void AddSample(float* steer, const float* sample) {
        steer[0] = Round(Wide(sample[0]) + steer[0]);
        steer[1] = Round(Wide(sample[1]) + steer[1]);
        steer[2] = Round(Wide(sample[2]) + steer[2]);
    }
    static void Average(float* steer, const float* centre, volatile unsigned& meanY, volatile float& count) {
        const Real inverse = Real(1) / count;
        const Real x = inverse * steer[0];
        steer[0] = Round(x);
        const Real y = inverse * steer[1];
        meanY = std::bit_cast<unsigned>(Round(y));
        steer[1] = Round(y);
        const Real z = inverse * steer[2];
        count = Round(z);
        steer[2] = Round(z);
        steer[0] = Round(x - centre[0]);
        steer[1] = Round(Wide(std::bit_cast<float>(unsigned(meanY))) - centre[1]);
        steer[2] = Round(Wide(count) - centre[2]);
    }
    static math::Calculation Angle(const float* apart, const float* heading, volatile unsigned& cosine) {
        const Real dot =
            (Wide(apart[1]) * heading[1] + Wide(apart[2]) * heading[2]) + Wide(apart[0]) * heading[0];
        cosine = std::bit_cast<unsigned>(Round(dot));
        // Unordered follows the original upper FCOM parity branch to +1.
        if (!(dot < Real(1)))
            cosine = 0x3f800000u;
        else if (Real(-1) > Wide(std::bit_cast<float>(unsigned(cosine))))
            cosine = 0xbf800000u;
        const auto angle = math::ArcCosine(std::bit_cast<float>(unsigned(cosine)));
        return static_cast<Real>(angle * math::Calculation(std::bit_cast<float>(0x3e22f983u)));
    }
    static void CapSeek(float* seek, const float& speed, const float& maximum) {
        if (!(Wide(speed) > maximum))
            return;
        const Real scale = Wide(maximum) / speed;
        seek[0] = Round(Wide(seek[0]) * scale);
        seek[1] = Round(Wide(seek[1]) * scale);
        seek[2] = Round(Wide(seek[2]) * scale);
    }
    static float Length(const float* vector, bool firstComponentFirst) {
        const unsigned first = firstComponentFirst ? 0 : 2;
        const unsigned last = firstComponentFirst ? 2 : 0;
        const float squared = Round((Wide(vector[first]) * vector[first] + Wide(vector[1]) * vector[1]) +
                                    Wide(vector[last]) * vector[last]);
        return Round(static_cast<Real>(::nfs::SquareRoot(squared)));
    }
    static void Project(float* seek, const float* separation, const float* avoid, const float* affinity,
                        float* steer, const PursuitProjectionTuning& tuning) {
        const Real x = Wide(separation[0]) + avoid[0];
        const Real y = Wide(separation[1]) + avoid[1];
        steer[2] = Round(Wide(separation[2]) + avoid[2]);
        steer[0] = Round(Wide(affinity[0]) + x);
        steer[1] = Round(Wide(affinity[1]) + y);
        const Real z = Wide(affinity[2]) + steer[2];
        steer[2] = Round(z);
        const float dot = Round((z * seek[2] + Wide(steer[1]) * seek[1]) + Wide(steer[0]) * seek[0]);
        const float squared =
            Round((Wide(seek[2]) * seek[2] + Wide(seek[1]) * seek[1]) + Wide(seek[0]) * seek[0]);
        const Real projected = (Real(-1) / static_cast<Real>(::nfs::SquareRoot(squared))) * dot;
        Real carriedX = seek[0], carriedZ = seek[2];
        if (projected > tuning.epsilon) {
            const float blend = Round((Wide(tuning.threshold) - projected) * tuning.slope);
            const Real weight = blend > 0.0f ? (Real(1) < blend ? Real(1) : Wide(blend)) : Real(0);
            const Real pushSquared =
                (Wide(steer[2]) * steer[2] + Wide(steer[1]) * steer[1]) + Wide(steer[0]) * steer[0];
            const Real scale = Wide(dot) / pushSquared;
            const Real componentX = Wide(steer[0]) * scale;
            const float componentY = Round(Wide(steer[1]) * scale);
            const float componentZ = Round(Wide(steer[2]) * scale);
            const float remainderX = Round(Wide(seek[0]) - componentX);
            const float remainderY = Round(Wide(seek[1]) - componentY);
            const float remainderZ = Round(Wide(seek[2]) - componentZ);
            const Real weightedX = componentX * weight;
            seek[1] = Round(Wide(componentY) * weight);
            seek[2] = Round(Wide(componentZ) * weight);
            carriedX = Wide(remainderX) + weightedX;
            seek[1] = Round(Wide(remainderY) + seek[1]);
            carriedZ = Wide(remainderZ) + seek[2];
        }
        steer[0] = Round(Wide(steer[0]) + carriedX);
        steer[1] = Round(Wide(steer[1]) + seek[1]);
        steer[2] = Round(Wide(steer[2]) + carriedZ);
    }
    static void Slow(float* steer, const float* velocity, float* work, const PursuitCurveTuning& tuning) {
        if (!(Wide(work[0]) > tuning.minimumSpeed) || !(Wide(work[1]) > tuning.minimumSpeed))
            return;
        const Real dot =
            (Wide(steer[2]) * velocity[2] + Wide(steer[0]) * velocity[0]) + Wide(steer[1]) * velocity[1];
        const Real cosine = dot / (Wide(work[1]) * work[0]);
        work[2] = Round((Wide(steer[2]) * steer[2] + Wide(steer[1]) * steer[1]) + Wide(steer[0]) * steer[0]);
        work[3] = Round(Real(1) - cosine);
        const Real curvature =
            (Wide(work[3]) / static_cast<Real>(::nfs::SquareRoot(work[2]))) * work[0] * tuning.scale;
        Real limit = Wide(tuning.base) - curvature;
        if (Wide(tuning.minimum) > limit)
            limit = tuning.minimum;
        if (limit < work[1]) {
            const Real scale = limit / work[1];
            steer[0] = Round(Wide(steer[0]) * scale);
            steer[1] = Round(Wide(steer[1]) * scale);
            steer[2] = Round(Wide(steer[2]) * scale);
        }
    }
};
} // namespace
void AddSteeringSample(float* steer, const float* sample) {
    math::WithPrecision([&]<class Real> { SteeringKernel<Real>::AddSample(steer, sample); });
}
void AverageRelativeSteering(float* steer, const float* centre, volatile unsigned& meanY,
                             volatile float& count) {
    math::WithPrecision([&]<class Real> { SteeringKernel<Real>::Average(steer, centre, meanY, count); });
}
math::Calculation SteeringAngleInTurns(const float* apart, const float* heading, volatile unsigned& cosine) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return SteeringKernel<Real>::Angle(apart, heading, cosine);
    });
}
void CapPursuitSeek(float* seek, const float& speed, const float& maximum) {
    math::WithPrecision([&]<class Real> { SteeringKernel<Real>::CapSeek(seek, speed, maximum); });
}
float MeasurePursuitVector(const float* vector, bool firstComponentFirst) {
    return math::WithPrecision(
        [&]<class Real> { return SteeringKernel<Real>::Length(vector, firstComponentFirst); });
}
void ProjectPursuitSteering(float* seek, const float* separation, const float* avoid, const float* affinity,
                            float* steer, const PursuitProjectionTuning& tuning) {
    math::WithPrecision(
        [&]<class Real> { SteeringKernel<Real>::Project(seek, separation, avoid, affinity, steer, tuning); });
}
void SlowPursuitForCurve(float* steer, const float* velocity, float* work, const PursuitCurveTuning& tuning) {
    math::WithPrecision([&]<class Real> { SteeringKernel<Real>::Slow(steer, velocity, work, tuning); });
}
} // namespace nfs::ai

namespace nfs::ai {
void PublishPursuitDrive(float* steer, const PursuitDriveRuntime& runtime) {
    runtime.desiredSpeed(runtime.context, MeasurePursuitVector(steer, false));
    const float* const position = runtime.position(runtime.context);
    math::WithPrecision([&]<class Real> {
        // A component store precedes the next position read if they overlap.
        steer[0] = static_cast<float>(Real(steer[0]) + position[0]);
        steer[1] = static_cast<float>(Real(steer[1]) + position[1]);
        steer[2] = static_cast<float>(Real(steer[2]) + position[2]);
    });
    runtime.destination(runtime.context, steer);
    runtime.mode(runtime.context, 7);
}
} // namespace nfs::ai
