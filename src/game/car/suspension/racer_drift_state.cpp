#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/car/suspension/drift_parameter_graph.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/car/suspension/racer_drift_state.h"
#include "game/car/suspension/chassis_state.h"
#include "game/math/curves/parameter_graph.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::math {
float AbsoluteValue(float);
long double NFS_THISCALL TableGetValue_6533b0(const void*, float);
void Scale3(const float*, float, float*);
}
namespace nfs::car {
namespace {
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
const volatile float& Zero() { return Constant(NFS_AT(sharedFloatZero)); }
const volatile float& One() { return Constant(NFS_AT(sharedUnitAndBaseInterface)); }
using Float = float __attribute__((may_alias));
const volatile Float& AsFloat(const volatile unsigned& word) {
    return *reinterpret_cast<const volatile Float*>(&word);
}
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline __attribute__((always_inline))
void Publish(volatile float& target, long double value) {
    asm volatile("fstps %0" : "=m"(target) : "t"(value) : "st", "memory");
}
inline __attribute__((always_inline))
void PublishKeep(volatile float& target, long double& value) {
    asm volatile("fsts %0" : "=m"(target), "+t"(value) : : "memory");
}
bool Greater(unsigned status) { return (status & 0x4100u) == 0; }
bool Less(unsigned status) { return (status & 0x0500u) == 0x0100u; }
bool AboveOrUnordered(unsigned status) {
    return __builtin_parity(status & 0x4100u) == 0;
}
__attribute__((noipa, force_align_arg_pointer))
unsigned Compare(long double value, const volatile float& bound, unsigned reply) {
    asm volatile("fldt %[value]\n\tfcomps %[bound]\n\tfnstsw %%ax"
        : "+a"(reply) : [value] "m"(value), [bound] "m"(bound) : "st", "memory");
    return reply;
}
// The accumulator compare precedes publication; FNSTSW follows the FST, with
// the original unrounded accumulator still on the x87 stack.
__attribute__((noipa, force_align_arg_pointer))
long double CompareAndPublish(long double value, volatile float& target,
                              unsigned& reply) {
    long double held;
    unsigned word = reply;
    asm volatile("fldt %[value]\n\tfcoms %[zero]\n\tfsts %[target]\n\tfnstsw %%ax"
        : "=t"(held), "+a"(word), [target] "=m"(target)
        : [value] "m"(value), [zero] "m"(Zero()) : "memory");
    reply = word;
    return held;
}
// Native conditional negation retains the value across FCOM/status.
__attribute__((noipa, force_align_arg_pointer))
long double ConditionalAbsolute(const volatile float& value, unsigned& reply) {
    long double held;
    unsigned word = reply;
    asm volatile("flds %[value]\n\tfcoms %[zero]\n\tfnstsw %%ax\n\t"
                 "test $5,%%ah\n\tjp 1f\n\tfchs\n\t1:"
        : "=t"(held), "+a"(word)
        : [value] "m"(value), [zero] "m"(Zero()) : "cc", "memory");
    reply = word;
    return held;
}
// The last two absolute values compare one load and retain a fresh second
// load before FNSTSW. The actual slip home can change through callbacks.
__attribute__((noipa, force_align_arg_pointer))
long double ReloadedAbsolute(const volatile float& value) {
    long double held;
    unsigned status;
    asm volatile("flds %[value]\n\tfcomps %[zero]\n\tflds %[value]\n\t"
                 "fnstsw %%ax\n\ttest $5,%%ah\n\tjp 1f\n\tfchs\n\t1:"
        : "=t"(held), "=a"(status)
        : [value] "m"(value), [zero] "m"(Zero()) : "cc", "memory");
    return held;
}
// The pre-effect refusal reply observes the existing absolute provider's
// physical EAX. Its honest FP return is captured wide alongside that reply.
__attribute__((noipa, force_align_arg_pointer))
long double Absolute(unsigned bits, unsigned& reply) {
    long double value;
    unsigned word = reply;
    asm volatile("push %[bits]\n\tcall %c[target]\n\tadd $4,%%esp"
        : "=t"(value), "+a"(word)
        : [bits] "r"(bits), [target] "i"(&math::AbsoluteValue)
        : "ecx", "edx", "cc", "memory", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    reply = word;
    return value;
}
// Match FLD charge -> capture actual slip bits -> FCOMP zero -> FNSTSW.
__attribute__((noipa, force_align_arg_pointer))
unsigned CompareChargeAndCapture(const volatile float& charge,
                                  RacerDriftInput& input, unsigned& heldSlip,
                                  unsigned reply) {
    unsigned slip;
    asm volatile("flds %[charge]\n\tmov %[input],%[slip]\n\t"
                 "fcomps %[zero]\n\tfnstsw %%ax"
        : "+a"(reply), [slip] "=&r"(slip)
        : [charge] "m"(charge), [input] "m"(input.bits), [zero] "m"(Zero())
        : "st", "memory");
    heldSlip = slip;
    return reply;
}
__attribute__((noipa, force_align_arg_pointer))
unsigned AdvanceCaptured(SuspensionRacer* self, RacerDriftInput* input) {
    return self->AdvanceDrift(*input);
}
}  // namespace

unsigned SuspensionRacer::UpdateDrift(const ChassisState& state) {
    RacerDriftInput input{reinterpret_cast<unsigned>(&state)};
    return AdvanceDrift(input);
}
__attribute__((noipa, force_align_arg_pointer))
unsigned SuspensionRacer::AdvanceDrift(RacerDriftInput& input) {
    const unsigned initial = static_cast<unsigned>(driftState);
    const auto& state = *reinterpret_cast<const ChassisState*>(input.bits);
    if (initial != 0 &&
        ((*reinterpret_cast<const volatile unsigned char*>(&state.controlFlags) & 1u) != 0 ||
         state.chassisCode == 1)) {
        driftState = 0;
        driftFraction.bits = 0;
        return initial;
    }

    long double rate = Zero();
    if (initial == 0 || initial == 3) rate = Constant(NFS_AT(earlySharedFloatNegativeTwo));
    else if (initial == 1 || initial == 2) rate = Constant(NFS_AT(sharedFloat8));
    rate *= state.step.value;
    Ordered(rate);
    rate += driftFraction.value;
    unsigned reply = initial;
    long double accumulator = CompareAndPublish(rate, driftFraction.value, reply);
    if (!AboveOrUnordered(reply)) {
        asm volatile("fstp %%st(0)" : : "t"(accumulator) : "st", "memory");
        driftState = 0;
        driftFraction.bits = 0;
    } else {
        reply = Compare(accumulator, One(), reply);
        if ((reply & 0x0100u) == 0) {
            driftState = 2;
            driftFraction.bits = 0x3f800000u;
        }
    }

    if (driftState > 1) {
        long double direction = state.dampingAxisY.value[1];
        Ordered(direction);
        reply = averagedSteering.bits;
        direction *= state.heading.value;
        Ordered(direction);
        input.bits = reply;
        reply = Compare(direction, Zero(), reply);
        bool holding = false;
        if (Less(reply)) {
            long double angle = ConditionalAbsolute(state.heading.value, reply);
            reply = Compare(angle, Constant(NFS_AT(sharedFloatQuarter)), reply);
            if (!AboveOrUnordered(reply)) {
                reply = Compare(state.speed.value, Constant(NFS_AT(sharedFloat13p4109)), reply);
                if (Greater(reply)) {
                    long double against = input.value;
                    against *= state.heading.value;
                    reply = Compare(against, Zero(), reply);
                    if (!AboveOrUnordered(reply)) {
                        long double angleMagnitude = Absolute(state.heading.bits, reply);
                        reply = Compare(angleMagnitude, Constant(NFS_AT(sharedFloatOneThirtieth)), reply);
                        holding = Greater(reply);
                    }
                }
            }
        }
        if (!holding) {
            long double drive = state.steering.value;
            drive *= state.heading.value;
            Ordered(drive);
            drive *= state.throttle.value;
            reply = Compare(drive, Constant(NFS_AT(sharedFloatOneThirtieth)), reply);
            if (Greater(reply)) {
                reply = Compare(state.speed.value, Constant(NFS_AT(sharedFloat13p4109)), reply);
                holding = Greater(reply);
            }
        }
        if (holding) driftState = 2;
        else {
            long double driveAngle = ConditionalAbsolute(state.heading.value, reply);
            driveAngle *= state.throttle.value;
            reply = Compare(driveAngle, Constant(NFS_AT(sharedFloatOneThirtieth)), reply);
            driftState = Greater(reply) ? 1 : 3;
        }
    } else {
        reply = Compare(state.speed.value, Constant(NFS_AT(sharedFloat13p4109)), reply);
        if (Greater(reply)) {
            reply = Compare(state.stopInput.value, Constant(NFS_AT(sharedGeneralHalf)), reply);
            bool entering = Greater(reply);
            if (!entering) {
                long double angle = Absolute(state.heading.bits, reply);
                reply = Compare(angle, Constant(NFS_AT(sharedFloatOneThirtieth)), reply);
                entering = Greater(reply);
            }
            if (entering) driftState = 1;
        }
    }

    reply = Compare(driftFraction.value, Zero(), reply);
    if (!AboveOrUnordered(reply)) return reply;

    long double slip = state.heading.value;
    Ordered(slip);
    const unsigned yawBits = state.dampingAxisY.bits[1];
    slip *= Constant(NFS_AT(sharedFullTurnRadians));
    Publish(input.value, slip);
    unsigned heldSlip;
    reply = CompareChargeAndCapture(driftCharge.value, input, heldSlip, yawBits);
    if (!AboveOrUnordered(reply)) {
        reply = Compare(state.speed.value, Constant(NFS_AT(rdata_008ABB7C)), reply);
        if (Greater(reply)) {
            long double angle = Absolute(heldSlip, reply);
            reply = Compare(angle, Constant(NFS_AT(rdata_008ABB78)), reply);
            if (Greater(reply)) {
                auto* const vehicle = reinterpret_cast<DriftVehicleOwner*>(owner);
                DriftPlayer* const player = vehicle->table->Player(vehicle);
                if (player != nullptr) {
                    long double charge = driftFraction.value;
                    Ordered(charge);
                    auto* const table = player->table;
                    charge *= state.step.value;
                    Ordered(charge);
                    charge *= Constant(NFS_AT(sharedGeneralHalf));
                    volatile float rounded;
                    Publish(rounded, charge);
                    table->ChargeGameBreaker(player, rounded);
                }
            }
        }
    }

    long double yawProduct = AsFloat(yawBits);
    yawProduct *= input.value;
    reply = Compare(yawProduct, Zero(), reply);
    if (Less(reply) && groundedWheels >= 2u) {
        long double angle = Absolute(heldSlip, reply);
        volatile float key;
        Publish(key, angle);
        float damping;
        math::EvaluateParameterGraph(
            &DriftDampingCurve(),
            &damping, key);
        long double coefficient = state.actuatorVector.value[1];
        coefficient *= driftFraction.value;
        Ordered(coefficient);
        // The existing graph may leave its output untouched. Native reads
        // the raw scratch word even then; do not turn it into a C++ read of
        // an indeterminate float or invent a zero initialization.
        asm volatile("fmuls %[damping]" : "+t"(coefficient)
            : [damping] "m"(damping) : "memory");
        Ordered(coefficient);
        coefficient *= AsFloat(yawBits);
        Ordered(coefficient);
        coefficient *= Constant(NFS_AT(rdata_008ABB74));
        volatile float rounded;
        Publish(rounded, coefficient);
        float moment[3];
        math::Scale3(reinterpret_cast<const float*>(state.matrix + 0x10), rounded, moment);
        auto* const body = reinterpret_cast<DriftRigidBody*>(boundInterfaceE8);
        auto* const table = body->table;
        table->ApplyTorque(body, moment);
    }

    long double counterSteer = Zero();
    long double counterProduct = input.value;
    counterProduct *= state.steering.value;
    reply = Compare(counterProduct, Zero(), reply);
    if (Greater(reply)) counterSteer = ConditionalAbsolute(state.steering.value, reply);
    long double angle = ReloadedAbsolute(input.value);
    Ordered(angle);
    long double yaw = ReloadedAbsolute(AsFloat(yawBits));
    yaw += angle;
    Ordered(yaw);
    yaw *= Constant(NFS_AT(sharedGeneralHalf));
    Ordered(yaw);
    counterSteer *= Constant(NFS_AT(earlySharedFloatFour));
    Ordered(counterSteer);
    yaw += counterSteer;
    Ordered(yaw);
    yaw *= driftFraction.value;
    volatile float key;
    Publish(key, yaw);
    long double friction = math::TableGetValue_6533b0(
        reinterpret_cast<const void*>(NFS_AT(data_008F8FB0)), key);
    auto* const left = static_cast<DriftTyre*>(wheels[2]);
    PublishKeep(left->lateralScale, friction);
    auto* const right = static_cast<DriftTyre*>(wheels[3]);
    Publish(right->lateralScale, friction);
    return reinterpret_cast<unsigned>(left);
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL SuspensionRacer::UpdateDriftEntry(SuspensionRacer*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %c[body]\n\tadd $8,%%esp\n\tret $4"
        : : [body] "i"(&AdvanceCaptured) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006a9760, nfs::car::SuspensionRacer::UpdateDriftEntry);
NFS_DIAGNOSTIC_CODE(0x006a9760, nfs::car::SuspensionRacer::UpdateDriftEntry);
