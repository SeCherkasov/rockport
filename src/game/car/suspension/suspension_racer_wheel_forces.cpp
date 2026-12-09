#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#endif
#include "game/math/scalar/power.h"
#include "game/math/vectors/vector_constants.h"
#if defined(__i386__)
#include "game/car/suspension/suspensionracer.h"
#endif
#include "game/car/suspension/progressive_wheel_body.h"
#include "game/car/suspension/free_wheel_response.h"
#if defined(__x86_64__)
#include "game/car/suspension/racer_steering.h"
#endif
#include "game/car/suspension/suspension_progressive_wheel_forces_internal.h"

namespace nfs::car {
using namespace wheel_forces;
Wheel* RacerWheelSuspension::WheelAt(unsigned index) {
    // The native callback count is not constrained to the declared four slots.
    // Preserve its unsigned scaled address rather than adding a bounds policy.
#if defined(__i386__)
    const unsigned address=reinterpret_cast<unsigned>(this)+0x1b4u+index*4u;
    return *reinterpret_cast<Wheel* volatile*>(address);
#else
    return *reinterpret_cast<Wheel* volatile*>(reinterpret_cast<volatile unsigned char*>(wheels)+std::size_t(index)*sizeof(Wheel*));
#endif
}
void RacerWheelSuspension::SolveWheelForces(ChassisState& state) {
    ProgressiveWheelPassContext context{state};
    PrepareForces(context);
    for (unsigned i = 0; i < 4; ++i) SolveContact(context, i);
    ResolveForces(context);
}

__attribute__((noinline)) void RacerWheelSuspension::PrepareForces(ProgressiveWheelPassContext& context) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& storage = *this;
    auto& state = context.state;
    auto& axes = Axes(state);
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
    context.initialStep = state.step.value;

    // 0x006AA038..0x006AA077: steering, then the wheel tuning.
    float steerA[3] = {0.0f, 0.0f, 0.0f};
    float steerB[3] = {0.0f, 0.0f, 0.0f};
#if defined(__i386__)
    SuspensionRacer::SteerEntry(this, &state, steerA, steerB);
    reinterpret_cast<SuspensionRacer*>(this)->TuneWheelParameters(state);
#else
    // The physical entry's first output word is `second`, then `first`.
    PrepareRacerWheelSteering(*steering,state,steerB,steerA);
    TuneRacerWheelParameters(*steering,state);
#endif

    // 0x006AA07C..0x006AA0B3: extra ride height, mass and the time.
    context.mass=state.bodyAmount.value;
#if defined(__i386__)
    void* const heightOwner = storage.heightOwner;
    unsigned extraBits=0;
    void* const heightSource=TableOf<HeightSourceTable>(heightOwner).height(heightOwner);
    if(heightSource!=nullptr)extraBits=static_cast<HeightSetting*>(heightSource)->extraRide.bits;
#else
    const unsigned extraBits=storage.runtime->ExtraRideHeight();
#endif
    context.time = Narrow(::nfs::sim::SimulationClock::ElapsedSeconds());

    // 0x006AA0BA..0x006AA1EC: the axle pairs; the front sway stays wide.
    AxleResponseAttributes* const info = storage.attributes;
    const float lbin = ForcePounds();
    const float inch = ForceInches();
    progression[0] = info->progression[0].bits;
    progression[1] = info->progression[1].bits;
    bump[0] = Narrow(Wide(info->bump[0]) * lbin);
    rebound[0] = Narrow(Wide(info->rebound[0]) * lbin);
    valve[0] = static_cast<float>(Wide(info->valve[0]) * inch);
    exponent[0] = Narrow(Wide(1.0f) - info->exponent[0]);
    spring[0] = Narrow(Wide(info->spring[0]) * lbin);
    const Real sway0 = Wide(info->sway[0]) * lbin;
    travel[0] = Narrow(Wide(info->travel[0]) * inch);
    const Real extra = Wide(std::bit_cast<float>(extraBits)) * inch;
    ride[0] = Narrow(Wide(info->ride[0]) * inch + extra);
    bump[1] = Narrow(Wide(info->bump[1]) * lbin);
    rebound[1] = Narrow(Wide(info->rebound[1]) * lbin);
    valve[1] = static_cast<float>(Wide(info->valve[1]) * inch);
    exponent[1] = Narrow(Wide(1.0f) - info->exponent[1]);
    spring[1] = Narrow(Wide(info->spring[1]) * lbin);
    const float sway1 = Narrow(Wide(info->sway[1]) * lbin);
    travel[1] = Narrow(Wide(info->travel[1]) * inch);
    ride[1] = Narrow(Wide(info->ride[1]) * inch + extra);

    sway[0] = Narrow((Wide(storage.wheels[0]->compression.value) -
                      storage.wheels[1]->compression.value) *
                     sway0);
    sway[1] = Narrow(-Wide(sway[0]));
    StoreFrontSway((Wide(storage.wheels[2]->compression.value) -
                    storage.wheels[3]->compression.value) * sway1, sway[2], sway[3]);

    // 0x006AA228..0x006AA36A: each wheel's own direction.
    for (unsigned k = 0; k < 3; ++k) {
        direction[0][k] = steerB[k];
        direction[1][k] = steerA[k];
        direction[2][k] = axes.forward.value[k];
        direction[3][k] = axes.forward.value[k];
    }
    });
}

void RacerWheelSuspension::SolveContact(ProgressiveWheelPassContext& context, unsigned i) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& storage = *this;
    auto& state = context.state;
    auto& axes = Axes(state);
    auto& dT = context.initialStep;
    auto& mass = context.mass;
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
    auto& onGround = context.onGround;
    auto& maxDelta = context.maxDelta;
    auto& resolved = context.resolved;

    Wheel* const wheel = WheelAt(i);
    const unsigned axle = i >> 1;

    // 0x006AA390..0x006AA3D4: place the wheel around state +0xB0.
    const float height =
        Narrow(Wide(state.bodyVector.value[1]) + state.bodyVector.value[1]);
    ForcePlace(ForceRuntime(storage),i,wheel,state,reinterpret_cast<const float*>(Address(&state.transformedDrive)),height);

    // 0x006AA3D9..0x006AA4C5: lateral = unit(direction x ground), every
    // product rounded; the products are used again below.
    const float groundX = wheel->groundNormal.value[0];
    const float groundY = wheel->groundNormal.value[1];
    const float groundZ = wheel->groundNormal.value[2];
    const float dirX = direction[i][0];
    const float dirY = direction[i][1];
    const float dirZ = direction[i][2];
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
    ::nfs::Named<::nfs::math::NormaliseIntoGatedFn>(&::nfs::math::NormaliseIntoGated)(lateral, lateral);

    // 0x006AA4CA..0x006AA5CD: upness, compression, overshoot; a
    // clamped wheel stamps the time.
    const float penetration = wheel->penetration.value;
    const Real dot =
        (Wide(groundY) * axes.up.value[1] +
         Wide(groundZ) * axes.up.value[2]) +
        Wide(groundX) * axes.up.value[0];
    const float rounded = Narrow(dot);
    float upness;
    if (dot < 1.0L) {
        upness = (0.0f > rounded) ? 0.0f : rounded;
    } else {
        upness = 1.0f;
    }
    Real compression = Wide(upness) * ride[axle] + penetration;
    const float limit = travel[axle];
    if (wheel->compression.value == 0.0f) {
        const Real over = compression - limit;
        maxDelta = Narrow(maxDelta > over ? Wide(maxDelta) : over);
    }
    compression = (compression > 0.0L) ? compression : 0.0L;
    float stored = Narrow(compression);
    if (compression > limit) {
        const Real over = compression - limit;
        maxDelta = Narrow(maxDelta > over ? Wide(maxDelta) : over);
        stored = limit;
        StampClamp(*wheel, std::bit_cast<unsigned>(context.time));
    }

    if (stored > 0.0f && upness > ForceMinimumUpness(storage)) {
        // 0x006AA5F5..0x006AA6D9: spring force, then the damper
        // velocity bent by _CIpow above the valve speed.
        ++onGround;
        const float inverse = Narrow(Wide(1.0f) / dT);
        const Real rise =
            (Wide(stored) - wheel->compression.value) * inverse;
        const float riseRounded = Narrow(rise);
        const float springForce = Narrow(
            ((Wide(stored) * std::bit_cast<float>(progression[axle]) +
              1.0f) *
             spring[axle]) *
            stored);
        Real velocity = rise;
        if (valve[axle] > ForceEpsilon() &&
            exponent[axle] < 1.0f) {
            const Real magnitude = (rise < 0.0L) ? -rise : rise;
            const float magnitudeRounded = Narrow(magnitude);
            if (magnitude > valve[axle]) {
                const Real bent =
                    ::nfs::math::Power(
                        Wide(magnitudeRounded) / valve[axle],
                        exponent[axle]) *
                    valve[axle];
                velocity = (riseRounded > 0.0f) ? bent : -bent;
            }
        }

        // 0x006AA6D9..0x006AA74B: damper, sway, spring; the sum stays
        // wide.
        Real damper =
            velocity * ((velocity > 0.0L) ? bump[axle] : rebound[axle]);
        const Real blowout =
            (Wide(mass) * storage.attributes->blowout) *
            ForceGravity();
        if (damper > blowout) {
            damper = 0.0L;
        }
        Real push = (damper + sway[i]) + springForce;
        if (!(push > 0.0L)) {
            push = 0.0L;
        }

        // 0x006AA74B..0x006AA7A7: vertical force and the reversed
        // lateral from the kept products.
        const float verticalX = Narrow(Wide(axes.up.value[0]) * push);
        const float verticalY = Narrow(Wide(axes.up.value[1]) * push);
        const float verticalZ = Narrow(Wide(axes.up.value[2]) * push);
        const float backX = Narrow(Wide(yz) - zy);
        const float backY = Narrow(Wide(xz) - zx);
        const float backZ = Narrow(Wide(xy) - yx);

        // 0x006AA7CF..0x006AA87C: load factor from c = direction x back.
        const float crossX =
            Narrow(Wide(backY) * dirZ - Wide(backZ) * dirY);
        const float crossY =
            Narrow(Wide(backZ) * dirX - Wide(dirZ) * backX);
        const float crossZ =
            Narrow(Wide(dirY) * backX - Wide(backY) * dirX);
        Real factor =
            ((Wide(crossZ) * groundZ + Wide(crossY) * groundY) +
             Wide(crossX) * groundX) *
                ForceFour() -
            ForceThree();
        if (!(factor > ForceMinimumScale())) {
            factor = ForceMinimumScale();
        }

        // 0x006AA87C..0x006AA8FD: the tyre update answers the grip.
        const float sideways =
            Narrow((Wide(lateral[1]) * wheel->velocity.value[1] +
                    Wide(lateral[0]) * wheel->velocity.value[0]) +
                   Wide(lateral[2]) * wheel->velocity.value[2]);
        const float rolling =
            Narrow((Wide(dirZ) * wheel->velocity.value[2] +
                    Wide(dirX) * wheel->velocity.value[0]) +
                   Wide(dirY) * wheel->velocity.value[1]);
#if defined(__i386__)
        const float grip = Narrow(
            ::nfs::CodeAt<RacerLoadedFn>(0x0069da90u)(
                wheel, sideways, rolling, state.speed.bits,
                Narrow(push * factor), state.step.bits));
#else
        const float grip=math::UpdateRacerTyre(wheel,storage.runtime->RacerTyre(i),sideways,rolling,state.speed.value,Narrow(push*factor),state.step.value);
#endif

        // 0x006AA901..0x006AA9AD: lateral force clamped by the stop.
        Real stop = (Wide(inverse) * sideways) *
                           (Wide(mass) * ForceQuarter());
        if (stop < 0.0L) {
            stop = -stop;
        }
        const float negative = Narrow(-stop);
        Real traction = (grip < stop) ? Wide(grip) : stop;
        traction = (negative > traction) ? Wide(negative) : traction;
        float side[3];
        side[0] = Narrow(Wide(lateral[0]) * traction);
        side[1] = Narrow(Wide(lateral[1]) * traction);
        side[2] = Narrow(Wide(lateral[2]) * traction);

        // 0x006AA9B6..0x006AAA2A: drive = unit(lateral x ground).
        float drive[3];
        drive[0] = Narrow(Wide(lateral[1]) * groundZ -
                          Wide(lateral[2]) * groundY);
        drive[1] = Narrow(Wide(lateral[2]) * groundX -
                          Wide(groundZ) * lateral[0]);
        drive[2] = Narrow(Wide(groundY) * lateral[0] -
                          Wide(lateral[1]) * groundX);
        ::nfs::Named<::nfs::math::NormaliseIntoGatedFn>(&::nfs::math::NormaliseIntoGated)(drive, drive);

        // 0x006AAA2F..0x006AAAC5: force = side + drive * pull + vertical.
        const float pull = wheel->pull.value;
        const Real driveX = Wide(drive[0]) * pull;
        const float driveY = Narrow(Wide(drive[1]) * pull);
        const float driveZ = Narrow(Wide(drive[2]) * pull);
        const Real sumX = driveX + side[0];
        const Real sumY = Wide(side[1]) + driveY;
        const float sumZ = Narrow(Wide(side[2]) + driveZ);
        wheel->force.value[0] = Narrow(sumX + verticalX);
        wheel->force.value[1] = Narrow(sumY + verticalY);
        wheel->force.value[2] = Narrow(Wide(sumZ) + verticalZ);
        resolved = true;
    } else {
        // 0x006AAACE..0x006AAAF3: the free wheel.
        wheel->force.bits[0] = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        wheel->force.bits[1] = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        wheel->force.bits[2] = ::nfs::math::vectorConstants.ZeroVectorBits(2);
#if defined(__i386__)
        ::nfs::CodeAt<FreeWheelFn>(0x0068e370u)(wheel,std::bit_cast<unsigned>(dT));
#else
        math::StepUnloadedRacerTyre(wheel,storage.runtime->RacerTyre(i),dT);
#endif
    }

    // 0x006AAAF8..0x006AAB45: preserve the existing kept F32 seam.
    const float kept = std::bit_cast<float>(
        ::nfs::Opaque(std::bit_cast<unsigned>(stored)));
    if (kept == 0.0f) {
        wheel->airTime.value = Narrow(Wide(dT) + wheel->airTime.value);
    } else {
        wheel->airTime.bits = 0u;
    }
    wheel->compression.value = (kept > 0.0f) ? kept : 0.0f;
    });
}

void RacerWheelSuspension::ResolveForces(ProgressiveWheelPassContext& context) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& storage = *this;
    auto& state = context.state;
    auto& axes = Axes(state);
    auto& ride = context.ride;
    auto& onGround = context.onGround;
    auto& maxDelta = context.maxDelta;
    auto& resolved = context.resolved;

    if (resolved) {
        // 0x006AAB81..0x006AAD94: positions, summed force and torque. The
        // count is asked before the loop and again after each wheel.
        float torqueSum[3];
        float forceSum[3];
        for (unsigned k = 0; k < 3; ++k) {
            const unsigned zero = ::nfs::math::vectorConstants.ZeroVectorBits(k);
            torqueSum[k] = std::bit_cast<float>(zero);
            forceSum[k] = std::bit_cast<float>(zero);
        }
        unsigned count = ForceWheelCount(storage);
        for (unsigned i = 0; count != 0 && i < count;) {
            Wheel* const wheel = WheelAt(i);
            const float armX = wheel->anchor.value[0];
            const float armZ = wheel->anchor.value[2];
            const float armY = Narrow(
                (Wide(wheel->anchor.value[1]) + wheel->compression.value) -
                ride[i >> 1]);
            const float worldX = Narrow(
                ((Wide(armZ) * axes.forward.value[0] + Wide(armY) * axes.up.value[0]) + Wide(armX) * axes.right.value[0]) +
                axes.position.value[0]);
            const float worldY = Narrow(
                ((Wide(armY) * axes.up.value[1] + Wide(armZ) * axes.forward.value[1]) + Wide(armX) * axes.right.value[1]) +
                axes.position.value[1]);
            const float worldZ = Narrow(
                ((Wide(armZ) * axes.forward.value[2] + Wide(armY) * axes.up.value[2]) + Wide(armX) * axes.right.value[2]) +
                axes.position.value[2]);
            wheel->worldPosition.value[0] = worldX;
            wheel->worldPosition.value[1] = worldY;
            wheel->worldPosition.value[2] = worldZ;

            const float armToX =
                Narrow((Wide(worldX) - state.transformedDrive.value[0]) - axes.position.value[0]);
            const Real armToY =
                (Wide(worldY) - state.transformedDrive.value[1]) - axes.position.value[1];
            const Real armToZ =
                Wide(Narrow(Wide(worldZ) - state.transformedDrive.value[2])) - axes.position.value[2];
            const float forceX = wheel->force.value[0];
            const float forceY = wheel->force.value[1];
            const float forceZ = wheel->force.value[2];
            const float torqueX = Narrow(armToY * forceZ - armToZ * forceY);
            const float torqueY =
                Narrow(armToZ * forceX - Wide(armToX) * forceZ);
            const float torqueZ =
                Narrow(Wide(armToX) * forceY - armToY * forceX);
            forceSum[0] = Narrow(Wide(forceSum[0]) + wheel->force.value[0]);
            forceSum[1] = Narrow(Wide(forceSum[1]) + wheel->force.value[1]);
            forceSum[2] = Narrow(Wide(forceSum[2]) + wheel->force.value[2]);
            torqueSum[0] = Narrow(Wide(torqueX) + torqueSum[0]);
            torqueSum[1] = Narrow(Wide(torqueY) + torqueSum[1]);
            torqueSum[2] = Narrow(Wide(torqueZ) + torqueSum[2]);
            ++i;
            count = ForceWheelCount(storage);
        }

        // 0x006AAD9A..0x006AAE07: the torque along the up row rescaled.
        const bool doubled = state.chassisCode == 1;
        const Real along = (Wide(torqueSum[2]) * axes.up.value[2] +
                                   Wide(torqueSum[1]) * axes.up.value[1]) +
                                  Wide(torqueSum[0]) * axes.up.value[0];
        Real scaled = along * storage.landing->torqueScale;
        if (doubled) {
            scaled = scaled * ForceLandingScale();
        }
        const Real extraTorque = scaled - along;
        torqueSum[0] = Narrow(extraTorque * axes.up.value[0] + torqueSum[0]);
        torqueSum[1] = Narrow(extraTorque * axes.up.value[1] + torqueSum[1]);
        torqueSum[2] = Narrow(extraTorque * axes.up.value[2] + torqueSum[2]);
        ForceResolve(storage,forceSum,torqueSum);
    }

    // 0x006AAE0D..0x006AAE6F: lift the wheels and the body by the overshoot.
    if (maxDelta > 0.0f) {
        unsigned count = ForceWheelCount(storage);
        for (unsigned i = 0; count != 0 && i < count;) {
            Wheel* const wheel = WheelAt(i);
            wheel->worldPosition.value[1] =
                Narrow(Wide(maxDelta) + wheel->worldPosition.value[1]);
            ++i;
            count = ForceWheelCount(storage);
        }
        ForceLift(storage,maxDelta);
    }

    // 0x006AAE72..0x006AAF2C: first landing turns the spin into the world.
    if (onGround != 0 && storage.loadedWheels == 0) {
        state.dampingAxisY.value[2] =
            Narrow(Wide(state.dampingAxisY.value[2]) * ForceHalf());
        state.dampingAxisY.value[1] =
            Narrow(Wide(state.dampingAxisY.value[1]) * ForceHalf());
        const float spinX = state.dampingAxisY.value[0];
        const float spinY = state.dampingAxisY.value[1];
        const float spinZ = state.dampingAxisY.value[2];
        state.residualMotion.value[0] = Narrow(
            (Wide(spinZ) * axes.forward.value[0] + Wide(spinY) * axes.up.value[0]) + Wide(spinX) * axes.right.value[0]);
        state.residualMotion.value[1] = Narrow(
            (Wide(spinZ) * axes.forward.value[1] + Wide(spinY) * axes.up.value[1]) + Wide(spinX) * axes.right.value[1]);
        state.residualMotion.value[2] = Narrow(
            (Wide(spinZ) * axes.forward.value[2] + Wide(spinY) * axes.up.value[2]) + Wide(spinX) * axes.right.value[2]);
        ForceSpin(storage,reinterpret_cast<const float*>(Address(&state.residualMotion)));
    }
    storage.loadedWheels = onGround;
    });
}

void NFS_THISCALL RacerWheelSuspension::SolveWheelForcesEntry(void* self, void* state) {
    static_cast<RacerWheelSuspension*>(self)->SolveWheelForces(*static_cast<ChassisState*>(state));
}
} // namespace nfs::car
#if defined(__i386__)
NFS_BIND_CODE(0x006aa020, nfs::car::RacerWheelSuspension::SolveWheelForcesEntry);
NFS_DIAGNOSTIC_CODE(0x006aa020, nfs::car::RacerWheelSuspension::SolveWheelForcesEntry);

#endif
