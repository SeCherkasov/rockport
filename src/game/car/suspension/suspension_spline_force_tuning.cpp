#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#endif
#include "game/car/suspension/suspension_spline_forces_internal.h"
#include "game/math/vectors/vector_constants.h"
#include "game/car/suspension/suspension_spline_steering.h"

namespace nfs::car {
using namespace spline_forces;
void SuspensionSpline::PrepareWheelForces(SuspensionForceContext& context) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& state = context.state;
    auto& storage = View(*this);
    context.initialStep = std::bit_cast<float>(state.step.bits);
    auto& rotatedCog = context.rotatedCog;
    auto& worldCog = context.worldCog;
    auto& progression = context.progression;
    auto& bump = context.bump;
    auto& rebound = context.rebound;
    auto& valve = context.valve;
    auto& exponent = context.exponent;
    auto& spring = context.spring;
    auto& travel = context.travel;
    auto& ride = context.ride;
    auto& sway = context.sway;
    auto& direction = context.direction;
    auto& forceSum = context.forceSum;
    auto& torqueSum = context.torqueSum;
    // 0x006AE710..0x006AE788: steering, the rotated centre of gravity and
    // the dropped time.
    float first[3] = {0.0f, 0.0f, 0.0f};
    float second[3] = {0.0f, 0.0f, 0.0f};
    SuspensionSteeringArguments steering{{&state}, first, second};
    BuildSteeringDirections(steering);
    context.mass = std::bit_cast<float>(state.bodyAmount.bits);

    ::nfs::math::TransformVector_401670(&state.driveVector, &state, rotatedCog);
    ::nfs::sim::SimulationClock::ElapsedSeconds();

    // 0x006AE78A..0x006AE8AF: the axle pairs; both sway factors stay wide.
    Attributes* const info = storage.attributes;

    const float frontBump = info->bump[0];
    progression[0] = info->progression[0].bits;
    bump[0] = Narrow(Wide(frontBump) * wheel_forces::ForcePounds());
    rebound[0] = Narrow(Wide(info->rebound[0]) * wheel_forces::ForcePounds());
    valve[0] = Narrow(Wide(info->valve[0]) * wheel_forces::ForceInches());
    exponent[0] = Narrow(Wide(One()) - info->exponentInput[0]);
    spring[0] = Narrow(Wide(info->spring[0]) * wheel_forces::ForcePounds());
    const Real sway0 = Wide(info->sway[0]) * wheel_forces::ForcePounds();
    travel[0] = Narrow(Wide(info->travel[0]) * wheel_forces::ForceInches());
    ride[0] = Narrow(Wide(info->ride[0]) * wheel_forces::ForceInches());
    bump[1] = Narrow(Wide(info->bump[1]) * wheel_forces::ForcePounds());
    rebound[1] = Narrow(Wide(info->rebound[1]) * wheel_forces::ForcePounds());
    valve[1] = Narrow(Wide(info->valve[1]) * wheel_forces::ForceInches());
    exponent[1] = Narrow(Wide(One()) - info->exponentInput[1]);
    Wheel* const frontLeft = storage.wheels[0];
    Wheel* const frontRight = storage.wheels[1];
    spring[1] = Narrow(Wide(info->spring[1]) * wheel_forces::ForcePounds());
    const Real sway1 = Wide(info->sway[1]) * wheel_forces::ForcePounds();
    travel[1] = Narrow(Wide(info->travel[1]) * wheel_forces::ForceInches());
    const float rearRide = info->ride[1];
    progression[1] = info->progression[1].bits;
    ride[1] = Narrow(Wide(rearRide) * wheel_forces::ForceInches());
    Wheel* const rearLeft = storage.wheels[2];
    Wheel* const rearRight = storage.wheels[3];

    // 0x006AE8AF..0x006AE956: sway; the negated ones come from the wide
    // front product and from the stored rear one.

    const Real front =
        (Wide(frontLeft->compression.value) -
         frontRight->compression.value) *
        sway0;
    StoreFrontSway(front, sway[0], sway[1]);
    sway[2] = Narrow((Wide(rearLeft->compression.value) -
                      rearRight->compression.value) *
                     sway1);
    sway[3] = Narrow(-Wide(sway[2]));

    // 0x006AE956..0x006AE9EC: each wheel's own direction, then the world
    // centre of gravity.
    // The original copies these words with integer moves.

    for (unsigned k = 0; k < 3; ++k) {
        direction[0][k] = std::bit_cast<unsigned>(second[k]);
        direction[1][k] = std::bit_cast<unsigned>(first[k]);
    }

    for (unsigned k = 0; k < 3; ++k) direction[2][k] = Axes(state).forward.bits[k];
    for (unsigned k = 0; k < 3; ++k) direction[3][k] = Axes(state).forward.bits[k];
    ::nfs::math::TransformPoint(
        reinterpret_cast<const float*>(&state.driveVector), &state, worldCog);

    const unsigned initialX = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    const unsigned initialY = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    const unsigned initialZ = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    forceSum[0] = torqueSum[0] = std::bit_cast<float>(initialX);
    forceSum[1] = torqueSum[1] = std::bit_cast<float>(initialY);
    forceSum[2] = torqueSum[2] = std::bit_cast<float>(initialZ);

    });
}
} // namespace nfs::car
