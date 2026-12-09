#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#endif
#include "game/car/suspension/suspension_wheel_forces_internal.h"
#include "game/car/suspension/wheel_contact_environment.h"
#include "game/math/legacy/tyre_forces.h"
#include "game/math/vectors/vector_constants.h"

namespace nfs::car {
using namespace wheel_forces;
void DirectWheelSuspension::SolveWheelForces(ChassisState& state) {
    WheelForcePassContext context{state};
    PrepareForces(context);
    for (unsigned i=0; i<4; ++i) SolveContact(context,i);
    ResolveForces(context);
}

void DirectWheelSuspension::PrepareForces(WheelForcePassContext& context) {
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

    context.initialStep = state.step.value;

    // 0x006AD508..0x006AD58D: brake and hand-brake words into the wheels.
    for (unsigned i = 0; i < 4; ++i) {
        storage.wheels[i]->brake.bits = state.brake.bits;
        storage.wheels[i]->handBrake.bits = state.stopInput.bits;
    }

    context.mass = state.bodyAmount.value;

    // 0x006AD597..0x006AD611: the centre of gravity rotated into the world.
    const float cogX = state.driveVector.value[0];
    const float cogY = state.driveVector.value[1];
    const float cogZ = state.driveVector.value[2];
    cog[0] =
        Narrow((Wide(cogZ) * axes.forward.value[0] + Wide(cogX) * axes.right.value[0]) + Wide(cogY) * axes.up.value[0]);
    cog[1] =
        Narrow((Wide(cogX) * axes.right.value[1] + Wide(cogY) * axes.up.value[1]) + Wide(cogZ) * axes.forward.value[1]);
    cog[2] =
        Narrow((Wide(cogY) * axes.up.value[2] + Wide(cogZ) * axes.forward.value[2]) + Wide(cogX) * axes.right.value[2]);

    // 0x006AD618..0x006AD718: the axle pairs; the sway pair stays wide.
    AxleAttributes* const info = storage.attributes;
#if defined(__i386__)
    const float lbin = NFS_OBJ(sharedFloat175p1268);
    const float inch = NFS_OBJ(rdata_008A9388);
#else
    const float lbin = 175.1268f;
    const float inch = 0.0254f;
#endif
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

    });
}

void DirectWheelSuspension::SolveContact(WheelForcePassContext& context, unsigned i) {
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
    auto& onGround = context.onGround;
    auto& maxDelta = context.maxDelta;
    auto& resolved = context.resolved;

    Wheel* const wheel = storage.wheels[i];
    const unsigned axle = i >> 1;

    // 0x006AD720..0x006AD762: place the wheel.
    const float height =
        Narrow(Wide(state.bodyVector.value[1]) + state.bodyVector.value[1]);
#if defined(__i386__)
    ::nfs::Named<PlaceFn>(&SuspensionWheel::PlaceContactEntry)(
        wheel, Address(&state.residualMotion), Address(&state.worldAxisX), &state, cog, state.step.bits,
        wheel->placementInput.bits, 1, state.bodyWord, height);
#else
    WheelPlacementArguments placement{};
    placement.spin=Address(&state.residualMotion);
    placement.linearVelocity=Address(&state.worldAxisX);
    placement.matrixOrSink.pointer=&state;
    placement.centreOrSpeedSquared.pointer=cog;
    placement.scaleOrHalfTravel.bits=state.step.bits;
    placement.extra.bits=wheel->placementInput.bits;
    placement.snap.bits=1;
    placement.bodyWorld=state.bodyWorld;
    placement.travel.value=height;
    reinterpret_cast<SuspensionWheel*>(wheel)->PlaceContact(placement,runtime->Contact(i));
#endif

    // 0x006AD767..0x006AD805: lateral = unit(ground x forward).
    const float groundX = wheel->groundNormal.value[0];
    const float groundY = wheel->groundNormal.value[1];
    const float groundZ = wheel->groundNormal.value[2];
    const float forwardX = axes.forward.value[0];
    const float forwardY = axes.forward.value[1];
    const float forwardZ = axes.forward.value[2];
    float lateral[3];
    lateral[0] =
        Narrow(Wide(forwardZ) * groundY - Wide(forwardY) * groundZ);
    lateral[1] =
        Narrow(Wide(groundZ) * forwardX - Wide(forwardZ) * groundX);
    lateral[2] =
        Narrow(Wide(forwardY) * groundX - Wide(groundY) * forwardX);
    ::nfs::Named<::nfs::math::NormaliseIntoGatedFn>(&::nfs::math::NormaliseIntoGated)(lateral, lateral);

    // 0x006AD80A..0x006AD8FB: upness clamped to [0, 1], the new
    // compression, the overshoot against the travel.
    const float penetration = wheel->penetration.value;
    const Real dot = (Wide(groundY) * axes.up.value[1] +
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
    }

#if defined(__i386__)
    const auto MinimumUpness=[]{return NFS_OBJ(data_008F8760, .field_00);};
#else
    const auto MinimumUpness=[&]{return runtime->MinimumUpness();};
#endif
    if (stored > 0.0f && upness > MinimumUpness()) {
        // 0x006AD928..0x006AD9BE: spring, damper, sway.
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
#if defined(__i386__)
            NFS_OBJ(sharedStandardGravity);
#else
            9.81f;
#endif
        if (damper > blowout) {
            damper = 0.0L;
        }
        const Real total = (damper + sway[i]) + springForce;
        const float push = (total > 0.0L) ? Narrow(total) : 0.0f;

        // 0x006AD9C0..0x006ADA17: vertical force and the load factor.
        float vertical[3];
        vertical[0] = Narrow(Wide(push) * axes.up.value[0]);
        vertical[1] = Narrow(Wide(axes.up.value[1]) * push);
        vertical[2] = Narrow(Wide(axes.up.value[2]) * push);
#if defined(__i386__)
        const Real factor=Wide(upness)*NFS_OBJ(earlySharedFloatFour,.four)-NFS_OBJ(rdata_008AAC70);
        const float minimumScale=NFS_OBJ(sharedFloat0p3);
#else
        const Real factor=Wide(upness)*4.0f-3.0f;
        const float minimumScale=0.3f;
#endif
        const float scale = (factor > minimumScale)
                                ? Narrow(factor)
                                : std::bit_cast<float>(0x3e99999au);

        // 0x006ADA22..0x006ADA53: the speed root, answer dropped.
        const float velocityX = wheel->velocity.value[0];
        const float velocityY = wheel->velocity.value[1];
        const float velocityZ = wheel->velocity.value[2];
        const float squared =
            Narrow((Wide(velocityZ) * velocityZ +
                    Wide(velocityY) * velocityY) +
                   Wide(velocityX) * velocityX);
        ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared);

        // 0x006ADA55..0x006ADAC3: the tyre update.

        const float sideways =
            Narrow((Wide(lateral[1]) * wheel->velocity.value[1] +
                    Wide(lateral[0]) * wheel->velocity.value[0]) +
                   Wide(lateral[2]) * wheel->velocity.value[2]);
        const float load = Narrow(Wide(scale) * push);
        const float ahead =
            Narrow((Wide(forwardY) * wheel->velocity.value[1] +
                    Wide(forwardZ) * wheel->velocity.value[2]) +
                   Wide(forwardX) * wheel->velocity.value[0]);
#if defined(__i386__)
        ::nfs::CodeAt<DirectLoadedFn>(0x006906b0u)(
            wheel, sideways, ahead, load, state.step.bits);
#else
        math::UpdateTyreForces(wheel,runtime->Tyre(i),sideways,ahead,load);
#endif

        // 0x006ADAC8..0x006ADB80: lateral force clamped by the stop.
        Real stop = (Wide(inverse) * sideways) *
                           (Wide(mass) *
#if defined(__i386__)
                            NFS_OBJ(sharedFloatQuarter));
#else
                            0.25f);
#endif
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

        // 0x006ADB84..0x006ADBF8: drive = unit(lateral x ground).
        float drive[3];
        drive[0] =
            Narrow(Wide(lateral[1]) * groundZ - Wide(lateral[2]) * groundY);
        drive[1] =
            Narrow(Wide(lateral[2]) * groundX - Wide(groundZ) * lateral[0]);
        drive[2] =
            Narrow(Wide(groundY) * lateral[0] - Wide(lateral[1]) * groundX);
        ::nfs::Named<::nfs::math::NormaliseIntoGatedFn>(&::nfs::math::NormaliseIntoGated)(drive, drive);

        // 0x006ADBFD..0x006ADC87: force = side + drive * pull + vertical.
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
        // 0x006ADC90..0x006ADCF4: the free wheel.
        const float brake = wheel->handBrake.value;
        wheel->force.bits[0] = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        wheel->force.bits[1] = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        wheel->force.bits[2] = ::nfs::math::vectorConstants.ZeroVectorBits(2);
        wheel->freeLateral.bits = 0u;
        wheel->load.bits = 0u;
        wheel->contactByte = 0;
        if (brake > 0.0f || wheel->brake.value > 0.0f) {
            wheel->spin.bits = 0u;
        }
        wheel->grip.bits = 0u;
        wheel->pull.bits = 0u;
    }

    // 0x006ADCFA..0x006ADD40: air time and the compression kept.
    if (stored == 0.0f) {
        wheel->airTime.value = Narrow(Wide(dT) + wheel->airTime.value);
    } else {
        wheel->airTime.bits = 0u;
    }
    wheel->compression.value = (stored > 0.0f) ? stored : 0.0f;

    });
}

void DirectWheelSuspension::ResolveForces(WheelForcePassContext& context) {
    math::WithPrecision([&]<class Real>() {
    const auto Wide=[](float value)->Real{return value;};
    auto& storage = *this;
    auto& state = context.state;
    auto& axes = Axes(state);
    auto& ride = context.ride;
    auto& onGround = context.onGround;
    auto& maxDelta = context.maxDelta;
    auto& resolved = context.resolved;

#if defined(__i386__)
    void* const list = Address(&storage.wheelListTable);
    const auto Count=[&]{return TableOf<ListTable>(list).count(list);};
#else
    const auto Count=[&]{return runtime->WheelCount();};
#endif
    if (resolved != 0) {
        // 0x006ADD68..0x006ADDE0: the centre of gravity in the world.
        const float gX = state.driveVector.value[0];
        const float gY = state.driveVector.value[1];
        const float gZ = state.driveVector.value[2];
        const float centreX = Narrow(
            ((Wide(gX) * axes.right.value[0] + Wide(gY) * axes.up.value[0]) + Wide(gZ) * axes.forward.value[0]) + axes.position.value[0]);
        const float centreY = Narrow(
            ((Wide(gZ) * axes.forward.value[1] + Wide(gY) * axes.up.value[1]) + Wide(gX) * axes.right.value[1]) + axes.position.value[1]);
        const float centreZ = Narrow(
            ((Wide(gY) * axes.up.value[2] + Wide(gX) * axes.right.value[2]) + Wide(gZ) * axes.forward.value[2]) + axes.position.value[2]);

        // 0x006ADDE4..0x006ADF53: each wheel's position, force and torque.
        // The count is asked before the loop and again after each wheel.
        unsigned count = Count();
        for (unsigned i = 0; count != 0 && i < count;) {
            Wheel* const wheel = storage.wheels[i];
            const float armX = wheel->anchor.value[0];
            const float armZ = wheel->anchor.value[2];
            const float armY = Narrow(
                (Wide(wheel->anchor.value[1]) + wheel->compression.value) -
                ride[i >> 1]);
            const float worldX = Narrow(
                ((Wide(armX) * axes.right.value[0] + Wide(armY) * axes.up.value[0]) + Wide(armZ) * axes.forward.value[0]) +
                axes.position.value[0]);
            const float worldY = Narrow(
                ((Wide(armZ) * axes.forward.value[1] + Wide(armY) * axes.up.value[1]) + Wide(armX) * axes.right.value[1]) +
                axes.position.value[1]);
            wheel->worldPosition.value[0] = worldX;
            wheel->worldPosition.value[1] = worldY;
            const float worldZ = Narrow(
                ((Wide(armY) * axes.up.value[2] + Wide(armX) * axes.right.value[2]) + Wide(armZ) * axes.forward.value[2]) +
                axes.position.value[2]);
            wheel->worldPosition.value[2] = worldZ;

            const float* const force = static_cast<const float*>(Address(&wheel->force));
            const Real armToX = Wide(worldX) - centreX;
            const Real armToY = Wide(worldY) - centreY;
            const Real armToZ = Wide(worldZ) - centreZ;
            float torque[3];
            torque[0] = Narrow(armToY * force[2] - armToZ * force[1]);
            torque[1] = Narrow(armToZ * force[0] - armToX * force[2]);
            torque[2] = Narrow(armToX * force[1] - armToY * force[0]);
#if defined(__i386__)
            void* const body = storage.body;
            TableOf<BodyTable>(body).resolve(body, force, torque);
#else
            runtime->Resolve(force,torque);
#endif
            ++i;
            count = Count();
        }
    }

    // 0x006ADF59..0x006ADFA9: lift the wheels and the body by the overshoot.
    if (maxDelta > 0.0f) {
        unsigned count = Count();
        for (unsigned i = 0; count != 0 && i < count;) {
            Wheel* const wheel = storage.wheels[i];
            wheel->worldPosition.value[1] =
                Narrow(Wide(maxDelta) + wheel->worldPosition.value[1]);
            ++i;
            count = Count();
        }
#if defined(__i386__)
        void* const body = storage.body;
        TableOf<BodyTable>(body).lift(body,std::bit_cast<unsigned>(maxDelta));
#else
        runtime->Lift(maxDelta);
#endif
    }
    storage.loadedWheels = onGround;

    });
}

void NFS_THISCALL DirectWheelSuspension::SolveWheelForcesEntry(void* self, void* state) {
    static_cast<DirectWheelSuspension*>(self)->SolveWheelForces(*static_cast<ChassisState*>(state));
}
} // namespace nfs::car

#if defined(__i386__)
NFS_BIND_CODE(0x006ad4f0, nfs::car::DirectWheelSuspension::SolveWheelForcesEntry);
NFS_DIAGNOSTIC_CODE(0x006ad4f0, nfs::car::DirectWheelSuspension::SolveWheelForcesEntry);

#endif
