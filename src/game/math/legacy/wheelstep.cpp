#include "game/math/legacy/loaded_tyre.h"
#include "game/math/legacy/racer_tyre_response.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/tableangle.h"
#include <bit>
#if defined(__i386__)
#include "core/hook.h"
#include "game/math/response_tuning_storage.h"
#include "game/math/original_data/objects.h"
#include "game/math/sampling/tire_lateral_force_tuning.h"
#endif

namespace nfs::math {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
float ReadFloat(const unsigned char* pointer) {
    return *reinterpret_cast<const float*>(pointer);
}

// 0x0069DA90. The load and gate arguments are reused as rounded
// scratch cells while the wheel accumulates force and angular velocity.
template<class Real>
float LoadedRacerStep(void* self, const RacerTyreContext& context, float lateral,
                      float rolling, float gate, float load, float step) {
    const int index = *context.index;
    const auto* driveRows = static_cast<const unsigned char*>(context.driveRows);
    // Held on the register stack from 0x0069DAA5 all the way to 0x0069DB57.
    const Real driveTorque =
        static_cast<Real>(ReadFloat(driveRows + 0x08u + index * 4u)) *
        std::bit_cast<float>(0x3fad8adbu) * *context.driveScale;

    const auto* tyreRows = static_cast<const unsigned char*>(context.tyreRows);

    // `fstp DWORD PTR [esp+0x18]` at 0x0069DACD: the brake torque goes to a
    // slot and is read back from it at 0x0069DB5D.
    volatile float brakeSlot = static_cast<float>(
        static_cast<Real>(ReadFloat(driveRows + 0x10u)) * std::bit_cast<float>(0x3fad8adbu) *
        *context.brakeScale);
    const float brakeTorque = brakeSlot;

    const float slidingLimit = ReadFloat(tyreRows + 0x20u + index * 4u);
    const float stickingLimit = ReadFloat(tyreRows + 0x38u + index * 4u);

    const unsigned char locked = At<unsigned char>(self, 0x134);

    // `test ah,0x41` with `jp` at 0x0069DAF2: the block is entered on "not
    // greater", and an unordered load walks past it.
    if (At<float>(self, 0xd4u) <= 0.0f && locked == 0) {
        At<float>(self, 0xd0u) = static_cast<float>(
            static_cast<Real>(rolling) / At<float>(self, 0xc4));
    }

    // The previous rolling speed is read before it is overwritten.
    volatile float rateSlot = static_cast<float>(
        (static_cast<Real>(rolling) - At<float>(self, 0xfcu)) / step);
    const float rate = rateSlot;
    At<float>(self, 0xfcu) = rolling;

    At<float>(self, 0xd4u) = (load > 0.0f) ? load : 0.0f;
    At<float>(self, 0x130u) = lateral;

    const Real drive = driveTorque * At<float>(self, 0xc8u);
    volatile float brakeShareSlot = static_cast<float>(
        static_cast<Real>(brakeTorque) * At<float>(self, 0xccu));
    const float brakeShare = brakeShareSlot;

    // `fst DWORD PTR [esp+0x8]` at 0x0069DB82 keeps the wide copy, but the
    // value is |rolling| and a float already, so the two copies are equal.
    const float speed = (rolling < 0.0f) ? -rolling : rolling;

    // `test ah,0x5` with `jp` at 0x0069DB91: below one and ordered.
    if (speed < 1.0f) {
        const Real inverse =
            1.0f / static_cast<Real>(At<float>(self, 0xc4));
        volatile float holdSlot = static_cast<float>(
            -(inverse * At<float>(self, 0xc8u) * rolling * load));
        const float driveHold = holdSlot;
        const Real brakeHold =
            -(inverse * At<float>(self, 0xccu) * rolling * load);
        if (locked == 0) {
            At<float>(self, 0xe0u) = static_cast<float>(
                static_cast<Real>(At<float>(self, 0xe0u)) -
                static_cast<Real>(At<float>(self, 0xccu)) *
                    At<float>(self, 0xe0u));
            At<float>(self, 0xe4u) = static_cast<float>(
                static_cast<Real>(driveHold) + At<float>(self, 0xe4u));
            // The second accumulation reads the field back, that is, the
            // rounded copy the line above left there.
            At<float>(self, 0xe4u) = static_cast<float>(
                brakeHold + At<float>(self, 0xe4u));
        }
    } else {
        // The sign of each torque follows the sign of the angular velocity:
        // `test ah,0x41` with `jne` at 0x0069DC1E and 0x0069DC51 runs `fchs`
        // only on "greater".
        Real moving = drive;
        if (At<float>(self, 0xd0u) > 0.0f) {
            moving = -moving;
        }
        if (locked == 0) {
            At<float>(self, 0xe4u) = static_cast<float>(
                moving + At<float>(self, 0xe4u));
        }
        Real braking = brakeShare;
        if (At<float>(self, 0xd0u) > 0.0f) {
            braking = -braking;
        }
        if (locked == 0) {
            At<float>(self, 0xe4u) = static_cast<float>(
                braking + At<float>(self, 0xe4u));
        }
    }

    At<float>(self, 0x118u) = static_cast<float>(
        TableAngleScrubbed(lateral, speed));

    // From here the `load` slot carries the surface-speed error instead.
    volatile float slipSlot = static_cast<float>(
        static_cast<Real>(At<float>(self, 0xd0u)) *
            At<float>(self, 0xc4) -
        rolling);
    const float slip = slipSlot;
    At<float>(self, 0xf0u) = slip;

    // Both of these start life as the constants the original writes into the
    // two slots at 0x0069DC8D and 0x0069DC95 and are replaced below only on
    // the path that runs the grip curve.
    float gripTerm = 0.0f;
    volatile float gripSlot = 1.0f;

    volatile float lateralSquaredSlot = static_cast<float>(
        static_cast<Real>(lateral) * lateral);
    const float lateralSquared = lateralSquaredSlot;

    volatile float lengthSlot = static_cast<float>(
        SquareRootRaw(static_cast<float>(
            static_cast<Real>(slip) * slip + lateralSquared)));
    const float length = lengthSlot;

    const float gateAnswer = RacerTyreGate(self, gate);

    // `test ah,0x41` with `jne` at 0x0069DCF5, then the two `fucompp` pairs:
    // a velocity that is zero in both components does nothing here, and a NaN
    // in either component counts as "not zero".
    if (length > std::bit_cast<float>(0x358637bdu) && (lateral != 0.0f || rolling != 0.0f)) {
        const Real grip = static_cast<Real>(slidingLimit) *
                                 At<float>(self, 0xecu) * gateAnswer;
        gripSlot = static_cast<float>(grip);
        const float gripRounded = gripSlot;
        volatile float termSlot = static_cast<float>(
            grip / length * At<float>(self, 0xd4u));
        gripTerm = termSlot;
        const Real reach = SquareRootRaw(
            static_cast<float>(static_cast<Real>(rolling) * rolling +
                               lateralSquared));
        UpdateRacerTyreLock(
            self, context, static_cast<float>(
                      static_cast<Real>(At<float>(self, 0xd4u)) /
                      reach * gripRounded * speed));
    }
    const float gripGain = gripSlot;

    // `test ah,0x5` with `jnp` at 0x0069DD7F: the circle has not bitten and
    // the wheel is free, so the force comes out of the accumulators.
    if (!(At<float>(self, 0x110u) < 1.0f) &&
        At<unsigned char>(self, 0x134) == 0) {
        At<unsigned char>(self, 0x134) = 0;
        At<float>(self, 0xdcu) = static_cast<float>(
            (static_cast<Real>(At<float>(self, 0xe4u)) +
             At<float>(self, 0xe0u)) /
            At<float>(self, 0xc4));
        const float angle = At<float>(self, 0x118u);
        const float span = (angle < 0.0f) ? -angle : angle;
        const Real sideways = RacerTyreLateralForce(
            self, context, At<float>(self, 0xd4u), span);
        At<float>(self, 0xd8u) = static_cast<float>(sideways);
        if (lateral > 0.0f) {
            At<float>(self, 0xd8u) = static_cast<float>(-sideways);
        }
    } else {
        volatile float alongSlot = static_cast<float>(
            static_cast<Real>(slip) * gripTerm);
        const float along = alongSlot;
        At<float>(self, 0xdcu) = along;
        volatile float acrossSlot = static_cast<float>(
            -(static_cast<Real>(gripTerm) * lateral));
        const float across = acrossSlot;
        At<float>(self, 0xd8u) = across;

        // `test ah,0x5` with `jp` at 0x0069DE3B and `test ah,0x41` with `jne`
        // at 0x0069DE4C: both ends have to be ordered for the pair to be
        // normalised by the grip term.
        if (gate < *context.gripGate && gripGain > std::bit_cast<float>(0x3dcccccdu)) {
            const Real inverse =
                1.0f / static_cast<Real>(gripGain);
            At<float>(self, 0xd8u) =
                static_cast<float>(static_cast<Real>(across) * inverse);
            At<float>(self, 0xdcu) = static_cast<float>(inverse * along);
        }
    }

    // The torque sum over the radius, and the longitudinal force clamped to
    // it whenever the two share a sign.
    volatile float scratchSlot = static_cast<float>(
        (static_cast<Real>(At<float>(self, 0xe4u)) +
         At<float>(self, 0xe0u)) /
        At<float>(self, 0xc4));
    float scratch = scratchSlot;
    {
        const float along = At<float>(self, 0xdcu);
        float chosen = along;
        if (static_cast<Real>(scratch) * along > 0.0f) {
            if (along > 0.0f) {
                chosen = (along < scratch) ? along : scratch;
            } else {
                chosen = (along > scratch) ? along : scratch;
            }
        }
        At<float>(self, 0xdcu) = chosen;
    }

    const Real sideGain =
        static_cast<Real>(At<float>(self, 0xe8u)) *
        At<float>(self, 0xd8u);
    At<float>(self, 0xd8u) = static_cast<float>(sideGain);

    // `test ah,0x1` with `jne` at 0x0069DEFB: the fallthrough is the plain
    // "not below one", and an unordered ratio leaves the block alone.
    if (At<float>(self, 0x110u) >= 1.0f &&
        At<unsigned char>(self, 0x134) == 0) {
        At<float>(self, 0xdcu) = static_cast<float>(
            (static_cast<Real>(At<float>(self, 0x108u)) *
                 At<float>(self, 0xc4) -
             rate) /
                At<float>(self, 0xc4) * *context.responseRate +
            At<float>(self, 0xdcu));
    }

    bool eased = false;
    if ((static_cast<Real>(At<float>(self, 0xe4u)) +
         At<float>(self, 0xe0u)) * rolling > 0.0f &&
        At<unsigned char>(self, 0x134) == 0) {
        eased = true;
        At<float>(self, 0xdcu) = static_cast<float>(
            static_cast<Real>(At<float>(self, 0xdcu)) * 1.5f);
    }

    const Real across = sideGain * At<float>(self, 0x11cu);
    At<float>(self, 0xd8u) = static_cast<float>(across);
    const Real along =
        static_cast<Real>(At<float>(self, 0x120u)) *
        At<float>(self, 0xdcu);
    At<float>(self, 0xdcu) = static_cast<float>(along);

    scratchSlot = static_cast<float>(along * along + across * across);
    scratch = scratchSlot;
    scratchSlot = static_cast<float>(
        SquareRootRaw(scratch));
    scratch = scratchSlot;

    volatile float limitSlot = static_cast<float>(
        static_cast<Real>(At<float>(self, 0x12cu)) *
        At<float>(self, 0xecu) * stickingLimit * At<float>(self, 0xd4u) *
        gateAnswer);
    const float limit = limitSlot;
    At<float>(self, 0x110u) = 1.0f;

    Real reach = At<float>(self, 0x124u);
    if (scratch > limit && scratch > std::bit_cast<float>(0x3a83126fu)) {
        const Real ratio = static_cast<Real>(limit) / scratch;
        At<float>(self, 0x110u) = static_cast<float>(ratio);
        At<float>(self, 0xd8u) =
            static_cast<float>(ratio * At<float>(self, 0xd8u));
        At<float>(self, 0xdcu) =
            static_cast<float>(ratio * At<float>(self, 0xdcu));
        reach = reach * (ratio * ratio);
    } else if (eased) {
        At<float>(self, 0xdcu) = static_cast<float>(
            static_cast<Real>(At<float>(self, 0xdcu)) * std::bit_cast<float>(0x3f2aaaabu));
    }

    const float slipSpan = (slip < 0.0f) ? -slip : slip;
    if (slipSpan > reach) {
        const float again = (slip < 0.0f) ? -slip : slip;
        At<float>(self, 0x110u) = static_cast<float>(
            static_cast<Real>(At<float>(self, 0x110u)) / again * reach);
    }

    const auto* owner = static_cast<const unsigned char*>(context.owner);
    At<float>(self, 0xd8u) = static_cast<float>(
        static_cast<Real>(ReadFloat(owner + 0xf0)) *
        At<float>(self, 0xd8u));
    const Real lateralForce =
        static_cast<Real>(ReadFloat(owner + 0xec)) *
        At<float>(self, 0xdcu);
    At<float>(self, 0xdcu) = static_cast<float>(lateralForce);

    if (rolling > 1.0f) {
        // A ripple at one cycle per turn of the slip angle, taken out of the
        // longitudinal force: `fsubr` subtracts the ripple from the field.
        const Real ripple =
            ::nfs::Sine(static_cast<Real>(At<float>(self, 0x118u)) *
                        std::bit_cast<float>(0x40c90fdbu)) *
            (static_cast<Real>(At<float>(self, 0x13cu)) /
             ReadFloat(tyreRows + 0x18u + index * 4u)) *
            At<float>(self, 0xd8u);
        At<float>(self, 0xdcu) = static_cast<float>(lateralForce - ripple);
    } else {
        const float span = (lateral < 0.0f) ? -lateral : lateral;
        const float gain = (span < 1.0f) ? span : 1.0f;
        At<float>(self, 0xd8u) = static_cast<float>(
            static_cast<Real>(gain) * At<float>(self, 0xd8u));
    }

    if (At<unsigned char>(self, 0x134) != 0) {
        At<float>(self, 0x108u) = 0.0f;
    } else {
        if (At<float>(self, 0x110u) < 1.0f) {
            const Real torque =
                (static_cast<Real>(At<float>(self, 0xe4u)) +
                 At<float>(self, 0xe0u)) -
                static_cast<Real>(At<float>(self, 0xdcu)) *
                    At<float>(self, 0xc4);
            const Real filtered =
                (torque + At<float>(self, 0xf4u)) * 0.5f;
            At<float>(self, 0xf4u) = static_cast<float>(filtered);
            const Real weighted =
                (filtered - static_cast<Real>(
                                *context.pivotScale) *
                                ReadFloat(owner + 0xe4) *
                                At<float>(self, 0xd0u)) /
                *context.responseRate;
            At<float>(self, 0x108u) = static_cast<float>(
                weighted - static_cast<Real>(At<float>(self, 0x110u)) *
                               At<float>(self, 0xf0u) /
                               (static_cast<Real>(step) *
                                At<float>(self, 0xc4)));
        }
        const Real held = At<float>(self, 0x108u);
        At<float>(self, 0x108u) = static_cast<float>(
            (static_cast<Real>(rate) / At<float>(self, 0xc4) - held) *
                At<float>(self, 0x110u) +
            held);
    }

    At<float>(self, 0xd0u) = static_cast<float>(
        static_cast<Real>(step) * At<float>(self, 0x108u) +
        At<float>(self, 0xd0u));
    SettleRacerTyre(self);
    return At<float>(self, 0xd8u);
}
}

float UpdateRacerTyre(void* self, const RacerTyreContext& context, float lateral,
                      float rolling, float gate, float load, float step) {
    return WithPrecision([&]<class Real>() {
        return LoadedRacerStep<Real>(self, context, lateral, rolling, gate, load, step);
    });
}

void StepUnloadedRacerTyre(void* wheel, const RacerTyreContext& context, float step) {
    At<float>(wheel, 0xd4) = 0.0f;
    At<float>(wheel, 0xf0) = 0.0f;
    At<float>(wheel, 0x110) = 0.0f;
    At<float>(wheel, 0x118) = 0.0f;
    UpdateRacerTyreLock(wheel, context, 0.0f);
    if (At<unsigned char>(wheel, 0x134)) {
        At<float>(wheel, 0x108) = 0.0f;
        At<float>(wheel, 0xd0) = 0.0f;
    } else {
        WithPrecision([&]<class Real>() {
            constexpr float conversion = 0x1.5b15b6p+0f;
            const auto* drive = static_cast<const unsigned char*>(context.driveRows);
            const Real leading = Real(ReadFloat(drive + 8 + *context.index * 4)) *
                                 conversion * *context.driveScale * At<float>(wheel, 0xc8);
            // Only the second torque is rounded before its sign is chosen.
            const volatile float trailing = Real(ReadFloat(drive + 0x10)) *
                                            conversion * *context.brakeScale * At<float>(wheel, 0xcc);
            const bool moving = At<float>(wheel, 0xd0) > 0.0f;
            Real running = (moving ? -leading : leading) + At<float>(wheel, 0xe4);
            At<float>(wheel, 0xe4) = running;
            running += At<float>(wheel, 0xd0) > 0.0f ? -Real(trailing) : Real(trailing);
            At<float>(wheel, 0xe4) = running;
            const Real rate = (running + At<float>(wheel, 0xe0)) / *context.responseRate;
            At<float>(wheel, 0x108) = rate;
            At<float>(wheel, 0xd0) = rate * Real(step) + At<float>(wheel, 0xd0);
        });
    }
    SettleRacerTyre(wheel);
    At<float>(wheel, 0xd8) = 0.0f;
    At<float>(wheel, 0xdc) = 0.0f;
}

#if defined(__i386__)
float NFS_THISCALL SuspensionRacer_Tire_UpdateLoaded(void* self, float lateral, float rolling,
                                                      float gate, float load, float step) {
    const RacerTyreContext context{
        {At<void*>(At<void*>(self, 0x104), 8), At<void*>(At<void*>(self, 0x100), 8),
         At<void*>(self, 0xa4), &At<int>(self, 0x10c)},
        RacerTyreLateralCurves(), &TireLateralForceTuningSlot()->multiplier,
        reinterpret_cast<float*>(NFS_AT(data_008F8A90)), reinterpret_cast<float*>(NFS_AT(data_008F8A94)),
        reinterpret_cast<float*>(NFS_AT(bss_00938298)), reinterpret_cast<float*>(NFS_AT(wheelResponseRate)), reinterpret_cast<float*>(NFS_AT(data_008F8AAC)),
        reinterpret_cast<float*>(NFS_AT(data_008F8FE4)), reinterpret_cast<float*>(NFS_AT(data_008F8FE0))};
    return UpdateRacerTyre(self, context, lateral, rolling, gate, load, step);
}
// Fixed startup table callback. Keep the original packed cell and value.
void InitializeLoadedTireGripGate() {
    *reinterpret_cast<float*>(NFS_AT(bss_00938298)) = std::bit_cast<float>(0x3ee4e11eu);
}

#endif
}  // namespace nfs::math

#if defined(__i386__)

NFS_BIND_CODE(0x0069da90, nfs::math::SuspensionRacer_Tire_UpdateLoaded);
NFS_DIAGNOSTIC_CODE(0x0069da90, nfs::math::SuspensionRacer_Tire_UpdateLoaded);

NFS_BIND_CODE(0x008884c0, nfs::math::InitializeLoadedTireGripGate);
NFS_DIAGNOSTIC_CODE(0x008884c0, nfs::math::InitializeLoadedTireGripGate);

#endif
