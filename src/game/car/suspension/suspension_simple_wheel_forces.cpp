#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#endif
#include "game/math/scalar/power.h"
#include "game/math/vectors/vector_constants.h"
#include "game/car/suspension/suspension_progressive_wheel_forces_internal.h"
#if defined(__i386__)
#include "game/car/suspension/suspensionsimple.h"
#endif
#include "game/car/suspension/progressive_wheel_body.h"
#include "game/car/suspension/free_wheel_response.h"

namespace nfs::car {
using namespace wheel_forces;
void SimpleWheelSuspension::SolveWheelForces(ChassisState& state) {
    ProgressiveWheelPassContext context{state};
    PrepareForces(context);
    for (unsigned i = 0; i < 4; ++i) SolveContact(context, i);
    ResolveForces(context);
}

void SimpleWheelSuspension::PrepareForces(ProgressiveWheelPassContext& context) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& storage = *this;
    auto& state = context.state;
    auto& axes = Axes(state);
    auto& scale = context.scale;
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

    // 0x006AC499..0x006AC4CB: the two steering directions.
    float steerA[3] = {0.0f, 0.0f, 0.0f};
    float steerB[3] = {0.0f, 0.0f, 0.0f};
#if defined(__i386__)
    SuspensionSimple::SteerEntry(this, &state, steerA, steerB);
#else
    BuildSteeringDirections(state,steerA,steerB);
#endif

    // 0x006AC4D0..0x006AC5B8: hand brake on the rear, brake on all four.
    storage.wheels[2]->handBrake.bits = state.stopInput.bits;
    storage.wheels[3]->handBrake.bits = state.stopInput.bits;
    storage.wheels[0]->brake.bits = state.brake.bits;
    storage.wheels[1]->brake.bits = state.brake.bits;
    storage.wheels[2]->brake.bits = state.brake.bits;
    storage.wheels[3]->brake.bits = state.brake.bits;

    // 0x006AC5BE..0x006AC600: the traction scale handed to the tyres.
    context.scale = 0x3f000000u;
    if (state.chassisMode == 3 && state.chassisCode != 1) {
#if defined(__i386__)
        void* const source = storage.tractionSource;
        const Real raw =
            source != nullptr
                ? TableOf<TractionScaleTable>(source).scale(source)
                : 0.0L;
        scale = std::bit_cast<unsigned>(
            Narrow(raw * NFS_OBJ(rdata_008ABCD8, .field_00) +
                   NFS_OBJ(rdata_008AADC0, .field_00)));
#else
        const Real raw=storage.runtime->TractionScale();
        scale=std::bit_cast<unsigned>(Narrow(raw*std::bit_cast<float>(0x3e8a3d70u)+std::bit_cast<float>(0x3e6b851fu)));
#endif
    }
    context.mass = state.bodyAmount.value;

    // 0x006AC614..0x006AC7C2: the axle pairs; the sway pair stays wide.
    AxleResponseAttributes* const info = storage.attributes;
    const float lbin = ForcePounds();
    const float inch = ForceInches();
    progression[0] = info->progression[0].bits;
    progression[1] = info->progression[1].bits;
    bump[0] = Narrow(Wide(info->bump[0]) * lbin);
    rebound[0] = Narrow(Wide(info->rebound[0]) * lbin);
    valve[0] = Narrow(Wide(info->valve[0]) * inch);
    exponent[0] = Narrow(Wide(1.0f) - info->exponent[0]);
    spring[0] = Narrow(Wide(info->spring[0]) * lbin);
    const Real sway0 = Wide(info->sway[0]) * lbin;
    travel[0] = Narrow(Wide(info->travel[0]) * inch);
    ride[0] = Narrow(Wide(info->ride[0]) * inch);
    bump[1] = Narrow(Wide(info->bump[1]) * lbin);
    rebound[1] = Narrow(Wide(info->rebound[1]) * lbin);
    valve[1] = Narrow(Wide(info->valve[1]) * inch);
    exponent[1] = Narrow(Wide(1.0f) - info->exponent[1]);
    spring[1] = Narrow(Wide(info->spring[1]) * lbin);
    const Real sway1 = Wide(info->sway[1]) * lbin;
    travel[1] = Narrow(Wide(info->travel[1]) * inch);
    ride[1] = Narrow(Wide(info->ride[1]) * inch);

    StoreFrontSway((Wide(storage.wheels[0]->compression.value) -
                    storage.wheels[1]->compression.value) * sway0, sway[0], sway[1]);
    sway[2] = Narrow((Wide(storage.wheels[2]->compression.value) -
                      storage.wheels[3]->compression.value) *
                     sway1);
    sway[3] = -sway[2];

    // 0x006AC754..0x006AC868: each wheel's own direction.
    for (unsigned k = 0; k < 3; ++k) {
        direction[0][k] = steerB[k];
        direction[1][k] = steerA[k];
        direction[2][k] = axes.forward.value[k];
        direction[3][k] = axes.forward.value[k];
    }
    });
}

void SimpleWheelSuspension::SolveContact(ProgressiveWheelPassContext& context, unsigned i) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& storage = *this;
    auto& state = context.state;
    auto& axes = Axes(state);
    auto& dT = context.initialStep;
    auto& mass = context.mass;
    auto& scale = context.scale;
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

    Wheel* const wheel = storage.wheels[i];
    const unsigned axle = i >> 1;

    // 0x006AC882..0x006AC8C6: place the wheel around state +0xB0.
    const float height =
        Narrow(Wide(state.bodyVector.value[1]) + state.bodyVector.value[1]);
    ForcePlace(ForceRuntime(storage),i,wheel,state,reinterpret_cast<const float*>(Address(&state.transformedDrive)),height);

    // 0x006AC8CB..0x006AC933: lateral = unit(direction x ground).
    const float normalX = direction[i][0];
    const float normalY = direction[i][1];
    const float normalZ = direction[i][2];
    float lateral[3];
    lateral[0] = Narrow(Wide(normalZ) * wheel->groundNormal.value[1] -
                        Wide(normalY) * wheel->groundNormal.value[2]);
    lateral[1] = Narrow(Wide(normalX) * wheel->groundNormal.value[2] -
                        Wide(wheel->groundNormal.value[0]) * normalZ);
    lateral[2] = Narrow(Wide(wheel->groundNormal.value[0]) * normalY -
                        Wide(normalX) * wheel->groundNormal.value[1]);
    ::nfs::Named<::nfs::math::NormaliseIntoGatedFn>(&::nfs::math::NormaliseIntoGated)(lateral, lateral);

    // 0x006AC938..0x006ACA2B: upness, compression, overshoot.
    const float penetration = wheel->penetration.value;
    const Real dot =
        (Wide(wheel->groundNormal.value[0]) * axes.up.value[0] +
         Wide(axes.up.value[2]) * wheel->groundNormal.value[2]) +
        Wide(wheel->groundNormal.value[1]) * axes.up.value[1];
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
    }

    if (stored > ForceEpsilon() &&
        upness > ForceMinimumUpness(storage)) {
        // 0x006ACA53..0x006ACB0E: damper velocity, bent by _CIpow
        // above the valve speed.
        ++onGround;
        const float inverse = Narrow(Wide(1.0f) / dT);
        const Real rise =
            (Wide(stored) - wheel->compression.value) * inverse;
        const float riseRounded = Narrow(rise);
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

        // 0x006ACB0E..0x006ACB9E: spring, damper, sway.
        const float springForce = Narrow(
            ((Wide(stored) * std::bit_cast<float>(progression[axle]) +
              1.0f) *
             spring[axle]) *
            stored);
        Real damper =
            velocity * ((velocity > 0.0L) ? bump[axle] : rebound[axle]);
        const Real blowout =
            (Wide(mass) * storage.attributes->blowout) *
            ForceGravity();
        if (damper > blowout) {
            damper = 0.0L;
        }
        const Real total = (damper + sway[i]) + springForce;
        const float push = (total > 0.0L) ? Narrow(total) : 0.0f;

        // 0x006ACBA0..0x006ACBED: the tyre update answers the grip.
        const unsigned time = state.step.bits;
        const unsigned longitudinal = state.dampingAxisX.bits[2];
        const float sideways =
            Narrow((Wide(lateral[2]) * wheel->velocity.value[2] +
                    Wide(lateral[1]) * wheel->velocity.value[1]) +
                   Wide(lateral[0]) * wheel->velocity.value[0]);
#if defined(__i386__)
        const float grip = Narrow(
            ::nfs::CodeAt<SimpleLoadedFn>(0x0069f020u)(
                wheel, sideways, longitudinal, longitudinal, push, time, scale));
#else
        const float grip=math::UpdateSimpleTyre(wheel,storage.runtime->SimpleTyre(i),sideways,std::bit_cast<float>(longitudinal),std::bit_cast<float>(longitudinal),push,std::bit_cast<float>(time),std::bit_cast<float>(scale));
#endif

        // 0x006ACBF1..0x006ACC6C: lateral force clamped by the stop.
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

        // 0x006ACC6E..0x006ACCDC: drive = unit(lateral x ground).
        float drive[3];
        drive[0] = Narrow(Wide(lateral[1]) * wheel->groundNormal.value[2] -
                          Wide(lateral[2]) * wheel->groundNormal.value[1]);
        drive[1] = Narrow(Wide(lateral[2]) * wheel->groundNormal.value[0] -
                          Wide(lateral[0]) * wheel->groundNormal.value[2]);
        drive[2] = Narrow(Wide(lateral[0]) * wheel->groundNormal.value[1] -
                          Wide(lateral[1]) * wheel->groundNormal.value[0]);
        ::nfs::Named<::nfs::math::NormaliseIntoGatedFn>(&::nfs::math::NormaliseIntoGated)(drive, drive);

        // 0x006ACCE1..0x006ACD7D: force = side + drive * pull + vertical.
        const float pull = wheel->pull.value;
        const Real driveX = Wide(drive[0]) * pull;
        const float driveY = Narrow(Wide(drive[1]) * pull);
        const float driveZ = Narrow(Wide(drive[2]) * pull);
        const float verticalX = Narrow(Wide(push) * axes.up.value[0]);
        const float verticalY = Narrow(Wide(push) * axes.up.value[1]);
        const float verticalZ = Narrow(Wide(push) * axes.up.value[2]);
        const Real sumX = driveX + side[0];
        const Real sumY = Wide(driveY) + side[1];
        const float sumZ = Narrow(Wide(driveZ) + side[2]);
        wheel->force.value[0] = Narrow(sumX + verticalX);
        wheel->force.value[1] = Narrow(sumY + verticalY);
        wheel->force.value[2] = Narrow(Wide(sumZ) + verticalZ);
        resolved = true;
    } else {
        // 0x006ACD84..0x006ACDAD: the free wheel.
        wheel->force.bits[0] = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        wheel->force.bits[1] = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        wheel->force.bits[2] = ::nfs::math::vectorConstants.ZeroVectorBits(2);
#if defined(__i386__)
        ::nfs::CodeAt<FreeWheelFn>(0x00690050u)(wheel,std::bit_cast<unsigned>(dT));
#else
        StepFreeWheel(wheel,dT,storage.runtime->ResponseRate());
#endif
    }

    // 0x006ACDB2..0x006ACDFC: air time and the compression kept.
    if (stored == 0.0f) {
        wheel->airTime.value = Narrow(Wide(dT) + wheel->airTime.value);
    } else {
        wheel->airTime.bits = 0u;
    }
    wheel->compression.value = (stored > 0.0f) ? stored : 0.0f;
    });
}

void SimpleWheelSuspension::ResolveForces(ProgressiveWheelPassContext& context) {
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
        // 0x006ACE2D..0x006AD001: positions, summed force and torque.
        float torqueSum[3];
        float forceSum[3];
        for (unsigned k = 0; k < 3; ++k) {
            const unsigned zero = ::nfs::math::vectorConstants.ZeroVectorBits(k);
            torqueSum[k] = std::bit_cast<float>(zero);
            forceSum[k] = std::bit_cast<float>(zero);
        }
        for (unsigned i = 0; i < 4; ++i) {
            Wheel* const wheel = storage.wheels[i];
            const float armX = wheel->anchor.value[0];
            const float armZ = wheel->anchor.value[2];
            const float armY = Narrow(
                (Wide(wheel->anchor.value[1]) + wheel->compression.value) -
                ride[i >> 1]);
            const float worldX = Narrow(
                ((Wide(armY) * axes.up.value[0] + Wide(armX) * axes.right.value[0]) + Wide(armZ) * axes.forward.value[0]) +
                axes.position.value[0]);
            const float worldY = Narrow(
                ((Wide(armY) * axes.up.value[1] + Wide(armX) * axes.right.value[1]) + Wide(armZ) * axes.forward.value[1]) +
                axes.position.value[1]);
            const float worldZ = Narrow(
                ((Wide(armZ) * axes.forward.value[2] + Wide(armX) * axes.right.value[2]) + Wide(armY) * axes.up.value[2]) +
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
        }

        // 0x006AD007..0x006AD068: the torque along the up row rescaled.
        const Real along = (Wide(torqueSum[2]) * axes.up.value[2] +
                                   Wide(torqueSum[1]) * axes.up.value[1]) +
                                  Wide(torqueSum[0]) * axes.up.value[0];
        const Real extra =
            along * storage.landing->torqueScale - along;
        torqueSum[0] = Narrow(extra * axes.up.value[0] + torqueSum[0]);
        torqueSum[1] = Narrow(extra * axes.up.value[1] + torqueSum[1]);
        torqueSum[2] = Narrow(extra * axes.up.value[2] + torqueSum[2]);
        ForceResolve(storage,forceSum,torqueSum);
    }

    // 0x006AD074..0x006AD0D2: lift the wheels and the body by the overshoot.
    if (maxDelta > 0.0f) {
        for (unsigned i = 0; i < 4; ++i) {
            Wheel* const wheel = storage.wheels[i];
            wheel->worldPosition.value[1] =
                Narrow(Wide(maxDelta) + wheel->worldPosition.value[1]);
        }
        ForceLift(storage,maxDelta);
    }

    // 0x006AD0D5..0x006AD17F: first landing turns the spin into the world.
    if (onGround != 0 && storage.loadedWheels == 0) {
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

void NFS_THISCALL SimpleWheelSuspension::SolveWheelForcesEntry(void* self, void* state) {
    static_cast<SimpleWheelSuspension*>(self)->SolveWheelForces(*static_cast<ChassisState*>(state));
}
} // namespace nfs::car
#if defined(__i386__)
NFS_BIND_CODE(0x006ac480, nfs::car::SimpleWheelSuspension::SolveWheelForcesEntry);
NFS_DIAGNOSTIC_CODE(0x006ac480, nfs::car::SimpleWheelSuspension::SolveWheelForcesEntry);

#endif
