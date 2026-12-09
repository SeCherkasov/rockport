#include "game/car/suspension/suspension_spline_step.h"
#include "game/math/vectors/vector_constants.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void NFS_THISCALL SpendCounter(void*, float);
}

namespace nfs::car {
struct SuspensionStepContext {
    ChassisState& state;
};
namespace {
// Only the storage used by the simulation operation; lifetime and all other
// SuspensionSpline fields remain under their existing owners.
struct __attribute__((may_alias)) StepStorage {
    unsigned char unk_00[0x4c];
    unsigned wheelTable;
    unsigned char unk_50[0x78];
    void* volatile settings;
    unsigned char unk_cc[8];
    void* volatile requiredFirst;
    void* volatile requiredSecond;
    void* volatile controls;
    unsigned char unk_e0[0x18];
    ChassisStateScalar settledTimer;
    ChassisStateScalar sourceScale;
    volatile unsigned char frontMode;
    volatile unsigned char rearMode;
    unsigned char unk_102[0x7e];
    void* volatile wheels[4];
};
struct __attribute__((may_alias)) StepSettings {
    unsigned char unk_00[0x70];
    volatile float limit;
};
struct __attribute__((may_alias)) StepWheel {
    unsigned char unk_00[0x5c];
    ChassisStateVector force;
    unsigned char unk_68[0xc];
    ChassisStateScalar anchorZ;
    unsigned char unk_78[0x4c];
    volatile unsigned char mode;
    unsigned char unk_c5[3];
    volatile unsigned scaleBits;
    unsigned char unk_cc[0x18];
    volatile unsigned resetWord;
};
using ScaleFn = void NFS_THISCALL(void*, float);
using SelectedFn = int NFS_THISCALL(void*);
struct StepControlTable {
    unsigned char unk_00[0x18];
    ScaleFn* brakeScale;
    ScaleFn* firstScale;
    unsigned char unk_20[4];
    ScaleFn* secondScale;
};
struct WheelTable { unsigned char unk_00[0x4c]; SelectedFn* selected; };
static_assert(offsetof(StepStorage, wheelTable) == 0x4c);
static_assert(offsetof(StepStorage, settings) == 0xc8);
static_assert(offsetof(StepStorage, requiredFirst) == 0xd4);
static_assert(offsetof(StepStorage, requiredSecond) == 0xd8);
static_assert(offsetof(StepStorage, controls) == 0xdc);
static_assert(offsetof(StepStorage, settledTimer) == 0xf8);
static_assert(offsetof(StepStorage, sourceScale) == 0xfc);
static_assert(offsetof(StepStorage, frontMode) == 0x100);
static_assert(offsetof(StepStorage, rearMode) == 0x101);
static_assert(offsetof(StepStorage, wheels) == 0x180);
static_assert(sizeof(StepStorage) == sizeof(SuspensionSpline));
static_assert(offsetof(StepSettings, limit) == 0x70);
static_assert(offsetof(StepWheel, force) == 0x5c);
static_assert(offsetof(StepWheel, anchorZ) == 0x74);
static_assert(offsetof(StepWheel, mode) == 0xc4);
static_assert(offsetof(StepWheel, scaleBits) == 0xc8);
static_assert(offsetof(StepWheel, resetWord) == 0xe4);
static_assert(offsetof(StepControlTable, firstScale) == 0x1c);
static_assert(offsetof(StepControlTable, secondScale) == 0x24);
StepStorage& Storage(SuspensionSpline& owner) {
    return reinterpret_cast<StepStorage&>(owner);
}
template<class Table> Table& TableOf(void* object) {
    return **reinterpret_cast<Table* volatile*>(object);
}
using AliasWord = unsigned __attribute__((may_alias));
unsigned RawConstant(unsigned address) {
    return *reinterpret_cast<const volatile AliasWord*>(address);
}
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
StepWheel& Wheel(void* object) { return *static_cast<StepWheel*>(object); }
}  // namespace

void SuspensionSpline::SimulateStep(SuspensionStepArgument& step) {
    auto& storage = Storage(*this);
    if (storage.controls == nullptr || storage.requiredSecond == nullptr ||
        storage.requiredFirst == nullptr) {
        return;
    }
    ChassisState state;
    Chassis::PlaceCenterOfGravityEntry(this, 0.0f, 0.0f);
    const unsigned incoming = step.bits;
    Chassis::GatherStateEntry(this, __builtin_bit_cast(float, incoming), &state);
    ResetStepWheels();
    ConfigureStepControls();
    SolveWheelForces(state);
    for (unsigned index = 0; index < 4; ++index) {
        const unsigned freshStep = step.bits;
        void* const wheel = storage.wheels[index];
        math::SpendCounter(wheel, __builtin_bit_cast(float, freshStep));
    }
    AdvanceStepTimer(step);
    SuspensionStepContext context{state};
    ApplyStepAerodynamics(context);
}

void SuspensionSpline::ResetStepWheel(unsigned index) {
    auto& storage = Storage(*this);
    void* initialWheel;
    long double limit;
    // Capture the comparison operand before the alias-visible wheel writes.
    // The first native site reads it before its wheel pointer; the other three
    // sites read their wheel pointer first.
    if (index == 0) {
        limit = Constant(NFS_AT_INT(sharedFloatZero));
        initialWheel = storage.wheels[0];
    } else {
        initialWheel = storage.wheels[index];
        limit = Constant(index < 2 ? NFS_AT_INT(sharedFloatZero)
                                   : NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    StepWheel& wheel = Wheel(initialWheel);
    wheel.force.bits[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    wheel.force.bits[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    const unsigned z = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    wheel.resetWord = 0;
    wheel.force.bits[2] = z;

    // The native reloads the wheel after force/reset writes. Even/odd sites
    // read mode and wheel in opposite orders; neither may be hoisted above
    // these alias-visible publications.
    if ((index & 1u) == 0) {
        const unsigned char freshMode = index < 2 ? storage.frontMode : storage.rearMode;
        StepWheel& target = Wheel(storage.wheels[index]);
        target.mode = freshMode;
    } else {
        StepWheel& target = Wheel(storage.wheels[index]);
        const unsigned char freshMode = index < 2 ? storage.frontMode : storage.rearMode;
        target.mode = freshMode;
    }
    auto* const settings = static_cast<StepSettings*>(storage.settings);
    const long double value = settings->limit;
    if (value != limit) {
        StepWheel& target = Wheel(storage.wheels[index]);
        const unsigned source = storage.sourceScale.bits;
        target.scaleBits = source;
    }
}

void SuspensionSpline::ResetStepWheels() {
    // These are four ordered publications, not callbacks over a mutable count.
    ResetStepWheel(0);
    ResetStepWheel(1);
    ResetStepWheel(2);
    ResetStepWheel(3);
}

void SuspensionSpline::ConfigureStepControls() {
    auto& storage = Storage(*this);
    const long double zero = Constant(NFS_AT_INT(sharedFloatZero));
    void* controls = storage.controls;
    const long double scale = storage.sourceScale.value;
    TableOf<StepControlTable>(controls).brakeScale(controls, scale != zero ? 1.0f : 0.5f);
    const unsigned char front = storage.frontMode;
    const unsigned char rear = storage.rearMode;
    if (front == 0 && rear != 0) {
        controls = storage.controls;
        TableOf<StepControlTable>(controls).secondScale(controls, 1.0f);
        controls = storage.controls;
        TableOf<StepControlTable>(controls).firstScale(controls, 0.0f);
    } else {
        const float first = front != 0 && rear != 0 ? 1.0f : 0.0f;
        controls = storage.controls;
        TableOf<StepControlTable>(controls).firstScale(controls, first);
        controls = storage.controls;
        TableOf<StepControlTable>(controls).secondScale(controls, 0.0f);
    }
}

void SuspensionSpline::AdvanceStepTimer(SuspensionStepArgument& step) {
    auto& storage = Storage(*this);
    void* const wheelInterface = &storage.wheelTable;
    if (TableOf<WheelTable>(wheelInterface).selected(wheelInterface) != 0) {
        storage.settledTimer.bits = 0;
    } else {
        const long double freshStep = step.value;
        const long double previous = storage.settledTimer.value;
        storage.settledTimer.value = freshStep + previous;
    }
}

void SuspensionSpline::ApplyStepAerodynamics(SuspensionStepContext& context) {
    auto& storage = Storage(*this);
    const long double share = Constant(NFS_AT_INT(bss_00937800));
    const long double zero = Constant(NFS_AT_INT(sharedFloatZero));
    if (share > zero) {
        StepWheel& rear = Wheel(storage.wheels[2]);
        const unsigned rearZ = rear.anchorZ.bits;
        StepWheel& front = Wheel(storage.wheels[0]);
        const unsigned frontZ = front.anchorZ.bits;
        const unsigned freshShare = RawConstant(NFS_AT_INT(bss_00937800));
        Chassis::ApplyAerodynamicsEntry(this, &context.state, 0.0f,
            __builtin_bit_cast(float, freshShare), __builtin_bit_cast(float, frontZ),
            __builtin_bit_cast(float, rearZ), nullptr);
    }
}
}  // namespace nfs::car
