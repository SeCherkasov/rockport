#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/suspension/suspensionracer.h"
#include "game/car/suspension/suspensionracer_tire.h"
#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/suspension_drive_torque.h"
#include "game/car/suspension/suspension_progressive_wheel_forces.h"
#include "game/math/scalar/interval.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { void NFS_THISCALL SpendCounter(void*, float); }
namespace nfs::posevectors { void NFS_THISCALL Chassis_DoJumpStabilizer(void*, void*); }
namespace nfs::car {
union __attribute__((may_alias)) RacerSuspensionStep {
    volatile unsigned bits;
    volatile float value;
};
struct RacerSuspensionFrame {
    ChassisState state;
    const float* tuning;
};
namespace {
struct __attribute__((may_alias)) StepStorage {
    unsigned char unk_00[0x34];
    void* volatile owner;
    unsigned char unk_38[0x10];
    void* volatile chassis;
    unsigned char unk_4c[0x9c];
    void* volatile body;
    void* volatile required;
    unsigned char unk_f0[8];
    ChassisStateScalar airTime;
    unsigned char unk_fc[0xc];
    volatile float heightInput;
    unsigned char unk_10c[0x98];
    ChassisStateScalar countdown;
    volatile unsigned resetFirst;
    volatile unsigned resetSecond;
    unsigned char unk_1b0[4];
    void* volatile wheels[4];
};
struct __attribute__((may_alias)) StepWheel {
    unsigned char unk_00[0x74];
    volatile unsigned anchorZ;
};
using ObjectFn = void* NFS_THISCALL(void*);
using EnabledFn = unsigned char NFS_THISCALL(void*);
using WideFn = long double NFS_THISCALL(void*);
using PushFn = void NFS_THISCALL(void*, const float*);
struct TuningTable { unsigned char unk_00[0xcc]; ObjectFn* tuning; };
struct OwnerTable { unsigned char unk_00[0x20]; ObjectFn* air; };
struct AirTable { unsigned char unk_00[0x40]; EnabledFn* enabled; };
struct ChassisTable { unsigned char unk_00[0x28]; WideFn* lift; };
struct BodyTable { unsigned char unk_00[0x8c]; PushFn* push; };
static_assert(sizeof(RacerSuspensionStep) == 4);
static_assert(sizeof(StepStorage) == sizeof(SuspensionRacer));
static_assert(offsetof(StepStorage, owner) == 0x34);
static_assert(offsetof(StepStorage, chassis) == 0x48);
static_assert(offsetof(StepStorage, body) == 0xe8);
static_assert(offsetof(StepStorage, required) == 0xec);
static_assert(offsetof(StepStorage, airTime) == 0xf8);
static_assert(offsetof(StepStorage, heightInput) == 0x108);
static_assert(offsetof(StepStorage, countdown) == 0x1a4);
static_assert(offsetof(StepStorage, resetFirst) == 0x1a8);
static_assert(offsetof(StepStorage, resetSecond) == 0x1ac);
static_assert(offsetof(StepStorage, wheels) == 0x1b4);
static_assert(offsetof(StepWheel, anchorZ) == 0x74);
StepStorage& Storage(SuspensionRacer& self) { return reinterpret_cast<StepStorage&>(self); }
template<class Table> Table& TableOf(void* object) {
    return **reinterpret_cast<Table* volatile*>(object);
}
float Constant(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
float Value(const float* address) { return *reinterpret_cast<const volatile float*>(address); }
unsigned char Control(const ChassisState& state) {
    return *reinterpret_cast<const volatile unsigned char*>(&state.controlFlags);
}
long double SpeedRamp(unsigned speedBits) {
    long double wide;
    asm volatile("" : "=t"(wide) : "0"(math::InverseLerp_401ae0(__builtin_bit_cast(float, speedBits), 10.0f, 71.0f)) : "memory");
    return wide;
}
}  // namespace

void SuspensionRacer::SimulateStep(RacerSuspensionStep& step) {
    auto& storage = Storage(*this);
    if (storage.required == nullptr || storage.body == nullptr) return;
    void* const chassis = storage.chassis;
    RacerSuspensionFrame frame;
    frame.tuning = static_cast<const float*>(TableOf<TuningTable>(chassis).tuning(chassis));
    const long double height = frame.tuning != nullptr ? Value(frame.tuning + 3) : 0.0f;
    volatile float center = static_cast<long double>(storage.heightInput) *
                            Constant(NFS_AT_INT(sharedFloatZero)) + height;
    Chassis::PlaceCenterOfGravityEntry(this, 0.0f, center);
    const unsigned initialStep = step.bits;
    Chassis::GatherStateEntry(this, __builtin_bit_cast(float, initialStep), &frame.state);
    UpdateStepTimers(frame);
    ApplyAirborneForce(frame);
    BeginWheelFrame(frame);
    ApplyStepAerodynamics(frame);
    RacerDriveTorque::DistributeEntry(this, &frame.state);
    RacerWheelSuspension::SolveWheelForcesEntry(this, &frame.state);
    for (unsigned index = 0; index < 4; ++index) {
        const unsigned freshStep = step.bits;
        void* const wheel = storage.wheels[index];
        math::SpendCounter(wheel, __builtin_bit_cast(float, freshStep));
    }
    storage.resetFirst = 0;
    storage.resetSecond = 0;
    Chassis::UpdateTireHeatEntry(this, &frame.state);
    posevectors::Chassis_DoJumpStabilizer(this, &frame.state);
    Chassis::StabilizeAtRestEntry(this, &frame.state);
}

void SuspensionRacer::UpdateStepTimers(RacerSuspensionFrame& frame) {
    auto& storage = Storage(*this);
    const long double countdown = static_cast<long double>(storage.countdown.value) - frame.state.step.value;
    long double next = countdown > Constant(NFS_AT_INT(sharedFloatZero))
        ? countdown : Constant(NFS_AT_INT(sharedFloatZero));
    void* owner = storage.owner;
    asm volatile("" : "+r"(owner), "+t"(next) :: "memory");
    storage.countdown.value = next;
    storage.airTime.bits = 0;
    void* const air = TableOf<OwnerTable>(owner).air(owner);
    if (air != nullptr && TableOf<AirTable>(air).enabled(air) != 0) {
        storage.airTime.bits = 0x3f800000;
    } else if (storage.airTime.value > Constant(NFS_AT_INT(sharedFloatZero))) {
        const long double scaledStep = static_cast<long double>(frame.state.step.value) *
                                       Constant(NFS_AT_INT(sharedFloatOneThird));
        long double left = static_cast<long double>(storage.airTime.value) - scaledStep;
        const float zero = Constant(NFS_AT_INT(sharedFloatZero));
        unsigned short status;
        // Native compares wide, publishes F32, then uses that FSW to clamp.
        asm volatile("fcoms %[zero]\n\tfsts %[home]\n\tfnstsw %%ax"
            : "=a"(status), [home] "=m"(storage.airTime.value), "+t"(left)
            : [zero] "m"(zero) : "memory", "cc");
        if (status & 0x4100) left = Constant(NFS_AT_INT(sharedFloatZero));
        storage.airTime.value = left;
    }
}

void SuspensionRacer::ApplyAirborneForce(RacerSuspensionFrame& frame) {
    auto& storage = Storage(*this);
    if (!(storage.airTime.value > Constant(NFS_AT_INT(sharedFloatZero)))) return;
    long double push = frame.state.bodyAmount.value;
    void* body = storage.body;
    asm volatile("" : "+r"(body), "+t"(push) :: "memory");
    push *= storage.airTime.value;
    push *= Constant(NFS_AT_INT(rdata_008ABF30));
    const auto* row = reinterpret_cast<const float*>(frame.state.matrix + 0x10);
    volatile float force[3];
    force[0] = push * Value(row);
    force[1] = push * Value(row + 1);
    force[2] = push * Value(row + 2);
    TableOf<BodyTable>(body).push(body, const_cast<const float*>(force));
}

void SuspensionRacer::BeginWheelFrame(RacerSuspensionFrame& frame) {
    auto& storage = Storage(*this);
    long double gripWide = SpeedRamp(frame.state.speed.bits) + Constant(NFS_AT_INT(sharedGeneralHalf));
    asm volatile("" : "+t"(gripWide) :: "memory");
    const unsigned short code = frame.state.optionalCode;
    asm volatile("" : "+t"(gripWide) :: "memory");
    volatile float grip = gripWide;
    if (code == 0) grip = 71.0f;
    volatile float lateral = ComputeLateralGripScale_68d5f0(&frame.state);
    volatile float traction = sweep47::Chassis_ComputeTractionScale(&frame.state);
    const long double air = storage.airTime.value;
    const unsigned char control = Control(frame.state);
    volatile float brake = air * Constant(NFS_AT_INT(sharedFloat0p85)) + Constant(NFS_AT_INT(rdata_008AACDC));
    if ((control & 1u) == 0) {
        void* const chassis = storage.chassis;
        const long double lift = TableOf<ChassisTable>(chassis).lift(chassis);
        if (lift > Constant(NFS_AT_INT(sharedFloatZero)))
            traction = lift * Constant(NFS_AT_INT(sharedFloatQuarter)) + traction;
    }
    unsigned lateralBits;
    asm volatile("movl %1,%0" : "=&r"(lateralBits) : "m"(lateral) : "memory");
    for (unsigned index = 0; index < 4; ++index) {
        unsigned brakeBits, tractionBits, gripBits;
        asm volatile("movl %[b],%[br]\n\tmovl %[t],%[tr]\n\tmovl %[g],%[gr]"
            : [br] "=&r"(brakeBits), [tr] "=&r"(tractionBits), [gr] "=&r"(gripBits)
            : [b] "m"(brake), [t] "m"(traction), [g] "m"(grip) : "memory");
        void* const wheel = storage.wheels[index];
        SuspensionRacer_Tire::BeginFrameEntry(wheel, gripBits, lateralBits, tractionBits, brakeBits);
    }
}

void SuspensionRacer::ApplyStepAerodynamics(RacerSuspensionFrame& frame) {
    auto& storage = Storage(*this);
    const unsigned short code = frame.state.chassisCode;
    volatile float aero = Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) -
        static_cast<long double>(storage.airTime.value) * Constant(NFS_AT_INT(sharedFloatThreeQuarters));
    const float drag = code == 1 ? 1.5f : 1.0f;
    const unsigned rear = static_cast<StepWheel*>(storage.wheels[2])->anchorZ;
    const unsigned front = static_cast<StepWheel*>(storage.wheels[0])->anchorZ;
    Chassis::ApplyAerodynamicsEntry(this, &frame.state, aero, drag,
        __builtin_bit_cast(float, front), __builtin_bit_cast(float, rear), frame.tuning);
}

void SimulateRacerBorrowed(SuspensionRacer* self, RacerSuspensionStep* step) { self->SimulateStep(*step); }
__attribute__((naked, noipa))
void NFS_THISCALL SuspensionRacer::SimulateStepEntry(void*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SimulateRacerBorrowed) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006b1dd0, nfs::car::SuspensionRacer::SimulateStepEntry);
NFS_DIAGNOSTIC_CODE(0x006b1dd0, nfs::car::SuspensionRacer::SimulateStepEntry);
