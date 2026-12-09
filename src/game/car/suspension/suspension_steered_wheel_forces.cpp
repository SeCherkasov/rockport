#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#endif
#include "game/car/suspension/suspension_wheel_forces_internal.h"
#include "game/math/legacy/tyre_forces.h"
#include "game/math/vectors/vector_constants.h"

namespace nfs::car {
using namespace wheel_forces;
void SteeredWheelSuspension::SolveWheelForces(ChassisState& state) {
    WheelForcePassContext context{state};
    PrepareForces(context);
    for (unsigned i=0; i<4; ++i) SolveContact(context,i);
    ResolveForces(context);
}

void SteeredWheelSuspension::PrepareForces(WheelForcePassContext& context) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& storage = *this;
    auto& state = context.state;
    auto& axes = Axes(state);
    auto& cog = context.cog;
    auto& progression = context.progression;
    auto& shock = context.shock;
    auto& spring = context.spring;
    auto& travel = context.travel;
    auto& ride = context.ride;
    auto& sway = context.sway;
    auto& direction = context.direction;

    context.initialStep = state.step.value;

    // 0x006AB2C9..0x006AB300: the two steering directions.
    float steerA[3] = {0.0f, 0.0f, 0.0f};
    float steerB[3] = {0.0f, 0.0f, 0.0f};
    BuildSteeringDirectionEntry(this, &state, steerA, steerB);

    // 0x006AB305..0x006AB35F: brakes on all four, hand brake on the rear.
    storage.wheels[0]->brake.bits = state.brake.bits;
    storage.wheels[1]->brake.bits = state.brake.bits;
    storage.wheels[2]->brake.bits = state.brake.bits;
    storage.wheels[2]->handBrake.bits = state.stopInput.bits;
    storage.wheels[3]->brake.bits = state.brake.bits;
    storage.wheels[3]->handBrake.bits = state.stopInput.bits;
    context.mass = state.bodyAmount.value;

    // 0x006AB372..0x006AB3FA: the centre of gravity rotated into the world.
    const float cogX = state.driveVector.value[0];
    const float cogY = state.driveVector.value[1];
    const float cogZ = state.driveVector.value[2];
    cog[0] =
        Narrow((Wide(cogZ) * axes.forward.value[0] + Wide(cogX) * axes.right.value[0]) + Wide(cogY) * axes.up.value[0]);
    cog[1] =
        Narrow((Wide(cogX) * axes.right.value[1] + Wide(cogY) * axes.up.value[1]) + Wide(cogZ) * axes.forward.value[1]);
    cog[2] =
        Narrow((Wide(cogZ) * axes.forward.value[2] + Wide(cogY) * axes.up.value[2]) + Wide(cogX) * axes.right.value[2]);

    // 0x006AB3E1..0x006AB51C: the axle pairs; the sway pair stays wide.
    AxleAttributes* const info = storage.attributes;
    const float lbin = ForcePounds();
    const float inch = ForceInches();
    progression[0] = info->progression[0].bits;
    progression[1] = info->progression[1].bits;
    shock[0] = Narrow(Wide(info->shock[0]) * lbin);
    spring[0] = Narrow(Wide(info->spring[0]) * lbin);
    const Real sway0 = Wide(info->sway[0]) * lbin;
    travel[0] = Narrow(Wide(info->travel[0]) * inch);
    ride[0] = Narrow(Wide(info->ride[0]) * inch);
    shock[1] = Narrow(Wide(info->shock[1]) * lbin);
    spring[1] = Narrow(Wide(info->spring[1]) * lbin);
    const Real sway1 = Wide(info->sway[1]) * lbin;
    travel[1] = Narrow(Wide(info->travel[1]) * inch);
    ride[1] = Narrow(Wide(info->ride[1]) * inch);

    StoreFrontSway(((Wide(storage.wheels[0]->compression.value) -
                      storage.wheels[1]->compression.value)  * sway0), sway[0], sway[1]);
    sway[2] = Narrow((Wide(storage.wheels[2]->compression.value) -
                      storage.wheels[3]->compression.value) *
                     sway1);
    sway[3] = -sway[2];

    // 0x006AB4D6..0x006AB61E: each wheel's own direction.
    for (unsigned k = 0; k < 3; ++k) {
        direction[0][k] = steerB[k];
        direction[1][k] = steerA[k];
        direction[2][k] = axes.forward.value[k];
        direction[3][k] = axes.forward.value[k];
    }

    });
}

void SteeredWheelSuspension::SolveContact(WheelForcePassContext& context, unsigned i) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& storage = *this;
    auto& state = context.state;
    auto& axes = Axes(state);
    auto& dT = context.initialStep;
    auto& mass = context.mass;
    auto& cog = context.cog;
    auto& progression = context.progression;
    auto& shock = context.shock;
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

    // 0x006AB640..0x006AB682: place the wheel.
    const float height =
        Narrow(Wide(state.bodyVector.value[1]) + state.bodyVector.value[1]);
    ForcePlace(ForceRuntime(storage),i,wheel,state,cog,height);

    // 0x006AB687..0x006AB773: lateral = unit(direction x ground) with
    // every product rounded.
    const float groundX = wheel->groundNormal.value[0];
    const float groundY = wheel->groundNormal.value[1];
    const float groundZ = wheel->groundNormal.value[2];
    const float normalX = direction[i][0];
    const float normalY = direction[i][1];
    const float normalZ = direction[i][2];
    const float zy = Narrow(Wide(normalZ) * groundY);
    const float yz = Narrow(Wide(normalY) * groundZ);
    const float zx = Narrow(Wide(groundZ) * normalX);
    const float xz = Narrow(Wide(normalZ) * groundX);
    const float yx = Narrow(Wide(normalY) * groundX);
    const float xy = Narrow(Wide(groundY) * normalX);
    float lateral[3];
    lateral[0] = Narrow(Wide(zy) - yz);
    lateral[1] = Narrow(Wide(zx) - xz);
    lateral[2] = Narrow(Wide(yx) - xy);
    ::nfs::Named<::nfs::math::NormaliseIntoGatedFn>(&::nfs::math::NormaliseIntoGated)(lateral, lateral);

    // 0x006AB778..0x006AB86E: upness, compression, overshoot.
    const float penetration = wheel->penetration.value;
    const Real dot = (Wide(groundY) * axes.up.value[1] +
                             Wide(groundX) * axes.up.value[0]) +
                            Wide(groundZ) * axes.up.value[2];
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

    if (stored > 0.0f && upness > ForceMinimumUpness(storage)) {
        // 0x006AB896..0x006AB935: spring, damper, sway.
        ++onGround;
        const Real springForce =
            ((Wide(stored) * std::bit_cast<float>(progression[axle]) +
              1.0f) *
             spring[axle]) *
            stored;
        const float inverse = Narrow(Wide(1.0f) / dT);
        Real damper =
            ((Wide(stored) - wheel->compression.value) * inverse) *
            shock[axle];
        const Real blowout =
            (Wide(mass) * storage.attributes->blowout) *
            ForceGravity();
        if (damper > blowout) {
            damper = 0.0L;
        }
        const Real total = (damper + sway[i]) + springForce;
        const float push = (total > 0.0L) ? Narrow(total) : 0.0f;

        // 0x006AB937..0x006AB966: vertical force.
        float vertical[3];
        vertical[0] = Narrow(Wide(push) * axes.up.value[0]);
        vertical[1] = Narrow(Wide(axes.up.value[1]) * push);
        vertical[2] = Narrow(Wide(axes.up.value[2]) * push);

        // 0x006AB96D..0x006ABA81: the load factor from the ground
        // normal against (direction x ground) x direction.
        const float crossX = Narrow(Wide(yz) - zy);
        const float crossY = Narrow(Wide(xz) - zx);
        const float crossZ = Narrow(Wide(xy) - yx);
        const float backX =
            Narrow(Wide(crossY) * normalZ - Wide(crossZ) * normalY);
        const float backY =
            Narrow(Wide(crossZ) * normalX - Wide(normalZ) * crossX);
        const float backZ =
            Narrow(Wide(normalY) * crossX - Wide(crossY) * normalX);
        const Real factor =
            ((Wide(backY) * groundY + Wide(backX) * groundX) +
             Wide(backZ) * groundZ) *
                ForceFour() -
            ForceThree();
        const float scale = (factor > ForceMinimumScale())
                                ? Narrow(factor)
                                : std::bit_cast<float>(0x3e99999au);

        // 0x006ABA81..0x006ABAB2: the speed root, answer dropped.
        const float velocityX = wheel->velocity.value[0];
        const float velocityY = wheel->velocity.value[1];
        const float velocityZ = wheel->velocity.value[2];
        const float squared =
            Narrow((Wide(velocityX) * velocityX +
                    Wide(velocityZ) * velocityZ) +
                   Wide(velocityY) * velocityY);
        ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared);

        // 0x006ABAB4..0x006ABB25: the tyre update.

        const float sideways =
            Narrow((Wide(lateral[0]) * wheel->velocity.value[0] +
                    Wide(lateral[1]) * wheel->velocity.value[1]) +
                   Wide(lateral[2]) * wheel->velocity.value[2]);
        const float load = Narrow(Wide(push) * scale);
        const float ahead =
            Narrow((Wide(normalX) * wheel->velocity.value[0] +
                    Wide(normalY) * wheel->velocity.value[1]) +
                   Wide(normalZ) * wheel->velocity.value[2]);
#if defined(__i386__)
        ::nfs::CodeAt<SteeredLoadedFn>(0x0068f7b0u)(wheel,sideways,ahead,load,state.step.bits);
#else
        math::RefreshMotionState(wheel,runtime->Tyre(i),sideways,ahead,load);
#endif

        // 0x006ABB2A..0x006ABBEB: lateral force clamped by the stop.
        Real stop = (Wide(inverse) * sideways) *
                           (Wide(mass) * ForceQuarter());
        if (stop < 0.0L) {
            stop = -stop;
        }
        const float negative = Narrow(-stop);
        const float grip = wheel->grip.value;
        Real traction = (grip < stop) ? Wide(grip) : stop;
        traction = (negative > traction) ? Wide(negative) : traction;
        float side[3];
        side[0] = Narrow(Wide(lateral[0]) * traction);
        side[1] = Narrow(Wide(lateral[1]) * traction);
        side[2] = Narrow(Wide(lateral[2]) * traction);

        // 0x006ABBF2..0x006ABC66: drive = unit(lateral x ground).
        float drive[3];
        drive[0] =
            Narrow(Wide(lateral[1]) * groundZ - Wide(lateral[2]) * groundY);
        drive[1] =
            Narrow(Wide(lateral[2]) * groundX - Wide(groundZ) * lateral[0]);
        drive[2] =
            Narrow(Wide(groundY) * lateral[0] - Wide(lateral[1]) * groundX);
        ::nfs::Named<::nfs::math::NormaliseIntoGatedFn>(&::nfs::math::NormaliseIntoGated)(drive, drive);

        // 0x006ABC6B..0x006ABD01: force = side + drive * pull + vertical.
        const float pull = wheel->pull.value;
        const Real driveX = Wide(drive[0]) * pull;
        const float driveY = Narrow(Wide(drive[1]) * pull);
        const float driveZ = Narrow(Wide(drive[2]) * pull);
        const Real sumX = driveX + side[0];
        const Real sumY = Wide(side[1]) + driveY;
        const float sumZ = Narrow(Wide(side[2]) + driveZ);
        wheel->force.value[0] = Narrow(sumX + vertical[0]);
        wheel->force.value[1] = Narrow(sumY + vertical[1]);
        wheel->force.value[2] = Narrow(Wide(sumZ) + vertical[2]);
        resolved = 1;
    } else {
        // 0x006ABD0A..0x006ABD74: the free wheel.
        const float brake = wheel->handBrake.value;
        wheel->force.bits[0] = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        wheel->force.bits[1] = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        wheel->force.bits[2] = ::nfs::math::vectorConstants.ZeroVectorBits(2);
        wheel->freeLateral.bits = 0u;
        wheel->load.bits = 0u;
        wheel->steeredContactByte = 0;
        wheel->freeState.bits = 0u;
        if (brake > 0.0f || wheel->brake.value > 0.0f) {
            wheel->spin.bits = 0u;
        }
        wheel->grip.bits = 0u;
        wheel->pull.bits = 0u;
    }

    // 0x006ABD7A..0x006ABDC0: air time and the compression kept.
    if (stored == 0.0f) {
        wheel->airTime.value = Narrow(Wide(dT) + wheel->airTime.value);
    } else {
        wheel->airTime.bits = 0u;
    }
    wheel->compression.value = (stored > 0.0f) ? stored : 0.0f;

    });
}

void SteeredWheelSuspension::ResolveForces(WheelForcePassContext& context) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& storage = *this;
    auto& state = context.state;
    auto& axes = Axes(state);
    auto& ride = context.ride;
    auto& onGround = context.onGround;
    auto& maxDelta = context.maxDelta;
    auto& resolved = context.resolved;


    if (resolved != 0) {
        // 0x006ABDF9..0x006ABE77: the centre of gravity in the world.
        const float gX = state.driveVector.value[0];
        const float gY = state.driveVector.value[1];
        const float gZ = state.driveVector.value[2];
        const float centreX = Narrow(
            ((Wide(gY) * axes.up.value[0] + Wide(gZ) * axes.forward.value[0]) + Wide(gX) * axes.right.value[0]) + axes.position.value[0]);
        const float centreY = Narrow(
            ((Wide(gY) * axes.up.value[1] + Wide(gZ) * axes.forward.value[1]) + Wide(gX) * axes.right.value[1]) + axes.position.value[1]);
        const float centreZ = Narrow(
            ((Wide(gZ) * axes.forward.value[2] + Wide(gY) * axes.up.value[2]) + Wide(gX) * axes.right.value[2]) + axes.position.value[2]);

        // 0x006ABE7E..0x006AC00B: each wheel's position, force and torque;
        // the torque arm's height is scaled by 0x008933D4.
        unsigned count = ForceWheelCount(storage);
        for (unsigned i = 0; count != 0 && i < count;) {
            Wheel* const wheel = storage.wheels[i];
            const float armX = wheel->anchor.value[0];
            const float armZ = wheel->anchor.value[2];
            const float armY = Narrow(
                (Wide(wheel->anchor.value[1]) + wheel->compression.value) -
                ride[i >> 1]);
            const float worldX = Narrow(
                ((Wide(armY) * axes.up.value[0] + Wide(armZ) * axes.forward.value[0]) + Wide(armX) * axes.right.value[0]) +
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

            const float* const force = static_cast<const float*>(Address(&wheel->force));
            const Real armToX = Wide(worldX) - centreX;
            const Real armToY =
                (Wide(worldY) - centreY) * ForceHalf();
            const float armToYRounded = Narrow(armToY);
            const Real armToZ = Wide(worldZ) - centreZ;
            float torque[3];
            torque[0] = Narrow(armToY * force[2] - armToZ * force[1]);
            torque[1] = Narrow(armToZ * force[0] - armToX * force[2]);
            torque[2] =
                Narrow(armToX * force[1] - Wide(armToYRounded) * force[0]);
            ForceResolve(storage,force,torque);
            ++i;
            count = ForceWheelCount(storage);
        }
    }

    // 0x006AC011..0x006AC068: lift the wheels and the body by the overshoot.
    if (maxDelta > 0.0f) {
        unsigned count = ForceWheelCount(storage);
        for (unsigned i = 0; count != 0 && i < count;) {
            Wheel* const wheel = storage.wheels[i];
            wheel->worldPosition.value[1] =
                Narrow(Wide(maxDelta) + wheel->worldPosition.value[1]);
            ++i;
            count = ForceWheelCount(storage);
        }
        ForceLift(storage,maxDelta);
    }
    storage.loadedWheels = onGround;

    });
}

void NFS_THISCALL SteeredWheelSuspension::SolveWheelForcesEntry(void* self, void* state) {
    static_cast<SteeredWheelSuspension*>(self)->SolveWheelForces(*static_cast<ChassisState*>(state));
}
} // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x006ab2b0, nfs::car::SteeredWheelSuspension::SolveWheelForcesEntry);
NFS_DIAGNOSTIC_CODE(0x006ab2b0, nfs::car::SteeredWheelSuspension::SolveWheelForcesEntry);

#endif
