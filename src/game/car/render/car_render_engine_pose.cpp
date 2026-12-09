#include "game/render/particles/xbox360_particles.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/cinematic_storage.h"
#include "game/render/scene/vehicle_effect_scale.h"
#include "game/math/scalar/power.h"
#include "game/car/render/car_render_conn.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/x87.h"
#include "game/attrib/original_data/objects.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <cstdint>

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
}
namespace nfs::math {
float InverseLerp_401ae0(float, float, float);
float Dot3(const float*, const float*);
long double SineOfRadians(float);
void CopyMatrix4x4_444fe0(void*, const void*);
void InvertAffine(void*, const void*);
void* eRotateX(void*, const void*, unsigned);
void* eRotateY(void*, const void*, unsigned);
}
namespace nfs::world { void* eMulMatrix(void*, const void*, const void*); }

namespace nfs::car {
// Native 746037/61D4/62D3 publish into S+8. 7463B9 publishes into S+4.
// The frame pointer has already been retained when its incoming cell changes.
struct __attribute__((may_alias)) CarEngineArguments {
    volatile unsigned stepOrOffset;
    volatile unsigned frameOrFallOrTarget;
};
struct __attribute__((may_alias)) CarEngineSource {
    unsigned char unk_00[0x78];
    volatile unsigned cycle;
    volatile float level;
    volatile float load;
    unsigned char unk_84[0x10];
    volatile unsigned tiltBits;
    volatile float requestedPitch;
    volatile float requestedRoll;
};
struct __attribute__((may_alias)) EngineRig {
    unsigned char unk_00[0xfc];
    volatile float heightInches;
};
struct __attribute__((may_alias)) CarPoseMatrix { unsigned word[16]; };
struct CarRenderPoseBanks {
    alignas(16) CarPoseMatrix lower[4];
    alignas(16) CarPoseMatrix upper[4];
};
// This borrowed view names only this controller's matrices and channels.
// It neither owns the rig nor changes the render connection's storage.
struct __attribute__((may_alias)) CarEnginePose {
    unsigned char unk_00[0x1c];
    const EngineRig* volatile rig;
    unsigned char unk_20[0x18];
    const volatile float* volatile velocity;
    const volatile float* volatile projection;
    unsigned char unk_40[0x90];
    volatile float supports[4];
    unsigned char unk_e0[0x50];
    CarPoseMatrix lower[4];
    CarPoseMatrix upper[4];
    CarPoseMatrix base;
    volatile float bodyPull[2];
    volatile float wheelPull[3];
    volatile float controllerPull[3];
    volatile float roadWave[2];
    volatile float roadHeight;
    volatile float engineLevel;
    volatile float phase;
    volatile float engineYaw;
    volatile float enginePitch;
    volatile float engineRoll;
    volatile unsigned engineTiltBits;
};
static_assert(sizeof(CarEngineArguments) == 8);
static_assert(sizeof(CarPoseMatrix) == 0x40);
static_assert(alignof(CarRenderPoseBanks) == 16);
static_assert(offsetof(CarEngineSource, cycle) == 0x78);
static_assert(offsetof(CarEngineSource, level) == 0x7c);
static_assert(offsetof(CarEngineSource, load) == 0x80);
static_assert(offsetof(CarEngineSource, tiltBits) == 0x94);
static_assert(offsetof(EngineRig, heightInches) == 0xfc);
static_assert(offsetof(CarEnginePose, lower) == 0x130);
static_assert(offsetof(CarEnginePose, upper) == 0x230);
static_assert(offsetof(CarEnginePose, base) == 0x330);
static_assert(offsetof(CarEnginePose, bodyPull) == 0x370);
static_assert(offsetof(CarEnginePose, engineLevel) == 0x39c);
static_assert(offsetof(CarEnginePose, engineTiltBits) == 0x3b0);

namespace {
using EngineWord = unsigned __attribute__((may_alias));
using EngineFloat = float __attribute__((may_alias));
template<class T> const volatile T& Global(std::uintptr_t address) {
    return *reinterpret_cast<const volatile T*>(address);
}
unsigned Raw(const volatile float& value) {
    return *reinterpret_cast<const volatile EngineWord*>(&value);
}
void StoreRaw(volatile float& value, unsigned bits) {
    *reinterpret_cast<volatile EngineWord*>(&value) = bits;
}
volatile EngineFloat& Step(volatile CarEngineArguments& incoming) {
    return reinterpret_cast<volatile EngineFloat&>(incoming.stepOrOffset);
}
volatile EngineFloat& Target(volatile CarEngineArguments& incoming) {
    return reinterpret_cast<volatile EngineFloat&>(incoming.frameOrFallOrTarget);
}
const volatile float& Attribute(void* owner, unsigned key) {
    void* value = attrib::GetValuePtr(owner, key, 0);
    if (!value) value = attrib::DefaultValuePtr(4);
    return *static_cast<const volatile float*>(value);
}
CarEnginePose& Pose(CarRenderConn* owner) {
    return *reinterpret_cast<CarEnginePose*>(owner);
}
void* Attributes(CarRenderConn* owner) {
    return reinterpret_cast<unsigned char*>(owner) + 0x14;
}
long double Magnitude(long double value) {
    return value < 0.0L ? -value : value;
}
// Native cdecl3 leaves a wide ST0 result. Keep its raw packet and that reply;
// declaring this call as float would insert an extra F32 boundary.
__attribute__((naked, noipa)) long double MapEngineRaw(unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "pushl 16(%%ebp); pushl 12(%%ebp); pushl 8(%%ebp);"
        "call %P[target]; addl $12,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret"
        : : [target] "i"(&math::InverseLerp_401ae0) : "memory");
}
__attribute__((naked, noipa)) long double DotEngineRaw(const volatile float*, const volatile float*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "pushl 12(%%ebp); pushl 8(%%ebp); call %P[target]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret"
        : : [target] "i"(&math::Dot3) : "memory");
}
__attribute__((noipa)) void UpdateEngineIncoming(CarRenderConn* owner,
                                                volatile CarEngineArguments* incoming) {
    const void* const packet = reinterpret_cast<const void*>(incoming->frameOrFallOrTarget);
    owner->UpdateEngineIncoming(*incoming);
    render::xbox360_particles::UpdateCar(owner,packet);
}
// The accepted table sine is a cdecl1 whose native reply remains wide.
__attribute__((naked, noipa)) long double EngineSineRaw(unsigned) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp; pushl 8(%%ebp);"
        "call %P[target]; addl $4,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret"
        : : [target] "i"(&math::SineOfRadians) : "memory");
}
void Multiply(void* destination, const void* left, const void* right) {
    world::eMulMatrix(destination, left, right);
}
volatile EngineFloat& MatrixFloat(CarPoseMatrix& matrix, unsigned index) {
    return reinterpret_cast<volatile EngineFloat&>(matrix.word[index]);
}
}  // namespace

void CarRenderConn::SettleEngineCarry(CarEngineSource& source,
                                      volatile CarEngineArguments& incoming) {
    auto& pose = Pose(this);
    auto& angle = reinterpret_cast<volatile EngineFloat&>(steeringEventBits);
    if (angle == 0.0f) { StoreRaw(pose.engineYaw, 0u); return; }

    const volatile float* velocity = pose.velocity;
    const long double z = velocity[2];
    const long double y = velocity[1];
    const long double x = velocity[0];
    const volatile float speed = static_cast<float>(nfs::SquareRoot(x*x + y*y + z*z));
    void* const attributes = Attributes(this);
    const volatile float rise = static_cast<float>(
        static_cast<long double>(Attribute(attributes, 0xda27cd35u)) *
        Global<float>(NFS_AT(rdata_008AAE90)));
    const volatile float& fall = Attribute(attributes, 0x24e25513u);
    const unsigned cycleBits = source.cycle - 2u;
    // This is an actual incoming-word publication before the four gates.
    Target(incoming) = static_cast<float>(
        static_cast<long double>(fall) *
        Global<float>(NFS_AT(rdata_008AAE90)));
    if (!(rise > 0.0f) || !(Target(incoming) > 0.0f) ||
        static_cast<int>(cycleBits) < 0 || !(speed > Global<float>(NFS_AT(earlySharedFloatTen)))) {
        StoreRaw(angle, 0u);
        StoreRaw(pose.engineYaw, 0u);
        return;
    }

    const volatile float* projection = pose.projection;
    const auto* axis = reinterpret_cast<const volatile EngineFloat*>(pose.base.word);
    const long double along = DotEngineRaw(projection, axis);
    const volatile float scaled = static_cast<float>(along * Global<float>(NFS_AT(rdata_008B4BC0)));
    const volatile float magnitude = static_cast<float>(Magnitude(scaled));
    const volatile float weight = static_cast<float>(MapEngineRaw(Raw(magnitude), 0x3dcccccdu, 0x3f000000u));
    const long double turns = Magnitude(angle) * Global<float>(NFS_AT(sharedGeneralHalf)) *
                             Global<float>(NFS_AT(vehicleRenderTurnConstants));
    const long double wave = nfs::Sine(turns);
    const volatile float discardedWave = static_cast<float>(wave);
    (void)discardedWave;
    const long double decay = nfs::math::Power(
        Global<double>(NFS_AT(rdata_008B4BB8)), static_cast<int>(cycleBits));
    const volatile float discardedDecay = static_cast<float>(decay);
    (void)discardedDecay;
    const volatile float published = static_cast<float>(wave * weight * decay * Target(incoming));
    StoreRaw(pose.engineYaw, Raw(published));
    if (angle > 0.0f) {
        const volatile float moved = static_cast<float>(
            static_cast<long double>(angle) - static_cast<long double>(rise) /
            Target(incoming) * Step(incoming));
        // Larger(value,0) selects the second operand on tie/unordered.
        angle = moved > 0.0f ? moved : 0.0f;
    } else if (angle < 0.0f) {
        pose.engineYaw = static_cast<float>(static_cast<long double>(published) *
                                            Global<float>(NFS_AT(sharedFloatQuarter)));
        const volatile float moved = static_cast<float>(
            static_cast<long double>(rise) / Target(incoming) * Step(incoming) + angle);
        angle = moved < 0.0f ? moved : 0.0f;
    }
}

void CarRenderConn::SettleEngineLevels(CarEngineSource& source,
                                       volatile CarEngineArguments& incoming) {
    auto& pose = Pose(this);
    long double difference = static_cast<long double>(source.level) - pose.engineLevel;
    if (Magnitude(difference) < Global<float>(NFS_AT(rdata_008B2F60))) difference = 0.0L;
    const volatile float rate = static_cast<float>(difference / Step(incoming));
    const long double raised = difference + pose.engineLevel;
    Target(incoming) = static_cast<float>(raised);
    if (raised < Global<float>(NFS_AT(sharedUnitAndBaseInterface))) {
        pose.engineLevel = 0.0f > Target(incoming) ? 0.0f : Target(incoming);
    } else pose.engineLevel = Global<float>(NFS_AT(sharedUnitAndBaseInterface));
    pose.engineTiltBits = source.tiltBits;

    if (source.requestedPitch != 0.0f) {
        StoreRaw(pose.enginePitch, Raw(source.requestedPitch));
    } else {
        void* const attributes = Attributes(this);
        const volatile float& span = Attribute(attributes, 0xe2c63383u);
        const volatile float ceiling = static_cast<float>(
            static_cast<long double>(source.load) * source.level * span *
            Global<float>(NFS_AT(rdata_008AAE90)));
        const volatile float pace = static_cast<float>(
            static_cast<long double>(Attribute(attributes, 0xfaad3e61u)) *
            Global<float>(NFS_AT(rdata_008AAE90)));
        const volatile float& revScale = Attribute(attributes, 0x564773beu);
        const volatile float rev = static_cast<float>(static_cast<long double>(rate) * revScale);
        Target(incoming) = static_cast<float>(MapEngineRaw(Raw(rev), 0u, 0x3e4ccccdu) * ceiling);
        const bool rising = pose.enginePitch < Target(incoming);
        const long double travel = static_cast<long double>(pace) * Step(incoming);
        const long double moved = rising ? travel + pose.enginePitch : pose.enginePitch - travel;
        const bool retain = rising ? moved < Target(incoming) : moved > Target(incoming);
        pose.enginePitch = static_cast<float>(moved);
        pose.enginePitch = retain ? static_cast<float>(moved) : Target(incoming);
        const float settled = pose.enginePitch;
        const float capped = settled < ceiling ? settled : ceiling;
        pose.enginePitch = 0.0f > capped ? 0.0f : capped;
    }
    if (source.requestedRoll != 0.0f) {
        StoreRaw(pose.engineRoll, Raw(source.requestedRoll));
        return;
    }
    void* const attributes = Attributes(this);
    Step(incoming) = static_cast<float>(
        static_cast<long double>(Attribute(attributes, 0xf947fe58u)) *
        Global<float>(NFS_AT(rdata_008AAE90)));
    const volatile float bias = static_cast<float>(
        static_cast<long double>(Attribute(attributes, 0xe91f59bdu)) *
        Global<float>(NFS_AT(rdata_008AAE90)));
    const volatile float& frequency = Attribute(attributes, 0x80e657ffu);
    const volatile float phase = static_cast<float>(
        static_cast<long double>(pose.phase) * frequency * Global<float>(NFS_AT(vehicleRenderTurnConstants)));
    const long double wave = EngineSineRaw(Raw(phase));
    pose.engineRoll = static_cast<float>(
        wave * (static_cast<long double>(Step(incoming)) * source.load + bias) * source.load);
}

void CarRenderConn::UpdateEngineIncoming(volatile CarEngineArguments& incoming) {
    auto& pose = Pose(this);
    const volatile float threshold = static_cast<float>(
        static_cast<long double>(::nfs::render::VehicleEffectScale()) *
        Global<float>(NFS_AT(sharedFloat30)));
    const unsigned overrideActive = Global<unsigned>(::nfs::sim::CinematicDirectorAddress());
    if (!CanUpdateSteering(threshold, overrideActive)) {
        StoreRaw(pose.engineLevel, 0u);
        StoreRaw(pose.engineRoll, 0u);
        StoreRaw(pose.enginePitch, 0u);
        StoreRaw(pose.engineYaw, 0u);
        steeringEventBits = 0u;
        pose.engineTiltBits = 0u;
        return;
    }
    auto* source = reinterpret_cast<CarEngineSource*>(incoming.frameOrFallOrTarget);
    asm volatile("" : "+r"(source));
    SettleEngineCarry(*source, incoming);
    SettleEngineLevels(*source, incoming);
}

void CarRenderConn::RetainPoseBanks(CarRenderPoseBanks& banks) {
    auto& pose = Pose(this);
    for (unsigned index = 0; index != 4; ++index) {
        Multiply(&banks.lower[index], &pose.lower[index], &pose.base);
        Multiply(&banks.upper[index], &pose.upper[index], &pose.base);
    }
}

void CarRenderConn::TurnEnginePose() {
    auto& pose = Pose(this);
    const volatile float firstAngle = static_cast<float>(
        static_cast<long double>(pose.engineRoll) + pose.enginePitch +
        pose.controllerPull[0] + pose.wheelPull[0] + pose.bodyPull[0] + pose.roadWave[1]);
    const volatile float& lean = Attribute(Attributes(this), 0xe95257c2u);
    const EngineRig* const rig = pose.rig;
    const volatile float secondAngle = static_cast<float>(
        static_cast<long double>(lean) * Global<float>(NFS_AT(rdata_008AAE90)) +
        reinterpret_cast<const volatile EngineFloat&>(pose.engineTiltBits) + pose.engineYaw +
        pose.controllerPull[1] + pose.wheelPull[1] + pose.bodyPull[1] + pose.roadWave[1]);
    const volatile float lift = static_cast<float>(
        static_cast<long double>(rig->heightInches) * Global<float>(NFS_AT(rdata_008A9388)) +
        pose.roadHeight + pose.controllerPull[2] + pose.wheelPull[2]);
    alignas(16) CarPoseMatrix identity;
    for (unsigned index = 0; index != 16; ++index)
        identity.word[index] = (index % 5 == 0) ? 0x3f800000u : 0u;
    alignas(16) CarPoseMatrix first, second, turned, previous;
    math::eRotateX(&first, &identity, static_cast<unsigned>(math::IntegerConversion::ToInt32(
        static_cast<long double>(firstAngle) * Global<float>(NFS_AT(sharedAngleUnitsPerRadian)))));
    math::eRotateY(&second, &identity, static_cast<unsigned>(math::IntegerConversion::ToInt32(
        static_cast<long double>(secondAngle) * Global<float>(NFS_AT(sharedAngleUnitsPerRadian)))));
    Multiply(&turned, &first, &second);
    math::CopyMatrix4x4_444fe0(&previous, &pose.base);
    Multiply(&pose.base, &turned, &previous);
    for (unsigned axis = 0; axis != 3; ++axis)
        MatrixFloat(pose.base, 12 + axis) = static_cast<float>(
            static_cast<long double>(lift) * MatrixFloat(pose.base, 8 + axis) +
            MatrixFloat(pose.base, 12 + axis));
}

void CarRenderConn::RestorePoseBanks(CarRenderPoseBanks& banks) {
    auto& pose = Pose(this);
    alignas(16) CarPoseMatrix inverse;
    math::InvertAffine(&inverse, &pose.base);
    for (unsigned index = 0; index != 4; ++index) {
        Multiply(&pose.lower[index], &banks.lower[index], &inverse);
        Multiply(&pose.upper[index], &banks.upper[index], &inverse);
    }
}

void CarRenderConn::LimitPoseSupports() {
    auto& pose = Pose(this);
    const long double reachWide = static_cast<long double>(Attribute(Attributes(this), 0x24cb15eau)) *
                                  Global<float>(NFS_AT(rdata_008A9388));
    const volatile float reach = static_cast<float>(reachWide);
    if (!(reachWide > 0.0L)) return;
    long double largest = static_cast<long double>(pose.supports[0]) + MatrixFloat(pose.lower[0], 14);
    for (unsigned index = 1; index != 4; ++index) {
        const volatile float other = static_cast<float>(
            static_cast<long double>(MatrixFloat(pose.lower[index], 14)) + pose.supports[index]);
        if (!(largest > other)) largest = other;
    }
    if (!(largest > reach)) return;
    const long double excess = largest - reach;
    const unsigned axisZBits = *reinterpret_cast<const volatile EngineWord*>(&pose.base.word[10]);
    const volatile float alongFirst = static_cast<float>(MatrixFloat(pose.base, 8) * excess);
    const long double alongSecond = MatrixFloat(pose.base, 9) * excess;
    const long double alongThird = reinterpret_cast<const EngineFloat&>(axisZBits) * excess;
    const volatile float alongFourth = static_cast<float>(excess * Global<float>(NFS_AT(sharedFloatZero)));
    MatrixFloat(pose.base, 12) = static_cast<float>(static_cast<long double>(alongFirst) + MatrixFloat(pose.base, 12));
    MatrixFloat(pose.base, 13) = static_cast<float>(alongSecond + MatrixFloat(pose.base, 13));
    MatrixFloat(pose.base, 14) = static_cast<float>(alongThird + MatrixFloat(pose.base, 14));
    MatrixFloat(pose.base, 15) = static_cast<float>(static_cast<long double>(alongFourth) + MatrixFloat(pose.base, 15));
    for (unsigned index = 0; index != 4; ++index) {
        MatrixFloat(pose.lower[index], 14) = static_cast<float>(MatrixFloat(pose.lower[index], 14) - excess);
        MatrixFloat(pose.upper[index], 14) = static_cast<float>(MatrixFloat(pose.upper[index], 14) - excess);
    }
}

void CarRenderConn::UpdateEnginePose() {
    const volatile float threshold = static_cast<float>(
        static_cast<long double>(::nfs::render::VehicleEffectScale()) *
        Global<float>(NFS_AT(carRenderReachAndLodThreshold)));
    const unsigned overrideActive = Global<unsigned>(::nfs::sim::CinematicDirectorAddress());
    if (!CanUpdateSteering(threshold, overrideActive)) return;
    // The original array constructor invokes four proven no-op Self leaves.
    // These aligned matrices require no construction or destruction callbacks.
    CarRenderPoseBanks banks;
    RetainPoseBanks(banks);
    TurnEnginePose();
    RestorePoseBanks(banks);
    LimitPoseSupports();
}

__attribute__((naked, noipa)) void NFS_THISCALL UpdateCarEngineAnimation(
    CarRenderConn*, unsigned, RenderFrameState*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[target]; addl $8,%%esp; leave; .cfi_restore %%ebp;"
        ".cfi_def_cfa %%esp,4; ret $8"
        : : [target] "i"(&UpdateEngineIncoming) : "memory");
}
void NFS_THISCALL UpdateCarEnginePose(CarRenderConn* owner, unsigned) { owner->UpdateEnginePose(); }
}  // namespace nfs::car

NFS_BIND_CODE(0x00745f20, nfs::car::UpdateCarEngineAnimation);
NFS_DIAGNOSTIC_CODE(0x00745f20, nfs::car::UpdateCarEngineAnimation);
NFS_BIND_CODE(0x00747050, nfs::car::UpdateCarEnginePose);
NFS_DIAGNOSTIC_CODE(0x00747050, nfs::car::UpdateCarEnginePose);
