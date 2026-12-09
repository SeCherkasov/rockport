#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/car/suspension/racer_wheel_control.h"
#include "game/car/suspension/suspension_burnout_pulse.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::math {
long double ShapedOffset(float, float, float, float, float);
}
namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
const volatile float& Zero() { return Constant(NFS_AT(sharedFloatZero)); }
const volatile float& One() { return Constant(NFS_AT(sharedUnitAndBaseInterface)); }
const volatile float& Half() { return Constant(NFS_AT(sharedGeneralHalf)); }
inline __attribute__((always_inline)) void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline __attribute__((always_inline)) void Publish(volatile float& home, long double value) {
    asm volatile("fstps %0" : "=m"(home) : "t"(value) : "st", "memory");
}
inline __attribute__((always_inline)) void PublishKeep(volatile float& home, long double& value) {
    asm volatile("fsts %0" : "=m"(home), "+t"(value) : : "memory");
}
__attribute__((noipa, force_align_arg_pointer))
unsigned Compare(long double value, const volatile float& bound) {
    unsigned status;
    asm volatile("fldt %[value]\n\tfcomps %[bound]\n\tfnstsw %%ax"
        : "=a"(status) : [value] "m"(value), [bound] "m"(bound) : "st", "memory");
    return status;
}
bool Greater(unsigned status) { return (status & 0x4100u) == 0; }
bool Less(unsigned status) { return (status & 0x0500u) == 0x0100u; }
bool AtLeast(unsigned status) { return (status & 0x0100u) == 0; }
__attribute__((noipa, force_align_arg_pointer))
long double Absolute(const volatile float& home) {
    long double value;
    unsigned status;
    asm volatile("flds %[home]\n\tfcomps %[zero]\n\tflds %[home]\n\t"
                 "fnstsw %%ax\n\ttest $5,%%ah\n\tjp 1f\n\tfchs\n\t1:"
        : "=t"(value), "=a"(status)
        : [home] "m"(home), [zero] "m"(Zero()) : "cc", "memory");
    return value;
}
__attribute__((noipa, force_align_arg_pointer))
long double HeldAbsolute(const volatile float& home) {
    long double value;
    unsigned status;
    asm volatile("flds %[home]\n\tfcoms %[zero]\n\tfnstsw %%ax\n\t"
                 "test $5,%%ah\n\tjp 1f\n\tfchs\n\t1:"
        : "=t"(value), "=a"(status)
        : [home] "m"(home), [zero] "m"(Zero()) : "cc", "memory");
    return value;
}
using Tunings = RacerWheelTuning* (NFS_THISCALL*)(void*);
using Player = void* (NFS_THISCALL*)(void*);
using Settings = void* (NFS_THISCALL*)(void*);
template<class Callback> Callback CallbackAt(void* object, unsigned offset) {
    auto* table = *reinterpret_cast<unsigned char* volatile*>(object);
    return *reinterpret_cast<Callback volatile*>(table + offset);
}
RacerControlledTyre* Tyre(SuspensionRacer& suspension, unsigned index) {
    return static_cast<RacerControlledTyre*>(suspension.wheels[index]);
}
const volatile float& Split(void* attributes) {
    return *reinterpret_cast<const volatile float*>(static_cast<unsigned char*>(attributes) + 0x70);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned AdvanceCaptured(SuspensionRacer* self, RacerWheelControlInput* input) {
    return self->TuneBorrowedWheelParameters(*input);
}
}  // namespace

unsigned SuspensionRacer::TuneWheelParameters(const ChassisState& state) {
    RacerWheelControlInput input{reinterpret_cast<unsigned>(&state)};
    return TuneBorrowedWheelParameters(input);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned SuspensionRacer::TuneBorrowedWheelParameters(RacerWheelControlInput& input) {
    const auto& state = *reinterpret_cast<const ChassisState*>(input.bits);
    RacerWheelControlFrame frame{state, input};
    PrepareWheelControls(frame);
    for (unsigned index = 0; index != 4; ++index) ApplyWheelControls(frame, index);
    return CompleteWheelControls(frame);
}

void SuspensionRacer::PrepareWheelControls(RacerWheelControlFrame& frame) {
    const auto& state = frame.state;
    long double elapsed = state.step.value;
    Ordered(elapsed);
    const unsigned handbrake = state.stopInput.bits;
    long double speed = state.dampingAxisX.value[2];
    speed *= Constant(NFS_AT(sharedMilesPerHourPerMetrePerSecond));
    frame.handbrake.bits = handbrake;
    Publish(frame.speed.value, speed);
    long double yaw = state.heading.value;
    yaw *= Constant(NFS_AT(sharedFullTurnRadians));
    Publish(frame.yaw.value, yaw);

    long double control = yawTractionControl.value;
    Ordered(control);
    if (AtLeast(Compare(frame.handbrake.value, Half()))) {
        elapsed *= Constant(NFS_AT(data_008F8D2C));
        control -= elapsed;
        if (Less(Compare(control, Constant(NFS_AT(data_008F8D24)))))
            control = Constant(NFS_AT(data_008F8D24));
    } else {
        elapsed *= Constant(NFS_AT(data_008F8D28));
        control += elapsed;
        if (Greater(Compare(control, One()))) control = One();
    }
    PublishKeep(yawTractionControl.value, control);
    const unsigned brake = state.brake.bits;
    long double blend = One();
    blend -= driftFraction.value;
    frame.brake[0].bits = brake;
    void* const carrier = wheelTuningSource;
    auto* const tuningTable = *reinterpret_cast<unsigned char* volatile*>(carrier);
    blend *= control;
    Publish(frame.blend.value, blend);
    frame.brake[1].bits = brake;
    const auto tunings = *reinterpret_cast<Tunings volatile*>(tuningTable + 0xcc);
    frame.tuning = tunings(carrier);
    if (frame.tuning != nullptr) {
        long double front = frame.tuning->brakeBias.value;
        front *= Half();
        front += One();
        front *= frame.brake[0].value;
        Publish(frame.brake[0].value, front);
        long double rear = frame.brake[1].value;
        rear *= frame.tuning->brakeBias.value;
        rear *= Half();
        rear = static_cast<long double>(frame.brake[1].value) - rear;
        Publish(frame.brake[1].value, rear);
    }
    ChassisStateScalar limitInput{.bits = state.speed.bits};
    Publish(frame.yawLimit.value, YawControlLimit(limitInput));
    void* const vehicle = owner;
    void* const player = CallbackAt<Player>(vehicle, 0x20)(vehicle);
    if (state.chassisCode == 1) frame.yawLimit.bits = 0x3dcccccdu;
    else if (player != nullptr) {
        void* const settings = CallbackAt<Settings>(player, 0x14)(player);
        if (settings != nullptr &&
            *reinterpret_cast<const volatile unsigned char*>(static_cast<unsigned char*>(settings) + 0x12) == 0) {
            long double limit = frame.yawLimit.value;
            limit += Constant(NFS_AT(rdata_008AACEC));
            Publish(frame.yawLimit.value, limit);
        }
    }
    frame.maxSlip.bits = 0;
    frame.maxSlipWheel = 0;
}

void SuspensionRacer::ApplyWheelControls(RacerWheelControlFrame& frame, unsigned index) {
    const auto& state = frame.state;
    ChassisStateScalar lateral{.bits = 0x3f800000u};
    bool driven = false;
    if (Greater(Compare(state.throttle.value, Constant(NFS_AT(sharedFloat0p8)))) &&
        Greater(Compare(state.brake.value, Half())) &&
        Less(Compare(Absolute(frame.speed.value), Constant(NFS_AT(rdata_008AAC84))))) {
        if (index > 1) driven = Less(Compare(Split(transmissionRecord), One()));
        else driven = Greater(Compare(Split(transmissionRecord), Zero()));
    }
    if (driven) {
        long double creep = Absolute(frame.speed.value);
        creep *= Constant(NFS_AT(earlySharedFloat0p05));
        Ordered(creep);
        auto* const tyre = Tyre(*this, index);
        Publish(tyre->brake.value, creep);
    } else {
        auto* const tyre = Tyre(*this, index);
        tyre->brake.bits = frame.brake[index >> 1].bits;
    }

    if (index > 1) {
        long double hold = frame.handbrake.value;
        Ordered(hold);
        if (Greater(Compare(frame.handbrake.value, Constant(NFS_AT(sharedFloat0p2)))) &&
            Greater(Compare(frame.yaw.value, Constant(NFS_AT(data_008F8D30)))) &&
            Less(Compare(frame.speed.value, Constant(NFS_AT(data_008F8D34))))) {
            hold = frame.handbrake.value;
            hold += Half();
        }
        Ordered(hold);
        Publish(Tyre(*this, index)->handbrake.value, hold);
    } else Tyre(*this, index)->handbrake.bits = 0;

    long double friction = One();
    if (index > 1) {
        const unsigned extra = *reinterpret_cast<const volatile Word*>(state.matrix + 0x24);
        const unsigned limit = frame.yawLimit.bits;
        const unsigned speed = state.speed.bits;
        const unsigned handbrake = Tyre(*this, index)->handbrake.bits;
        const unsigned yaw = frame.yaw.bits;
        friction = math::ShapedOffset(std::bit_cast<float>(yaw), std::bit_cast<float>(handbrake),
            std::bit_cast<float>(speed), std::bit_cast<float>(limit), std::bit_cast<float>(extra));
        friction -= One();
        friction *= frame.blend.value;
        friction += One();
    }
    if (Greater(Compare(driftCharge.value, Zero())) && index < 2) {
        long double scale = HeldAbsolute(state.steering.value);
        scale *= driftCharge.value;
        scale *= Constant(NFS_AT(sharedFloatThreeQuarters));
        scale += One();
        PublishKeep(lateral.value, scale);
        friction *= scale;
    }
    Ordered(friction);
    auto* const tractionTyre = Tyre(*this, index);
    friction *= tractionTyre->traction.value;
    const unsigned lateralBits = lateral.bits;
    Publish(tractionTyre->traction.value, friction);
    Tyre(*this, index)->lateralBoost.bits = lateralBits;

    if (frame.tuning != nullptr) {
        long double span = frame.tuning->span.value;
        Ordered(span);
        auto* const tyre = Tyre(*this, index);
        span *= Constant(NFS_AT(sharedFloat0p2));
        long double upper = One();
        upper += span;
        ChassisStateScalar roundedUpper;
        Publish(roundedUpper.value, upper);
        const unsigned upperBits = roundedUpper.bits;
        long double lower = One();
        Ordered(lower);
        tyre->upperSpan.bits = upperBits;
        Ordered(lower);
        lower -= span;
        ChassisStateScalar roundedLower;
        Publish(roundedLower.value, lower);
        tyre->lowerSpan.bits = roundedLower.bits;
    }
    long double traction = state.optionalScale.value;
    Ordered(traction);
    auto* const tyre = Tyre(*this, index);
    traction *= state.optionalAmount.value;
    traction *= tyre->traction.value;
    Publish(tyre->traction.value, traction);
    if ((static_cast<unsigned>(static_cast<int>(static_cast<short>(state.contactMask))) & (1u << index)) != 0) {
        Tyre(*this, index)->handbrake.bits = 0;
        Tyre(*this, index)->brake.bits = 0x3f800000u;
        auto* const blown = Tyre(*this, index);
        long double reduced = blown->traction.value;
        reduced *= Constant(NFS_AT(sharedFloat0p3));
        Publish(blown->traction.value, reduced);
    }
    auto* const slipTyre = Tyre(*this, index);
    if (Greater(Compare(slipTyre->slip.value, frame.maxSlip.value))) {
        frame.maxSlip.bits = slipTyre->slip.bits;
        frame.maxSlipWheel = index;
    }
}

unsigned SuspensionRacer::CompleteWheelControls(RacerWheelControlFrame& frame) {
    const auto& state = frame.state;
    if (state.chassisCode != 1 && state.optionalCode == 2 &&
        AtLeast(Compare(state.throttle.value, One()))) {
        const unsigned steering = state.heading.bits;
        long double speed = state.dampingAxisX.value[2];
        const unsigned wheel = frame.maxSlipWheel;
        speed *= Constant(NFS_AT(sharedMilesPerHourPerMetrePerSecond));
        const unsigned strength = frame.maxSlip.bits;
        const unsigned step = state.step.bits;
        BurnoutPulseArguments incoming;
        Publish(incoming.speed, speed);
        *reinterpret_cast<volatile Word*>(&incoming.elapsed) = step;
        incoming.strength.bits = strength;
        incoming.flags = wheel;
        *reinterpret_cast<volatile Word*>(&incoming.steering) = steering;
        reinterpret_cast<SuspensionBurnoutPulse*>(const_cast<unsigned*>(&unk_10c))->Update(incoming);
    } else {
        *reinterpret_cast<volatile Word*>(&unk_10c) = 0;
        *reinterpret_cast<volatile Word*>(&unk_110) = 0;
        *reinterpret_cast<volatile Word*>(&unk_114) = 0x3f800000u;
        *reinterpret_cast<volatile Word*>(&unk_118) = 0;
    }
    if ((*reinterpret_cast<const volatile unsigned char*>(&state.controlFlags) & 1u) != 0) {
        for (unsigned index = 0; index != 4; ++index) {
            auto* const tyre = Tyre(*this, index);
            long double reduced = tyre->traction.value;
            reduced *= Constant(NFS_AT(sharedFloatQuarter));
            Publish(tyre->traction.value, reduced);
        }
    }
    return UpdateDrift(state);
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL SuspensionRacer::TuneWheelParametersEntry(SuspensionRacer*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %c[body]\n\tadd $8,%%esp\n\tret $4"
        : : [body] "i"(&AdvanceCaptured) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006a9b40, nfs::car::SuspensionRacer::TuneWheelParametersEntry);
NFS_DIAGNOSTIC_CODE(0x006a9b40, nfs::car::SuspensionRacer::TuneWheelParametersEntry);

#else
#include "game/car/suspension/racer_steering_arithmetic.h"
#include "game/sim/clock.h"
namespace nfs::math { void TransformVector_401670(const void*,const void*,void*); }
namespace nfs::car {
using namespace racer_detail;
namespace {
template<class Real> unsigned Compare(Real value,float bound) { return value>bound?0u:value<bound?0x100u:value==bound?0x4000u:0x4500u; }
inline constexpr float Zero() { return 0; } inline constexpr float One() { return 1; } inline constexpr float Half() { return .5f; }
bool Greater(unsigned status) { return (status & 0x4100u) == 0; }
bool Less(unsigned status) { return (status & 0x0500u) == 0x0100u; }
bool AtLeast(unsigned status) { return (status & 0x0100u) == 0; }
math::Calculation Absolute(const volatile float& home) { const bool negative=Loaded(home)<0; const math::Calculation value=Loaded(home); return negative?-value:value; }
math::Calculation HeldAbsolute(const volatile float& home) { const math::Calculation value=Loaded(home); return value<0?-value:value; }
RacerControlledTyre* Tyre(RacerSteeringContext& suspension, unsigned index) {
    return static_cast<RacerControlledTyre*>(suspension.wheels[index]);
}
const volatile float& Split(void* attributes) {
    return *reinterpret_cast<const volatile float*>(static_cast<unsigned char*>(attributes) + 0x70);
}
}  // namespace

void RacerSteeringContext::TuneWheelParameters(const ChassisState& state) {
    return math::WithPrecision([&]<class Real>() -> void {
        RacerWheelControlInput input; input.state=&state;
        return TuneBorrowedWheelParameters(input);
    });
}
__attribute__((noipa, force_align_arg_pointer))
void RacerSteeringContext::TuneBorrowedWheelParameters(RacerWheelControlInput& input) {
    return math::WithPrecision([&]<class Real>() -> void {
        const auto& state = *input.state;
        RacerWheelControlFrame frame{.state=state, .speed=input, .handbrake={}, .yaw={}, .blend={}, .brake={}, .yawLimit={}, .maxSlip={}, .maxSlipWheel=0, .tuning=nullptr};
        PrepareWheelControls(frame);
        for (unsigned index = 0; index != 4; ++index) ApplyWheelControls(frame, index);
        return CompleteWheelControls(frame);
    });
}

void RacerSteeringContext::PrepareWheelControls(RacerWheelControlFrame& frame) {
    return math::WithPrecision([&]<class Real>() -> void {
        const auto& state = frame.state;
        Real elapsed = state.step.value;
        Ordered(elapsed);
        const unsigned handbrake = state.stopInput.bits;
        Real speed = state.dampingAxisX.value[2];
        speed *= sharedMilesPerHourPerMetrePerSecond;
        frame.handbrake.bits = handbrake;
        Publish(frame.speed.value, speed);
        Real yaw = state.heading.value;
        yaw *= sharedFullTurnRadians;
        Publish(frame.yaw.value, yaw);

        Real control = yawTractionControl.value;
        Ordered(control);
        if (AtLeast(Compare(frame.handbrake.value, Half()))) {
            elapsed *= globals->tractionDecay;
            control -= elapsed;
            if (Less(Compare(control, globals->minimumTraction)))
                control = globals->minimumTraction;
        } else {
            elapsed *= globals->tractionRecovery;
            control += elapsed;
            if (Greater(Compare(control, One()))) control = One();
        }
        PublishKeep(yawTractionControl.value, control);
        const unsigned brake = state.brake.bits;
        Real blend = One();
        blend -= driftFraction.value;
        frame.brake[0].bits = brake;
        void* const carrier = wheelTuningSource;
        blend *= control;
        Publish(frame.blend.value, blend);
        frame.brake[1].bits = brake;
        frame.tuning = TableOf<RacerSteeringVehicleTable>(carrier).tunings(carrier);
        if (frame.tuning != nullptr) {
            Real front = frame.tuning->brakeBias.value;
            front *= Half();
            front += One();
            front *= frame.brake[0].value;
            Publish(frame.brake[0].value, front);
            Real rear = frame.brake[1].value;
            rear *= frame.tuning->brakeBias.value;
            rear *= Half();
            rear = static_cast<Real>(frame.brake[1].value) - rear;
            Publish(frame.brake[1].value, rear);
        }
        ChassisStateScalar limitInput{.bits = state.speed.bits};
        Publish(frame.yawLimit.value, YawControlLimit(limitInput));
        void* const vehicle = owner;
        void* const player = TableOf<RacerSteeringOwnerTable>(vehicle).player(vehicle);
        if (state.chassisCode == 1) frame.yawLimit.bits = 0x3dcccccdu;
        else if (player != nullptr) {
            void* const settings = TableOf<RacerSteeringPlayerTable>(player).settings(player);
            if (settings != nullptr &&
                *reinterpret_cast<const volatile unsigned char*>(static_cast<unsigned char*>(settings) + 0x12) == 0) {
                Real limit = frame.yawLimit.value;
                limit += rdata_008AACEC;
                Publish(frame.yawLimit.value, limit);
            }
        }
        frame.maxSlip.bits = 0;
        frame.maxSlipWheel = 0;
    });
}

void RacerSteeringContext::ApplyWheelControls(RacerWheelControlFrame& frame, unsigned index) {
    return math::WithPrecision([&]<class Real>() -> void {
        const auto& state = frame.state;
        ChassisStateScalar lateral{.bits = 0x3f800000u};
        bool driven = false;
        if (Greater(Compare(state.throttle.value, sharedFloat0p8)) &&
            Greater(Compare(state.brake.value, Half())) &&
            Less(Compare(Absolute(frame.speed.value), rdata_008AAC84))) {
            if (index > 1) driven = Less(Compare(Split(transmissionRecord), One()));
            else driven = Greater(Compare(Split(transmissionRecord), Zero()));
        }
        if (driven) {
            Real creep = Absolute(frame.speed.value);
            creep *= earlySharedFloat0p05;
            Ordered(creep);
            auto* const tyre = Tyre(*this, index);
            Publish(tyre->brake.value, creep);
        } else {
            auto* const tyre = Tyre(*this, index);
            tyre->brake.bits = frame.brake[index >> 1].bits;
        }

        if (index > 1) {
            Real hold = Loaded(frame.handbrake.value);
            Ordered(hold);
            if (Greater(Compare(frame.handbrake.value, sharedFloat0p2)) &&
                Greater(Compare(frame.yaw.value, globals->handbrakeYaw)) &&
                Less(Compare(frame.speed.value, globals->handbrakeSpeed))) {
                hold = frame.handbrake.value;
                hold += Half();
            }
            Ordered(hold);
            Publish(Tyre(*this, index)->handbrake.value, hold);
        } else Tyre(*this, index)->handbrake.bits = 0;

        Real friction = One();
        if (index > 1) {
            const unsigned extra = *reinterpret_cast<const volatile Word*>(state.matrix + 0x24);
            const unsigned limit = frame.yawLimit.bits;
            const unsigned speed = state.speed.bits;
            const unsigned handbrake = Tyre(*this, index)->handbrake.bits;
            const unsigned yaw = frame.yaw.bits;
            friction = ShapedOffset(*this,std::bit_cast<float>(yaw), std::bit_cast<float>(handbrake),
                std::bit_cast<float>(speed), std::bit_cast<float>(limit), std::bit_cast<float>(extra));
            friction -= One();
            friction *= frame.blend.value;
            friction += One();
        }
        if (Greater(Compare(driftCharge.value, Zero())) && index < 2) {
            Real scale = HeldAbsolute(state.steering.value);
            scale *= driftCharge.value;
            scale *= sharedFloatThreeQuarters;
            scale += One();
            PublishKeep(lateral.value, scale);
            friction *= scale;
        }
        Ordered(friction);
        auto* const tractionTyre = Tyre(*this, index);
        friction *= tractionTyre->traction.value;
        const unsigned lateralBits = lateral.bits;
        Publish(tractionTyre->traction.value, friction);
        Tyre(*this, index)->lateralBoost.bits = lateralBits;

        if (frame.tuning != nullptr) {
            Real span = frame.tuning->span.value;
            Ordered(span);
            auto* const tyre = Tyre(*this, index);
            span *= sharedFloat0p2;
            Real upper = One();
            upper += span;
            ChassisStateScalar roundedUpper;
            Publish(roundedUpper.value, upper);
            const unsigned upperBits = roundedUpper.bits;
            Real lower = One();
            Ordered(lower);
            tyre->upperSpan.bits = upperBits;
            Ordered(lower);
            lower -= span;
            ChassisStateScalar roundedLower;
            Publish(roundedLower.value, lower);
            tyre->lowerSpan.bits = roundedLower.bits;
        }
        Real traction = state.optionalScale.value;
        Ordered(traction);
        auto* const tyre = Tyre(*this, index);
        traction *= state.optionalAmount.value;
        traction *= tyre->traction.value;
        Publish(tyre->traction.value, traction);
        if ((static_cast<unsigned>(static_cast<int>(static_cast<short>(state.contactMask))) & (1u << index)) != 0) {
            Tyre(*this, index)->handbrake.bits = 0;
            Tyre(*this, index)->brake.bits = 0x3f800000u;
            auto* const blown = Tyre(*this, index);
            Real reduced = blown->traction.value;
            reduced *= sharedFloat0p3;
            Publish(blown->traction.value, reduced);
        }
        auto* const slipTyre = Tyre(*this, index);
        if (Greater(Compare(slipTyre->slip.value, frame.maxSlip.value))) {
            frame.maxSlip.bits = slipTyre->slip.bits;
            frame.maxSlipWheel = index;
        }
    });
}

void RacerSteeringContext::CompleteWheelControls(RacerWheelControlFrame& frame) {
    return math::WithPrecision([&]<class Real>() -> void {
        const auto& state = frame.state;
        if (state.chassisCode != 1 && state.optionalCode == 2 &&
            AtLeast(Compare(state.throttle.value, One()))) {
            const unsigned steering = state.heading.bits;
            Real speed = state.dampingAxisX.value[2];
            const unsigned wheel = frame.maxSlipWheel;
            speed *= sharedMilesPerHourPerMetrePerSecond;
            const unsigned strength = frame.maxSlip.bits;
            const unsigned step = state.step.bits;
            BurnoutPulseArguments incoming;
            Publish(incoming.speed, speed);
            *reinterpret_cast<volatile Word*>(&incoming.elapsed) = step;
            incoming.strength.bits = strength;
            incoming.flags = wheel;
            *reinterpret_cast<volatile Word*>(&incoming.steering) = steering;
            UpdateBurnoutPulse(burnout,incoming,*burnoutTuning);
        } else {
            burnout.cycles=0; burnout.phaseTimer=0; burnout.amplitude=1; burnout.idleTimer=0;
        }
        if ((*reinterpret_cast<const volatile unsigned char*>(&state.controlFlags) & 1u) != 0) {
            for (unsigned index = 0; index != 4; ++index) {
                auto* const tyre = Tyre(*this, index);
                Real reduced = tyre->traction.value;
                reduced *= sharedFloatQuarter;
                Publish(tyre->traction.value, reduced);
            }
        }
        return UpdateDrift(state);
    });
}


} // namespace nfs::car
#endif
