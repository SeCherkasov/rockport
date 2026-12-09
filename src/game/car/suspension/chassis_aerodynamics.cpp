#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/math/scalar/power.h"
#include "core/original_data/location.h"
#include "game/car/suspension/chassis_aerodynamics.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#endif
#include "game/car/suspension/chassis_aerodynamics.h"
#include "game/car/suspension/chassis_native_interfaces.h"
#include "game/math/scalar/power.h"
#include "game/math/transforms/transform.h"
#include <bit>
#if defined(__i386__)
namespace nfs::math { template<unsigned Pointer,unsigned Offset,auto Scale> float ScaleByIndirectField(void*,float); }
#endif

namespace nfs::car {
struct AerodynamicContext {
    AerodynamicArguments& arguments;
    const AerodynamicState& state;
    const AerodynamicTuning* tuning;
    void* body;
    float dragShare;
};
namespace {
using AliasWord = unsigned __attribute__((may_alias));
unsigned RawWord(const float* value) {
    return *reinterpret_cast<const volatile AliasWord*>(value);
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
float sharedUnitAndBaseInterfaceValue() {
#if defined(__i386__)
    return Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
#else
    return std::bit_cast<float>(0x3f800000u);
#endif
}
float sharedGeometryEpsilonValue() {
#if defined(__i386__)
    return Constant(NFS_AT_INT(sharedGeometryEpsilon));
#else
    return std::bit_cast<float>(0x38d1b717u);
#endif
}
float sharedFloat0p8Value() {
#if defined(__i386__)
    return Constant(NFS_AT_INT(sharedFloat0p8));
#else
    return std::bit_cast<float>(0x3f4ccccdu);
#endif
}
float earlySharedFloat0p01Value() {
#if defined(__i386__)
    return Constant(NFS_AT_INT(earlySharedFloat0p01));
#else
    return std::bit_cast<float>(0x3c23d70au);
#endif
}
float facingPowerValue(const Chassis& chassis) {
#if defined(__i386__)
    return Constant(NFS_AT_INT(data_008F89D0));
#else
    return chassis.aerodynamicGlobals->facingPower;
#endif
}
float minimumFacingValue(const Chassis& chassis) {
#if defined(__i386__)
    return Constant(NFS_AT_INT(data_008F89D4));
#else
    return chassis.aerodynamicGlobals->minimumFacing;
#endif
}
float offThrottleDragValue(const Chassis& chassis) {
#if defined(__i386__)
    return Constant(NFS_AT_INT(data_008F89D8));
#else
    return chassis.aerodynamicGlobals->offThrottleDrag;
#endif
}
float offThrottleHeightValue(const Chassis& chassis) {
#if defined(__i386__)
    return Constant(NFS_AT_INT(data_008F89DC));
#else
    return chassis.aerodynamicGlobals->offThrottleHeight;
#endif
}

// Native68DB8B negates the wide result before its sole F32 publication.
void StoreNegatedForce(float& target, math::Calculation value) {
#if defined(__i386__)
    asm volatile("fchs\n\tfstps %0"
                 : "=m"(target) : "t"(value) : "st");
#else
    target = -value;
#endif
}

struct __attribute__((may_alias)) AeroAttributes {
    unsigned char unk_00[0x5c];
    float applicationZPercent;
    unsigned char unk_60[0x10];
    float drag;
};
static_assert(offsetof(AeroAttributes, applicationZPercent) == 0x5c);
static_assert(offsetof(AeroAttributes, drag) == 0x70);
const volatile AeroAttributes& Attributes(const Chassis& chassis) {
    auto* pointer = static_cast<const volatile Chassis*>(&chassis)->field_78;
    return *static_cast<const volatile AeroAttributes*>(pointer);
}
#if defined(__i386__)
using BodyFn = void* NFS_THISCALL(void*);
using ForceFn = void NFS_THISCALL(void*, const float*, const float*);
struct OwnerTable { unsigned char unk_00[0x54]; BodyFn* body; };
struct BodyTable { unsigned char unk_00[0x88]; ForceFn* applyForce; };
static_assert(offsetof(OwnerTable, body) == 0x54);
static_assert(offsetof(BodyTable, applyForce) == 0x88);
#else
using OwnerTable=ChassisNativeOwnerTable;
using BodyTable=ChassisNativeBodyTable;
#endif
void* ResolveBody(Chassis& chassis) {
    void* const owner = static_cast<volatile Chassis*>(&chassis)->field_34;
    auto* table = *reinterpret_cast<OwnerTable* volatile*>(owner);
    return table->body(owner);
}
void ApplyForce(void* body, const float* force, const float* point) {
    auto* table = *reinterpret_cast<BodyTable* volatile*>(body);
    table->applyForce(body, force, point);
}
float DownforceScale(Chassis& chassis, float speed) {
#if defined(__i386__)
    return math::ScaleByIndirectField<0x8u, 0x68u, NFS_COPY_LOCATION(sharedFloat2000)>(
        reinterpret_cast<unsigned char*>(&chassis) + 0x70, speed);
#else
    return math::WithPrecision([&]<class Real>() {
            auto* attributes = static_cast<const volatile ChassisAerodynamicAttributes*>(
                static_cast<const volatile Chassis*>(&chassis)->field_78);
            const Real scaled=Real(speed) * attributes->downforce;
            return static_cast<float>(scaled * Real(2000));
        });
#endif
}
union Vector {
    float values[3];
    unsigned words[3];
};
Vector CenterOfGravity(const AerodynamicState& state) {
    Vector point;
    point.words[0] = RawWord(&state.centerOfGravity[0]);
    point.words[1] = RawWord(&state.centerOfGravity[1]);
    point.words[2] = RawWord(&state.centerOfGravity[2]);
    return point;
}

}  // namespace

void Chassis::ApplyAerodynamics(AerodynamicArguments& arguments) {
    void* const body = ResolveBody(*this);
    const float dragShare = arguments.dragShare;
    const bool hasDrag = dragShare > sharedFloatZeroValue();
    const AerodynamicTuning* const tuning = arguments.tuning;
    const AerodynamicState* const state = arguments.state;
    AerodynamicContext context{arguments, *state, tuning, body, dragShare};
    if (hasDrag) {
        ApplyAerodynamicDrag(context);
    }
    // The drag force callback may change this original argument cell.
    if (arguments.aeroShare > sharedFloatZeroValue()) {
        ApplyAerodynamicDownforce(context);
    }
}

void Chassis::ApplyAerodynamicDrag(AerodynamicContext& context) {
    return math::WithPrecision([&]<class Real>() {
        const auto& state = static_cast<const volatile AerodynamicState&>(context.state);
        auto& arguments = context.arguments;
        const Real offThrottle =
            sharedUnitAndBaseInterfaceValue() - static_cast<Real>(state.throttle);
        Real drag = static_cast<Real>(Attributes(*this).drag) * state.speed * context.dragShare *
            ((static_cast<Real>(offThrottleDragValue(*this)) -
              sharedUnitAndBaseInterfaceValue()) * offThrottle +
             sharedUnitAndBaseInterfaceValue());
        if (context.tuning != nullptr) {
            drag *= static_cast<Real>(static_cast<const volatile AerodynamicTuning*>(context.tuning)->scale) *
                        sharedFloatQuarterValue() +
                    sharedUnitAndBaseInterfaceValue();
        }
        const Real negatedWide = -drag;
        const Real velocityX = state.velocity[0];
        const unsigned velocityY = RawWord(&context.state.velocity[1]);
        const unsigned velocityZ = RawWord(&context.state.velocity[2]);
        const unsigned centerX = RawWord(&context.state.centerOfGravity[0]);
        // Native FST reuses original drag formal and keeps the wide scale for X.
        arguments.dragShare = negatedWide;
        const unsigned centerY = RawWord(&context.state.centerOfGravity[1]);
        const unsigned centerZ = RawWord(&context.state.centerOfGravity[2]);
        float force[3];
        force[0] = negatedWide * velocityX;
        force[1] = static_cast<Real>(std::bit_cast<float>(velocityY)) * arguments.dragShare;
        force[2] = static_cast<Real>(std::bit_cast<float>(velocityZ)) * arguments.dragShare;
        Vector point;
        point.words[0] = centerX;
        point.words[1] = centerY;
        point.words[2] = centerZ;
        if (state.groundContact >= sharedGeneralHalfValue()) {
            point.values[1] = offThrottle * offThrottleHeightValue(*this) +
                              point.values[1];
        }
        math::TransformPoint(point.values, &context.state, point.values);
        ApplyForce(context.body, force, point.values);
    });
}

void Chassis::ApplyAerodynamicDownforce(AerodynamicContext& context) {
    return math::WithPrecision([&]<class Real>() {
        const auto& state = static_cast<const volatile AerodynamicState&>(context.state);
        auto& arguments = context.arguments;
        const float bodyUp = state.matrix[5];
        arguments.upright = bodyUp > sharedFloatZeroValue()
                                ? bodyUp : sharedFloatZeroValue();
        if (state.groundContact >= sharedGeneralHalfValue()) {
            arguments.uprightBits = 0x3f800000;
        }

        // The forward vector is held before the speed branch; dot operands below
        // are fresh after the possible inverse publication into the drag formal.
        Real alongX = state.matrix[8];
        Real alongY = state.matrix[9];
        Real alongZ = state.matrix[10];
        if (state.speed > sharedGeometryEpsilonValue()) {
            const unsigned velocityY = RawWord(&context.state.velocity[1]);
            const unsigned velocityZ = RawWord(&context.state.velocity[2]);
            const Real velocityX = state.velocity[0];
            const Real inverseWide =
                static_cast<Real>(sharedUnitAndBaseInterfaceValue()) / state.speed;
            arguments.dragShare = inverseWide;
            alongX = velocityX * inverseWide;
            alongY = static_cast<Real>(std::bit_cast<float>(velocityY)) * arguments.dragShare;
            alongZ = static_cast<Real>(std::bit_cast<float>(velocityZ)) * arguments.dragShare;
        }
        const Real facing =
            (alongZ * state.matrix[10] + alongY * state.matrix[9]) +
             alongX * state.matrix[8];
        if (facing > sharedFloatZeroValue()) {
            arguments.dragShare = facing;
        } else {
            arguments.dragBits = 0;
        }
        const math::Calculation raised = math::PowerOfFloats(static_cast<float>(arguments.dragShare),
                                                facingPowerValue(*this));
        if (minimumFacingValue(*this) > raised) {
            arguments.dragShare = minimumFacingValue(*this);
        } else {
            arguments.dragShare = raised;
        }

        const Real scaled = DownforceScale(*this, state.speed);
        const float fallOff = arguments.dragShare;
        const float upright = arguments.upright;
        const float share = arguments.aeroShare;
        Real downforce = scaled * fallOff * upright * share;
        if (state.groundContact == sharedFloatZeroValue()) {
            downforce *= sharedFloat0p8Value();
        }
        if (context.tuning != nullptr) {
            downforce *= static_cast<Real>(static_cast<const volatile AerodynamicTuning*>(context.tuning)->scale) *
                             sharedFloatQuarterValue() +
                         sharedUnitAndBaseInterfaceValue();
        }
        if (!(downforce > sharedFloatZeroValue())) {
            return;
        }
        Vector point = CenterOfGravity(context.state);
        if (state.groundContact != sharedFloatZeroValue()) {
            const Real application =
                static_cast<Real>(Attributes(*this).applicationZPercent) *
                earlySharedFloat0p01Value();
            const float front = arguments.frontAnchorZ;
            const float rear = arguments.rearAnchorZ;
            point.values[2] = application * (static_cast<Real>(front) - rear) + rear;
        }
        float force[3];
        force[0] = 0.0f;
        StoreNegatedForce(force[1], downforce);
        force[2] = 0.0f;
        math::TransformPoint(point.values, &context.state, point.values);
        math::TransformVector_401670(force, &context.state, force);
        ApplyForce(context.body, force, point.values);
    });
}
}  // namespace nfs::car
