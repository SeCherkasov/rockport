#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/suspension/suspensionsimple.h"
#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/suspension_progressive_wheel_forces.h"
#include "game/math/scalar/interval.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { void NFS_THISCALL SpendCounter(void*, float); }
namespace nfs::posevectors { void NFS_THISCALL Chassis_DoJumpStabilizer(void*, void*); }
namespace nfs::sweep01 {
void NFS_THISCALL SuspensionSimple_Tire_BeginFrame(void*, unsigned, unsigned, unsigned);
}
namespace nfs::car {

// Native6B28E3/6B2AE0/6B2B12/6B2B56 reread the original caller's word.
union __attribute__((may_alias)) SimpleSuspensionStep {
    volatile unsigned bits;
    volatile float value;
};
namespace {
struct __attribute__((may_alias)) StepStorage {
    unsigned char unk_00[0x48];
    void* volatile heightSource;
    unsigned wheelTable;
    unsigned char unk_50[0x98];
    void* volatile frame;
    void* volatile enabledBody;
    void* volatile required;
    unsigned char unk_f4[4];
    void* volatile tuning;
    unsigned char unk_fc[0x18];
    volatile unsigned wheelCount;
    volatile unsigned resetWord;
    unsigned char unk_11c[4];
    ChassisStateScalar airborneTimer;
    ChassisStateScalar restTimer;
    unsigned char unk_128[4];
    void* volatile wheels[4];
};
struct __attribute__((may_alias)) StepWheel {
    unsigned char unk_00[0x74];
    volatile unsigned anchorZ;
    unsigned char unk_78[0x58];
    volatile unsigned unk_d0;
    unsigned char unk_d4[0x10];
    volatile float traction;
    volatile unsigned unk_e8;
    unsigned char unk_ec[8];
    volatile unsigned unk_f4;
    unsigned char unk_f8[8];
    volatile unsigned unk_100;
};
using EnabledFn = unsigned char NFS_THISCALL(void*);
using VectorFn = const float* NFS_THISCALL(void*);
using WideFn = long double NFS_THISCALL(void*);
using SelectedFn = int NFS_THISCALL(void*);
struct EnabledTable { unsigned char unk_00[0x1c]; EnabledFn* enabled; };
struct FrameTable { unsigned char unk_00[0x28]; VectorFn* size; };
struct HeightTable { unsigned char unk_00[0xb0]; WideFn* height; };
struct TuningTable { unsigned char unk_00[4]; WideFn* grade; };
struct ContactTable { unsigned char unk_00[0x4c]; SelectedFn* selected; };
static_assert(sizeof(SimpleSuspensionStep) == 4);
static_assert(sizeof(StepStorage) == sizeof(SuspensionSimple));
static_assert(offsetof(StepStorage, heightSource) == 0x48);
static_assert(offsetof(StepStorage, frame) == 0xe8);
static_assert(offsetof(StepStorage, enabledBody) == 0xec);
static_assert(offsetof(StepStorage, required) == 0xf0);
static_assert(offsetof(StepStorage, tuning) == 0xf8);
static_assert(offsetof(StepStorage, wheelCount) == 0x114);
static_assert(offsetof(StepStorage, airborneTimer) == 0x120);
static_assert(offsetof(StepStorage, restTimer) == 0x124);
static_assert(offsetof(StepStorage, wheels) == 0x12c);
static_assert(offsetof(StepWheel, traction) == 0xe4);
static_assert(offsetof(StepWheel, unk_d0) == 0xd0);
static_assert(offsetof(StepWheel, unk_e8) == 0xe8);
static_assert(offsetof(StepWheel, unk_f4) == 0xf4);
static_assert(offsetof(StepWheel, unk_100) == 0x100);
StepStorage& Storage(SuspensionSimple& self) { return reinterpret_cast<StepStorage&>(self); }
StepWheel& Wheel(void* object) { return *static_cast<StepWheel*>(object); }
template<class Table> Table& TableOf(void* object) {
    return **reinterpret_cast<Table* volatile*>(object);
}
float Constant(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
long double RampWide(unsigned valueBits, float high) {
    long double result;
    asm volatile("" : "=t"(result) : "0"(math::InverseLerp_401ae0(__builtin_bit_cast(float, valueBits), 0.0f, high)) : "memory");
    return result;
}
}  // namespace

void SuspensionSimple::SimulateStep(SimpleSuspensionStep& step) {
    auto& storage = Storage(*this);
    if (storage.required == nullptr) return;
    void* const body = storage.enabledBody;
    if (body == nullptr || storage.frame == nullptr) return;
    if (TableOf<EnabledTable>(body).enabled(body) == 0) return;
    const unsigned wheels = storage.wheelCount;
    const float height = wheels >= 2 ? 2.0f : wheels == 0 ? -10.0f : 0.0f;
    Chassis::PlaceCenterOfGravityEntry(this, 0.0f, height);
    ChassisState state;
    const unsigned initialStep = step.bits;
    Chassis::GatherStateEntry(this, __builtin_bit_cast(float, initialStep), &state);
    if (storage.restTimer.value > Constant(NFS_AT_INT(rdata_008AAC70)) &&
        Chassis::StabilizeAtRestEntry(this, &state) == 1) return;
    BeginWheelFrame(state);
    ApplyStepAerodynamics(state);
    DistributeDriveEntry(this, &state);
    SimpleWheelSuspension::SolveWheelForcesEntry(this, &state);
    for (unsigned index = 0; index < 4; ++index) {
        const unsigned freshStep = step.bits;
        void* const wheel = storage.wheels[index];
        math::SpendCounter(wheel, __builtin_bit_cast(float, freshStep));
    }
    AdvanceStepTimers(state, step);
}

void SuspensionSimple::BeginWheelFrame(ChassisState& state) {
    volatile float slip = ComputeMaxSlip_68d420(&state);
    volatile float lateral = ComputeLateralGripScale_68d5f0(&state);
    volatile float traction = sweep47::Chassis_ComputeTractionScale(&state);
    for (unsigned index = 0; index < 4; ++index) {
        // Three F32 publications are transported as words, in native read order.
        unsigned tractionBits, lateralBits, slipBits;
        asm volatile("movl %[traction],%[t]\n\tmovl %[lateral],%[l]\n\tmovl %[slip],%[s]"
            : [t] "=&r"(tractionBits), [l] "=&r"(lateralBits), [s] "=&r"(slipBits)
            : [traction] "m"(traction), [lateral] "m"(lateral), [slip] "m"(slip) : "memory");
        void* const wheel = Storage(*this).wheels[index];
        sweep01::SuspensionSimple_Tire_BeginFrame(wheel, slipBits, lateralBits, tractionBits);
    }
}

void SuspensionSimple::ApplyStepAerodynamics(ChassisState& state) {
    auto& storage = Storage(*this);
    void* const frame = storage.frame;
    FrameTable& frameTable = TableOf<FrameTable>(frame);
    void* heightSource = storage.heightSource;
    asm volatile("" : "+r"(heightSource) :: "memory");
    volatile float lift = frameTable.size(frame)[1] *
                          Constant(NFS_AT_INT(sharedFloatQuarter));
    long double offset = TableOf<HeightTable>(heightSource).height(heightSource) -
                         static_cast<long double>(lift) * Constant(NFS_AT_INT(sharedTurnsPerRadian));
    if (offset < Constant(NFS_AT_INT(sharedFloatZero))) offset = -offset;
    volatile float roundedOffset = offset;
    volatile float pitch = math::InverseLerp_401ae0(roundedOffset, 0.0f, 0.0972222238779068f);
    long double load = RampWide(state.speed.bits, 20.0f) * pitch;
    asm volatile("" : "+t"(load) :: "memory");
    const unsigned short mode = state.chassisMode;
    load *= Constant(NFS_AT_INT(rdata_008AACDC));
    asm volatile("" : "+t"(load) :: "memory");
    if (mode == 6) load = Constant(NFS_AT_INT(sharedFloatZero));
    long double rear = load + Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    StepWheel& firstRear = Wheel(storage.wheels[2]);
    // The second rear wheel receives the same wide ST0, without reloading F32.
    asm volatile("fsts %0" : "=m"(firstRear.traction), "+t"(rear) :: "memory");
    StepWheel& secondRear = Wheel(storage.wheels[3]);
    asm volatile("fstps %0" : "=m"(secondRear.traction) : "t"(rear) : "st", "memory");
    volatile float aero = 1.0f;
    volatile float drag = 1.0f;
    void* const tuning = storage.tuning;
    if (tuning != nullptr) {
        const long double grade = TableOf<TuningTable>(tuning).grade(tuning);
        aero = Constant(NFS_AT_INT(sharedVehicleAndMathNegativeOne)) * grade + Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
        drag = grade * Constant(NFS_AT_INT(sharedGeneralHalf)) + Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    if (state.chassisCode == 1 && !(drag > Constant(NFS_AT_INT(rdata_008AAC78))))
        drag = Constant(NFS_AT_INT(rdata_008AAC78));
    const unsigned back = Wheel(storage.wheels[2]).anchorZ;
    const unsigned front = Wheel(storage.wheels[0]).anchorZ;
    Chassis::ApplyAerodynamicsEntry(this, &state, aero, drag,
        __builtin_bit_cast(float, front), __builtin_bit_cast(float, back), nullptr);
}

void SuspensionSimple::AdvanceStepTimers(ChassisState& state, SimpleSuspensionStep& step) {
    auto& storage = Storage(*this);
    void* const contact = &storage.wheelTable;
    ContactTable& table = TableOf<ContactTable>(contact);
    storage.resetWord = 0;
    if (table.selected(contact) != 0) storage.airborneTimer.bits = 0;
    else storage.airborneTimer.value = static_cast<long double>(step.value) + storage.airborneTimer.value;
    const unsigned char control = *reinterpret_cast<const volatile unsigned char*>(&state.controlFlags);
    if ((control & 2u) == 0) posevectors::Chassis_DoJumpStabilizer(this, &state);
    if (Chassis::StabilizeAtRestEntry(this, &state) != 1) {
        storage.restTimer.bits = 0;
        return;
    }
    void* firstWheel = storage.wheels[0];
    asm volatile("" : "+r"(firstWheel) :: "memory");
    long double heldStep = step.value;
    asm volatile("" : "+t"(heldStep) :: "memory");
    for (unsigned index = 0; index < 4; ++index) {
        StepWheel& wheel = Wheel(index == 0 ? firstWheel : storage.wheels[index]);
        wheel.unk_d0 = 0;
        wheel.unk_e8 = 0;
        wheel.unk_f4 = 0;
        wheel.unk_100 = 0;
    }
    storage.restTimer.value = heldStep + storage.restTimer.value;
}

void SimulateSimpleBorrowed(SuspensionSimple* self, SimpleSuspensionStep* step) {
    self->SimulateStep(*step);
}
__attribute__((naked, noipa))
void NFS_THISCALL SuspensionSimple::SimulateStepEntry(void*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&SimulateSimpleBorrowed) : "memory");
}

unsigned NFS_THISCALL SuspensionSimpleWheelCountEntry(const void* face) {
    static_assert(offsetof(StepStorage, wheelCount) - offsetof(SuspensionSimple, suspensionTable) == 0xc8);
    const auto* owner = reinterpret_cast<const StepStorage*>(
        static_cast<const unsigned char*>(face) - offsetof(SuspensionSimple, suspensionTable));
    return owner->wheelCount;
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006b2870, nfs::car::SuspensionSimple::SimulateStepEntry);
NFS_DIAGNOSTIC_CODE(0x006b2870, nfs::car::SuspensionSimple::SimulateStepEntry);

NFS_BIND_CODE(0x006ac3d0, nfs::car::SuspensionSimpleWheelCountEntry);
NFS_DIAGNOSTIC_CODE(0x006ac3d0, nfs::car::SuspensionSimpleWheelCountEntry);

namespace nfs::car {
unsigned NFS_THISCALL SuspensionSimple::WheelCount(void*) {
    return sizeof(wheels) / sizeof(wheels[0]);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006ac2a0, nfs::car::SuspensionSimple::WheelCount);
NFS_DIAGNOSTIC_CODE(0x006ac2a0, nfs::car::SuspensionSimple::WheelCount);
