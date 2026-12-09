#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/suspension/chassis_rest.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"
#endif
#include "game/car/suspension/chassis_rest.h"
#include "game/car/suspension/chassis_native_interfaces.h"
#include "game/math/legacy/lengthof.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/transforms/transform.h"
#include <bit>

namespace nfs::car {
struct ChassisRestContext {
    ChassisRestArgument& argument;
    ChassisRestState& state;
    void* body;
};
namespace {
using ObjectFn = void* NFS_THISCALL(void*);
using CountFn = unsigned NFS_THISCALL(void*);
using TestFn = bool NFS_THISCALL(void*);
using AmountFn = void NFS_THISCALL(void*, float);
using WheelFn = void NFS_THISCALL(void*, unsigned, int);
using VectorFn = const unsigned* NFS_THISCALL(void*);
using TurnFn = void NFS_THISCALL(void*, float*, int);
using PairFn = void NFS_THISCALL(void*, const float*, const float*);
using OneFn = void NFS_THISCALL(void*, const float*);
#if defined(__i386__)
struct OwnerTable { unsigned char unk_00[0x54]; ObjectFn* body; };
struct WheelTable {
    unsigned char unk_00[8];
    CountFn* count;
    unsigned char unk_0c[0x40];
    CountFn* selected;
    unsigned char unk_50[4];
    WheelFn* hold;
};
struct ActuatorTable {
    unsigned char unk_00[0x14];
    AmountFn* amount;
    unsigned char unk_18[0x28];
    TestFn* blocksRest;
    unsigned char unk_44[0x48];
    VectorFn* firstVector;
    VectorFn* secondVector;
};
struct BodyTable {
    unsigned char unk_00[0x60];
    OneFn* applyAxisX;
    OneFn* applyAxisY;
    unsigned char unk_68[0x1c];
    PairFn* applyPair;
    unsigned char unk_88[0x1c];
    TurnFn* turn;
};

static_assert(offsetof(OwnerTable, body) == 0x54);
static_assert(offsetof(WheelTable, count) == 8);
static_assert(offsetof(WheelTable, selected) == 0x4c);
static_assert(offsetof(WheelTable, hold) == 0x54);
static_assert(offsetof(ActuatorTable, amount) == 0x14);
static_assert(offsetof(ActuatorTable, blocksRest) == 0x40);
static_assert(offsetof(ActuatorTable, firstVector) == 0x8c);
static_assert(offsetof(ActuatorTable, secondVector) == 0x90);
static_assert(offsetof(BodyTable, applyAxisX) == 0x60);
static_assert(offsetof(BodyTable, applyAxisY) == 0x64);
static_assert(offsetof(BodyTable, applyPair) == 0x84);
static_assert(offsetof(BodyTable, turn) == 0xa4);
#else
using OwnerTable = ChassisNativeOwnerTable;
using WheelTable = ChassisNativeWheelTable;
using ActuatorTable = ChassisNativeActuatorTable;
using BodyTable = ChassisNativeBodyTable;
#endif
template<class Table> Table& TableOf(void* object) {
    return **reinterpret_cast<Table* volatile*>(object);
}
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float sharedGeneralHalfValue() {
#if defined(__i386__)
    return Constant(NFS_AT_INT(sharedGeneralHalf));
#else
    return std::bit_cast<float>(0x3f000000u);
#endif
}
float sharedFloatZeroValue() {
#if defined(__i386__)
    return Constant(NFS_AT_INT(sharedFloatZero));
#else
    return std::bit_cast<float>(0x0u);
#endif
}
float sharedFloatQuarterValue() {
#if defined(__i386__)
    return Constant(NFS_AT_INT(sharedFloatQuarter));
#else
    return std::bit_cast<float>(0x3e800000u);
#endif
}
float sharedVehicleAndMathEpsilonValue() {
#if defined(__i386__)
    return Constant(NFS_AT_INT(sharedVehicleAndMathEpsilon));
#else
    return std::bit_cast<float>(0x358637bdu);
#endif
}
float sharedUnitAndBaseInterfaceValue() {
#if defined(__i386__)
    return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
#else
    return std::bit_cast<float>(0x3f800000u);
#endif
}
using AliasWord = unsigned __attribute__((may_alias));
union Vector { float values[3]; unsigned words[3]; };
Vector CopyVector(const void* source) {
    const auto* words = static_cast<const volatile AliasWord*>(source);
    Vector result;
    result.words[0] = words[0];
    result.words[1] = words[1];
    result.words[2] = words[2];
    return result;
}

// Native69D260..27D loads Z/Y/X before publishing X²+Y²+Z² into S+4.
// The held state pointer remains valid after the actual incoming word changes.
void PublishSquaredMotion(ChassisRestArgument& argument,
                          const ChassisRestState& state) {
#if defined(__i386__)
    asm volatile("flds %3\n\tflds %2\n\tflds %1\n\t"
                 "fld %%st(0)\n\tfmul %%st(1),%%st\n\t"
                 "fld %%st(2)\n\tfmul %%st(3),%%st\n\tfaddp %%st,%%st(1)\n\t"
                 "fld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp %%st,%%st(1)\n\t"
                 "fstps %0\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)"
                 : "=m"(argument.squaredMotion)
                 : "m"(state.residualMotion[0]), "m"(state.residualMotion[1]),
                   "m"(state.residualMotion[2])
                 : "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)");
#else
    math::WithPrecision([&]<class Real>() {
        const Real z=state.residualMotion[2], y=state.residualMotion[1], x=state.residualMotion[0];
        argument.squaredMotion = (x*x + y*y) + z*z;
    });
#endif
}
struct DampingVectors { Vector axisX, axisY, first, second; };
// Keep the shared wide (1-speed), with FCHS before each final F32 store.
void ScaleDampingVectors(DampingVectors& vectors, const ChassisRestState& state) {
#if defined(__i386__)
    asm volatile("flds %0\n\tfmuls %4\n\tfstps %0\n\t"
                 "flds %1\n\tfmuls %4\n\tfstps %1\n\t"
                 "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tfsubs %4\n\t"
                 "flds %2\n\tfmul %%st(1),%%st\n\tfchs\n\tfstps %2\n\t"
                 "fmuls %3\n\tfchs\n\tfstps %3"
                 : "+m"(vectors.axisX.values[0]), "+m"(vectors.axisY.values[1]),
                   "+m"(vectors.first.values[0]), "+m"(vectors.second.values[1])
                 : "m"(state.speed) : "memory", "st", "st(1)");
#else
    math::WithPrecision([&]<class Real>() {
        vectors.axisX.values[0] = Real(vectors.axisX.values[0]) * state.speed;
        vectors.axisY.values[1] = Real(vectors.axisY.values[1]) * state.speed;
        const Real remainder=Real(1) - state.speed;
        vectors.first.values[0] = -(Real(vectors.first.values[0]) * remainder);
        vectors.second.values[1] = -(remainder * vectors.second.values[1]);
    });
#endif
}
}  // namespace

int Chassis::StabilizeAtRest(ChassisRestArgument& argument) {
    ChassisRestState* const state = argument.state;
    if ((static_cast<const volatile ChassisRestState*>(state)->controlFlags & 1u) != 0) {
        return 0;
    }
    void* const owner = static_cast<volatile Chassis*>(this)->field_34;
    void* const body = TableOf<OwnerTable>(owner).body(owner);
    ChassisRestContext context{argument, *state, body};
    if (TryHoldRestingWheels(context)) {
        return 1;
    }
    if (!CanApplyRestDamping(context)) {
        return 0;
    }
    ApplyRestDamping(context);
    return 2;
}

bool Chassis::TryHoldRestingWheels(ChassisRestContext& context) {
    return math::WithPrecision([&]<class Real>() -> bool {
        const auto& state = static_cast<const volatile ChassisRestState&>(context.state);
        if (!(state.speed < sharedGeneralHalfValue())) {
            return false;
        }
        void* const wheels =
#if defined(__i386__)
            &field_4c;
#else
            nativeWheelList;
#endif
        const unsigned selected = TableOf<WheelTable>(wheels).selected(wheels);
        if (selected != TableOf<WheelTable>(wheels).count(wheels)) {
            return false;
        }
        const Real input = state.unk_7c;
        if (!(input + state.unk_5c > sharedFloatZeroValue()) ||
            !(state.throttle == sharedFloatZeroValue())) {
            return false;
        }
        const Real motion = math::LengthOf_410180(context.state.residualMotion);
        if (!(motion < sharedFloatQuarterValue())) {
            return false;
        }
        void* actuator = static_cast<volatile Chassis*>(this)->field_54;
        if (TableOf<ActuatorTable>(actuator).blocksRest(actuator)) {
            return false;
        }
        const Real speed = state.speed;
        actuator = static_cast<volatile Chassis*>(this)->field_54;
        float amount;
        if (speed < sharedVehicleAndMathEpsilonValue()) {
            amount = std::bit_cast<float>(0x3f800000u);
        } else {
            amount = static_cast<Real>(sharedUnitAndBaseInterfaceValue()) - state.speed;
        }
        TableOf<ActuatorTable>(actuator).amount(actuator, amount);
        for (unsigned index = 0; index < TableOf<WheelTable>(wheels).count(wheels); ++index) {
            TableOf<WheelTable>(wheels).hold(wheels, index, 0);
        }
        return true;
    });
}

bool Chassis::CanApplyRestDamping(ChassisRestContext& context) {
    return math::WithPrecision([&]<class Real>() -> bool {
        const auto& state = static_cast<const volatile ChassisRestState&>(context.state);
        if (!(state.speed < sharedUnitAndBaseInterfaceValue())) {
            return false;
        }
        PublishSquaredMotion(context.argument, context.state);
        const float squaredMotion = std::bit_cast<float>(context.argument.bits);
        const Real motion = math::SquareRootRaw(squaredMotion);
        if (!(motion < sharedFloatQuarterValue())) {
            return false;
        }
        return state.throttle <= sharedFloatZeroValue();
    });
}

void Chassis::ApplyRestDamping(ChassisRestContext& context) {
    DampingVectors vectors;
    vectors.axisX = CopyVector(context.state.dampingAxisX);
    vectors.axisY = CopyVector(context.state.dampingAxisY);
    void* actuator = static_cast<volatile Chassis*>(this)->field_54;
    vectors.first = CopyVector(TableOf<ActuatorTable>(actuator).firstVector(actuator));
    actuator = static_cast<volatile Chassis*>(this)->field_54;
    vectors.second = CopyVector(TableOf<ActuatorTable>(actuator).secondVector(actuator));
    TableOf<BodyTable>(context.body).turn(context.body, vectors.first.values, 0);
    TableOf<BodyTable>(context.body).turn(context.body, vectors.second.values, 0);
    ScaleDampingVectors(vectors, context.state);
    math::TransformVector_401670(vectors.axisX.values, &context.state, vectors.axisX.values);
    math::TransformVector_401670(vectors.axisY.values, &context.state, vectors.axisY.values);
    math::TransformVector_401670(vectors.second.values, &context.state, vectors.second.values);
    math::TransformVector_401670(vectors.first.values, &context.state, vectors.first.values);
    TableOf<BodyTable>(context.body).applyPair(
        context.body, vectors.first.values, vectors.second.values);
    TableOf<BodyTable>(context.body).applyAxisX(context.body, vectors.axisX.values);
    TableOf<BodyTable>(context.body).applyAxisY(context.body, vectors.axisY.values);
}
}  // namespace nfs::car
