#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#endif
#include "game/math/scalar/power.h"
#include "game/math/vectors/vector_constants.h"
#include "game/car/suspension/suspension_spline_forces_internal.h"

namespace nfs::car {
using namespace spline_forces;
void SuspensionSpline::SolveWheelContact(SuspensionForceContext& context, unsigned i) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& state = context.state;
    auto& storage = View(*this);
    auto& dT = context.initialStep;
    auto& mass = context.mass;
    auto& onGround = context.onGround;
    auto& maxDelta = context.maxDelta;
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
    auto& resolved = context.resolved;

    // 0x006AEA52..0x006AEA97: place the wheel around the rotated cog.
    const float sourceHeight = state.bodyVector.value[1];

    Wheel* const wheel = storage.wheels[i];
    const unsigned placeStep = state.step.bits;
    const float height = Narrow(Wide(sourceHeight) + sourceHeight);
    const unsigned axle = i >> 1;
    Place(storage,i,*wheel,state,rotatedCog,placeStep,height);

    // 0x006AEA9C..0x006AEB8E: lateral = unit(direction x ground), every
    // product rounded; the products are used again below.
    const float groundZ = std::bit_cast<float>(wheel->groundNormal.bits[2]);
    const float groundX = std::bit_cast<float>(wheel->groundNormal.bits[0]);
    const float groundY = std::bit_cast<float>(wheel->groundNormal.bits[1]);
    const float dirX = std::bit_cast<float>(direction[i][0]);
    const float dirY = std::bit_cast<float>(direction[i][1]);
    const float dirZ = std::bit_cast<float>(direction[i][2]);
    const float zy = Narrow(Wide(dirZ) * groundY);
    const float yz = Narrow(Wide(dirY) * groundZ);
    const float zx = Narrow(Wide(groundZ) * dirX);
    const float xz = Narrow(Wide(dirZ) * groundX);
    const float yx = Narrow(Wide(dirY) * groundX);
    const float xy = Narrow(Wide(groundY) * dirX);
    float lateral[3];
    lateral[0] = Narrow(Wide(zy) - yz);
    lateral[1] = Narrow(Wide(zx) - xz);
    lateral[2] = Narrow(Wide(yx) - xy);
    ::nfs::math::NormaliseIntoGated(lateral, lateral);

    // 0x006AEB93..0x006AEC94: upness, compression, overshoot.
    const float penetration = std::bit_cast<float>(wheel->penetration.bits);
    const Real dot =
        (Wide(groundY) * Axes(state).up.value[1] +
         Wide(groundZ) * Axes(state).up.value[2]) +
        Wide(groundX) * Axes(state).up.value[0];
    const float rounded = Narrow(dot);
    float upness;
    if (dot < Wide(One())) {
        upness = (Zero() > rounded) ? Zero() : rounded;
    } else {
        upness = One();
    }
    Real compression = Wide(upness) * ride[axle] + penetration;
    const unsigned limitBits = std::bit_cast<unsigned>(travel[axle]);
    const float limit = std::bit_cast<float>(limitBits);
    if (wheel->compression.value == Zero()) {
        const Real over = compression - limit;
        maxDelta = Narrow(maxDelta > over ? Wide(maxDelta) : over);
    }
    compression = (compression > Wide(Zero())) ? compression : Wide(Zero());
    float stored = Narrow(compression);
    if (compression > limit) {
        const Real over = compression - limit;
        maxDelta = Narrow(maxDelta > over ? Wide(maxDelta) : over);
        stored = std::bit_cast<float>(limitBits);
    }

    if (stored > Zero() && upness > wheel_forces::ForceMinimumUpness(storage)) {
        // 0x006AECBA..0x006AED67: spring force, then the damper
        // velocity bent by _CIpow above the valve speed.
        ++onGround;
        const Real rise =
            (Wide(stored) - wheel->compression.value) / dT;
        const float riseRounded = Narrow(rise);
        Real velocity = rise;
        if (valve[axle] > wheel_forces::ForceEpsilon() &&
            exponent[axle] < One()) {
            const Real magnitude = (rise < Wide(Zero())) ? -rise : rise;
            const float magnitudeRounded = Narrow(magnitude);
            if (magnitude > valve[axle]) {
                const Real bent =
                    ::nfs::math::Power(
                        Wide(magnitudeRounded) / valve[axle],
                        exponent[axle]) *
                    valve[axle];
                velocity = (riseRounded > Zero()) ? bent : -bent;
            }
        }
        const float springForce = Narrow(
            ((Wide(stored) * std::bit_cast<float>(progression[axle]) +
              One()) *
             spring[axle]) *
            stored);

        // 0x006AED8A..0x006AEDF9: damper, sway, spring; the sum stays
        // wide.
        Real damper =
            velocity * ((velocity > Wide(Zero())) ? bump[axle] : rebound[axle]);
        const Real blowout =
            (Wide(mass) * storage.attributes->blowout) *
            wheel_forces::ForceGravity();
        if (damper > blowout) {
            damper = Wide(Zero());
        }
        Real push = (damper + sway[i]) + springForce;
        if (!(push > Wide(Zero()))) {
            push = Wide(Zero());
        }

        // 0x006AEDF9..0x006AEE1E: the vertical force.
        const float verticalX = Narrow(Wide(Axes(state).up.value[0]) * push);
        const float verticalY = Narrow(Wide(Axes(state).up.value[1]) * push);
        const float verticalZ = Narrow(Wide(Axes(state).up.value[2]) * push);

        // 0x006AEE1E..0x006AEF21: load factor from c = direction x back,
        // back being the reversed lateral from the kept products.
        const float backX = Narrow(Wide(yz) - zy);
        const float backY = Narrow(Wide(xz) - zx);
        const float backZ = Narrow(Wide(xy) - yx);
        const float crossX =
            Narrow(Wide(backY) * dirZ - Wide(backZ) * dirY);
        const float crossY =
            Narrow(Wide(backZ) * dirX - Wide(dirZ) * backX);
        const float crossZ =
            Narrow(Wide(dirY) * backX - Wide(backY) * dirX);
        Real factor =
            ((Wide(crossZ) * groundZ + Wide(crossY) * groundY) +
             Wide(crossX) * groundX) *
                wheel_forces::ForceFour() -
            wheel_forces::ForceThree();
        if (!(factor > wheel_forces::ForceMinimumScale())) {
            factor = wheel_forces::ForceMinimumScale();
        }

        // 0x006AEF21..0x006AEFCC: the slip speeds are taken against the
        // tyre's previous inputs, then the tyre takes the new ones.
        const unsigned configureStep = state.step.bits;
        const float load = Narrow(push * factor);
        const float sideways =
            Narrow((Wide(lateral[2]) * wheel->velocity.value[2] +
                    Wide(lateral[0]) * wheel->velocity.value[0]) +
                   Wide(lateral[1]) * wheel->velocity.value[1]);
        const float rolling =
            Narrow((Wide(dirZ) * wheel->velocity.value[2] +
                    Wide(dirX) * wheel->velocity.value[0]) +
                   Wide(dirY) * wheel->velocity.value[1]);
        const Real inverse = Wide(One()) / state.step.value;
        const float slipSide =
            Narrow((Wide(sideways) - wheel->previousLateral.value) * inverse);
        const float slipRoll =
            Narrow((Wide(rolling) - wheel->previousRolling.value) * inverse);
        WheelConfigureArguments configuration{};
        configuration.sideways.bits = std::bit_cast<unsigned>(sideways);
        configuration.rolling.bits = std::bit_cast<unsigned>(rolling);
        configuration.loadOrMagnitude.bits = std::bit_cast<unsigned>(load);
        configuration.step = configureStep;
        wheel->ConfigureContact(configuration);

        // 0x006AEFD1..0x006AF076: friction = direction * roll - lateral *
        // side, both times a quarter of the mass.
        const Real quarter =
            Wide(state.bodyAmount.value) * wheel_forces::ForceQuarter();
        const Real side = Wide(slipSide) * quarter;
        const Real upward = quarter * Wide(Zero());
        const Real roll = quarter * slipRoll;
        const Real against = -side;
        float friction[3];
        friction[0] =
            Narrow(Wide(dirX) * roll + Wide(lateral[0]) * against);
        friction[1] = Narrow(Wide(lateral[1]) * against);
        friction[2] = Narrow(Wide(lateral[2]) * against);
        friction[1] = Narrow(Wide(dirY) * roll + friction[1]);
        friction[2] = Narrow(Wide(dirZ) * roll + friction[2]);
        const Real magnitude =
            ::nfs::math::SquareRootRaw(Narrow(
                (upward * upward + roll * roll) + side * side));

        // 0x006AF07B..0x006AF0CB: cap by the load; the z part of the
        // rescale stays wide and is never stored.
        Friction* const table = storage.friction;
        Real frictionZ;
        if (magnitude > Wide(load) * table->cap[axle]) {
            const Real scale =
                (table->coefficient[axle] / magnitude) * load;
            friction[0] = Narrow(Wide(friction[0]) * scale);
            friction[1] = Narrow(Wide(friction[1]) * scale);
            frictionZ = scale * friction[2];
        } else {
            frictionZ = friction[2];
        }
        float force[3];
        force[0] = Narrow(Wide(friction[0]) + verticalX);
        force[1] = Narrow(Wide(friction[1]) + verticalY);
        force[2] = Narrow(frictionZ + verticalZ);

        // 0x006AF0CF..0x006AF1DD: the wheel's world position, and the
        // torque of the whole force about the world cog.
        // The x and z words and the result move as integers.
        SuspensionForceVector arm;
        arm.bits[0] = wheel->anchor.bits[0];
        arm.bits[1] = std::bit_cast<unsigned>(Narrow(
            (Wide(wheel->anchor.value[1]) + wheel->compression.value) -
            ride[axle]));
        arm.bits[2] = wheel->anchor.bits[2];
        float* const place = arm.values;
        ::nfs::math::TransformPoint(place, &state, place);
        const unsigned worldX = arm.bits[0];
        const unsigned worldY = arm.bits[1];
        const unsigned worldZ = arm.bits[2];
        const Real armX = Wide(std::bit_cast<float>(worldX)) -
                                 worldCog[0];
        const Real armY = Wide(std::bit_cast<float>(worldY)) -
                                 worldCog[1];
        const Real armZ = Wide(std::bit_cast<float>(worldZ)) -
                                 worldCog[2];
        wheel->worldPosition.bits[0] = worldX;
        wheel->worldPosition.bits[1] = worldY;
        wheel->worldPosition.bits[2] = worldZ;
        const float torqueX = Narrow(armY * force[2] - armZ * force[1]);
        const float torqueY = Narrow(armZ * force[0] - armX * force[2]);
        const float torqueZ = Narrow(armX * force[1] - armY * force[0]);

        // 0x006AF1DF..0x006AF25B: sums; only the vertical force counts.
        torqueSum[0] = Narrow(Wide(torqueSum[0]) + torqueX);
        torqueSum[1] = Narrow(Wide(torqueY) + torqueSum[1]);
        torqueSum[2] = Narrow(Wide(torqueZ) + torqueSum[2]);
        forceSum[0] = Narrow(Wide(verticalX) + forceSum[0]);
        forceSum[1] = Narrow(Wide(forceSum[1]) + verticalY);
        forceSum[2] = Narrow(Wide(verticalZ) + forceSum[2]);
        resolved = true;
    } else {
        // 0x006AF25D..0x006AF296: the free wheel.
        wheel->force.bits[0] = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        wheel->force.bits[1] = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        wheel->force.bits[2] = ::nfs::math::vectorConstants.ZeroVectorBits(2);
        const unsigned char locked = wheel->locked;
        wheel->freeSideInput = 0u;
        wheel->freeRollingInput = 0u;
        if (locked != 0) {
            wheel->lockedInput = 0u;
        }
    }

    // 0x006AF298..0x006AF2DE: air time and the compression kept.
    if (stored == Zero()) {
        wheel->airTime.value = Narrow(Wide(dT) + wheel->airTime.value);
    } else {
        wheel->airTime.bits = 0u;
    }
    wheel->compression.value = (stored > Zero()) ? stored : Zero();
    });
}
} // namespace nfs::car
