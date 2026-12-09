#include "game/car/suspension/chassis.h"
#if defined(__i386__)
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/suspension/chassis_state.h"
#include "game/math/legacy/rawmath.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#endif
#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/chassis_native_interfaces.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/transforms/transform.h"
#include "game/math/legacy/rawmath.h"
#include <bit>
#include <cstdint>
namespace nfs::car {
struct ChassisStateContext {
    ChassisStateArguments& arguments;
    ChassisState& state;
    void* body;
};
namespace {
using ObjectFn = void* NFS_THISCALL(void*);
using WordFn = unsigned NFS_THISCALL(void*);
using ShortFn = unsigned short NFS_THISCALL(void*);
using TestFn = bool NFS_THISCALL(void*);
using WideFn = math::Calculation NFS_THISCALL(void*);
using IntFn = int NFS_THISCALL(void*);
using VectorFn = const unsigned* NFS_THISCALL(void*);
using IntoFn = const unsigned* NFS_THISCALL(void*, void*);
using FillFn = void NFS_THISCALL(void*, void*);
using TurnFn = void NFS_THISCALL(void*, void*, int);
using ContactFn = int NFS_THISCALL(void*, unsigned);
#if defined(__i386__)
struct OwnerTable { unsigned char unk_00[0x54]; ObjectFn* body; };
struct BodyTable {
    unsigned char unk_00[0x18];
    WideFn* amount;
    unsigned char unk_1c[4];
    VectorFn* position;
    VectorFn* firstAxis;
    VectorFn* secondAxis;
    unsigned char unk_2c[0x14];
    FillFn* fill;
    unsigned char unk_44[4];
    IntoFn* vector;
    unsigned char unk_4c[8];
    WordFn* word;
    unsigned char unk_58[0x4c];
    TurnFn* turn;
};
struct ActuatorTable {
    unsigned char unk_00[0x3c];
    VectorFn* driveVector;
    unsigned char unk_40[0x30];
    VectorFn* stateVector;
};
struct ControlsTable { unsigned char unk_00[8]; ObjectFn* input; };
struct ChassisTable {
    unsigned char unk_00[0x20];
    TestFn* controlFlag;
    unsigned char unk_24[0xc];
    ShortFn* code;
    unsigned char unk_34[0x24];
    ShortFn* mode;
    unsigned char unk_5c[0x20];
    TestFn* stopped;
};
struct WheelTable {
    unsigned char unk_00[8];
    WordFn* count;
    unsigned char unk_0c[0x40];
    IntFn* selected;
};
struct OptionalAmountTable { unsigned char unk_00[0x28]; WideFn* amount; };
struct OptionalCodeTable { unsigned char unk_00[4]; ShortFn* code; };
struct OptionalScaleTable { unsigned char unk_00[4]; WideFn* scale; };
struct OptionalStopTable { unsigned char unk_00[4]; TestFn* stopped; };
struct ContactTable { unsigned char unk_00[4]; ContactFn* state; };
static_assert(offsetof(BodyTable, amount) == 0x18);
static_assert(offsetof(BodyTable, position) == 0x20);
static_assert(offsetof(BodyTable, fill) == 0x40);
static_assert(offsetof(BodyTable, vector) == 0x48);
static_assert(offsetof(BodyTable, word) == 0x54);
static_assert(offsetof(BodyTable, turn) == 0xa4);
static_assert(offsetof(ActuatorTable, driveVector) == 0x3c);
static_assert(offsetof(ActuatorTable, stateVector) == 0x70);
static_assert(offsetof(ChassisTable, stopped) == 0x7c);
static_assert(offsetof(WheelTable, selected) == 0x4c);
#else
using OwnerTable = ChassisNativeOwnerTable;
using BodyTable = ChassisNativeBodyTable;
using ActuatorTable = ChassisNativeActuatorTable;
using ControlsTable = ChassisNativeControlsTable;
using ChassisTable = ChassisNativeVehicleTable;
using WheelTable = ChassisNativeWheelTable;
using OptionalAmountTable = ChassisNativeOptionalAmountTable;
using OptionalCodeTable = ChassisNativeOptionalCodeTable;
using OptionalScaleTable = ChassisNativeOptionalScaleTable;
using OptionalStopTable = ChassisNativeOptionalStopTable;
using ContactTable = ChassisNativeContactTable;
#endif
struct __attribute__((may_alias)) ControlInput {
    unsigned unk_00;
    ChassisStateScalar steering;
    unsigned char unk_08[0xc];
    ChassisStateScalar throttle;
    ChassisStateScalar brake;
    ChassisStateScalar stop;
};
static_assert(offsetof(ControlInput, throttle) == 0x14);
static_assert(offsetof(ControlInput, stop) == 0x1c);
template<class Table> Table& TableOf(void* object) {
    return **reinterpret_cast<Table* volatile*>(object);
}
using AliasWord = unsigned __attribute__((may_alias));
const volatile AliasWord* Words(const void* source) {
    return static_cast<const volatile AliasWord*>(source);
}
void CopyVector(ChassisStateVector& target, const void* source) {
    const auto* words = Words(source);
    target.bits[0] = words[0];
    target.bits[1] = words[1];
    target.bits[2] = words[2];
}
void SnapshotPosition(ChassisStateVector& target, const void* source) {
    const auto* words = Words(source);
    const unsigned x = words[0];
    const unsigned y = words[1];
    const unsigned z = words[2];
    target.bits[0] = x;
    target.bits[1] = y;
    target.bits[2] = z;
}
const volatile float& One() {
#if defined(__x86_64__)
    static constexpr float value = 1;
    return value;
#else
    return *reinterpret_cast<const volatile float*>(NFS_AT_INT(sharedUnitAndBaseInterface));
#endif
}
const volatile float& Zero() {
#if defined(__x86_64__)
    static constexpr float value = 0;
    return value;
#else
    return *reinterpret_cast<const volatile float*>(NFS_AT_INT(sharedFloatZero));
#endif
}
const volatile float& MinusOne() {
#if defined(__x86_64__)
    static constexpr float value = -1;
    return value;
#else
    return *reinterpret_cast<const volatile float*>(NFS_AT_INT(sharedVehicleAndMathNegativeOne));
#endif
}
// Keep FLD before reading the second actual formal, including an sNaN step.
math::Calculation LoadStep(const ChassisStateArguments& arguments) {
#if defined(__x86_64__)
    const volatile math::Calculation value = arguments.first.value;
    return value;
#else
    math::Calculation result;
    asm volatile("flds %1" : "=t"(result) : "m"(arguments.first.value) : "memory");
    return result;
#endif
}
// Native69D61F..638 loads all Z/Y/X before the actual dt word is overwritten.
// The one F32 rounding precedes SquareRootRaw; products and sums stay wide.
void PublishSquaredSpeed(ChassisStateArguments& arguments, const ChassisState& state) {
#if defined(__i386__)
    asm volatile("flds %3\n\tflds %2\n\tflds %1\n\t"
                 "fld %%st(0)\n\tfmul %%st(1),%%st\n\t"
                 "fld %%st(2)\n\tfmul %%st(3),%%st\n\tfaddp %%st,%%st(1)\n\t"
                 "fld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp %%st,%%st(1)\n\t"
                 "fstps %0\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)"
                 : "=m"(arguments.first.value)
                 : "m"(state.worldAxisX.value[0]), "m"(state.worldAxisX.value[1]),
                   "m"(state.worldAxisX.value[2])
                 : "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)");
#else
    math::WithPrecision([&]<class Real>() {
        const Real z = state.worldAxisX.value[2], y = state.worldAxisX.value[1], x = state.worldAxisX.value[0];
        arguments.first.value = (x*x + y*y) + z*z;
    });
#endif
}
math::Calculation ClampControl(ChassisStateScalar& actual, const volatile float& floor) {
    const math::Calculation compared = actual.value;
    const math::Calculation ceiling = One();
    if (!(compared < ceiling)) {
        return One();
    }
    const math::Calculation held = actual.value;
    const math::Calculation lower = floor;
    const math::Calculation repeated = actual.value;
    if (lower > repeated) {
        return floor;
    }
    return held;
}
void* MutableVector(ChassisStateVector& vector) { return &vector; }
}  // namespace

void Chassis::GatherState(ChassisStateArguments& arguments) {
    void* const owner = static_cast<volatile Chassis*>(this)->field_34;
    void* const body = TableOf<OwnerTable>(owner).body(owner);
    const math::Calculation step = LoadStep(arguments);
    ChassisState* const state = arguments.state;
    state->step.value = step;
    state->controlFlags = 0;
    ChassisStateContext context{arguments, *state, body};
    GatherBodyState(context);
    GatherControlState(context);
    GatherOptionalState(context);
    GatherContactState(context);
}

void Chassis::GatherBodyState(ChassisStateContext& context) {
    auto& state = context.state;
    auto& arguments = context.arguments;
    void* const body = context.body;
#if defined(__i386__)
    state.bodyWord = TableOf<BodyTable>(body).word(body);
#else
    state.bodyWorld = TableOf<BodyTable>(body).world(body);
#endif
    void* actuator = static_cast<volatile Chassis*>(this)->field_54;
    CopyVector(state.actuatorVector, TableOf<ActuatorTable>(actuator).stateVector(actuator));
    unsigned scratch[3];
    CopyVector(state.bodyVector, TableOf<BodyTable>(body).vector(body, scratch));
    TableOf<BodyTable>(body).fill(body, &state);
    SnapshotPosition(state.position, TableOf<BodyTable>(body).position(body));
    state.positionW.bits = 0x3f800000u;
    const unsigned* const first = TableOf<BodyTable>(body).firstAxis(body);
    CopyVector(state.dampingAxisX, first);
    CopyVector(state.worldAxisX, first);
    TableOf<BodyTable>(body).turn(body, MutableVector(state.dampingAxisX), 0);
    const unsigned* const second = TableOf<BodyTable>(body).secondAxis(body);
    arguments.first.bits = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(second));
    CopyVector(state.residualMotion, second);
#if defined(__i386__)
    const void* const repeated = reinterpret_cast<const void*>(arguments.first.bits);
#else
    const void* const repeated = second;
#endif
    CopyVector(state.dampingAxisY, repeated);
    TableOf<BodyTable>(body).turn(body, MutableVector(state.dampingAxisY), 0);

    PublishSquaredSpeed(arguments, state);
    const unsigned square = arguments.first.bits;
    state.speed.value = math::SquareRootRaw(__builtin_bit_cast(float, square));
    const math::Calculation axisZ = state.dampingAxisX.value[2];
    const math::Calculation one = One();
    if (axisZ < one) {
        state.heading.bits = 0;
    } else {
        const unsigned z = state.dampingAxisX.bits[2];
        const unsigned x = state.dampingAxisX.bits[0];
        arguments.first.bits = z;
        arguments.secondBits = x;
        state.heading.value = math::TableAngleScrubbed(
            __builtin_bit_cast(float, x), __builtin_bit_cast(float, z));
    }
}

void Chassis::GatherControlState(ChassisStateContext& context) {
    auto& state = context.state;
    auto& actual = context.arguments.first;
    void* const controls = static_cast<volatile Chassis*>(this)->field_58;
    auto* const input = static_cast<ControlInput*>(TableOf<ControlsTable>(controls).input(controls));
    actual.bits = input->throttle.bits;
    state.throttle.value = ClampControl(actual, Zero());
    actual.bits = input->brake.bits;
    state.brake.value = ClampControl(actual, Zero());
    state.stopInput.bits = input->stop.bits;
    actual.bits = input->steering.bits;
    state.steering.value = ClampControl(actual, MinusOne());

    void* const actuator = static_cast<volatile Chassis*>(this)->field_54;
    CopyVector(state.driveVector, TableOf<ActuatorTable>(actuator).driveVector(actuator));
    void* const wheels =
#if defined(__i386__)
        &field_4c;
#else
        nativeWheelList;
#endif
    actual.integer = TableOf<WheelTable>(wheels).selected(wheels);
    state.selectedWheelFraction.value =
        static_cast<math::Calculation>(actual.integer) * 0.25f;
    state.bodyAmount.value = TableOf<BodyTable>(context.body).amount(context.body);
    void* chassis = static_cast<volatile Chassis*>(this)->field_48;
    state.chassisCode = TableOf<ChassisTable>(chassis).code(chassis);
    chassis = static_cast<volatile Chassis*>(this)->field_48;
    state.chassisMode = TableOf<ChassisTable>(chassis).mode(chassis);
    chassis = static_cast<volatile Chassis*>(this)->field_48;
    if (TableOf<ChassisTable>(chassis).controlFlag(chassis)) {
        state.controlFlags = state.controlFlags | 1u;
    }
}

void Chassis::GatherOptionalState(ChassisStateContext& context) {
    auto& state = context.state;
    void* const amount = static_cast<volatile Chassis*>(this)->field_5c;
    if (amount != nullptr) {
        state.optionalAmount.value = TableOf<OptionalAmountTable>(amount).amount(amount);
    } else {
        state.optionalAmount.bits = 0x3f800000u;
    }
    void* const code = static_cast<volatile Chassis*>(this)->field_60;
    if (code != nullptr) {
        state.optionalCode = TableOf<OptionalCodeTable>(code).code(code);
    } else {
        state.optionalCode = 1;
    }
    void* const scale = static_cast<volatile Chassis*>(this)->field_64;
    if (scale != nullptr) {
        state.optionalScale.value = TableOf<OptionalScaleTable>(scale).scale(scale);
    } else {
        state.optionalScale.bits = 0x3f800000u;
    }
    void* const hold = static_cast<volatile Chassis*>(this)->field_68;
    bool stop = hold != nullptr && TableOf<OptionalStopTable>(hold).stopped(hold);
    if (!stop) {
        void* const chassis = static_cast<volatile Chassis*>(this)->field_48;
        stop = TableOf<ChassisTable>(chassis).stopped(chassis);
    }
    if (stop) {
        state.brake.bits = 0x3f800000u;
        state.throttle.bits = 0;
        state.stopInput.bits = 0x3f800000u;
    }
    math::TransformVector_401670(&state.driveVector, &state, &state.transformedDrive);
}

void Chassis::GatherContactState(ChassisStateContext& context) {
    auto& state = context.state;
    state.contactMask = 0;
    if (static_cast<volatile Chassis*>(this)->field_6c != nullptr) {
        void* const wheels =
#if defined(__i386__)
        &field_4c;
#else
        nativeWheelList;
#endif
        const unsigned count = TableOf<WheelTable>(wheels).count(wheels);
        for (unsigned index = 0; index < count; ++index) {
            void* const contacts = static_cast<volatile Chassis*>(this)->field_6c;
            if (TableOf<ContactTable>(contacts).state(contacts, index) == 2) {
                const auto bit = static_cast<unsigned short>(1u << (index & 31u));
                state.contactMask = static_cast<unsigned short>(state.contactMask | bit);
            }
        }
    }
    void* const chassis = static_cast<volatile Chassis*>(this)->field_48;
    if (TableOf<ChassisTable>(chassis).stopped(chassis)) {
        state.controlFlags = state.controlFlags | 2u;
    }
}
}  // namespace nfs::car
