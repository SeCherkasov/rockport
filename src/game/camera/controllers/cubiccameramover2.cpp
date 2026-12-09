#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/camera/original_data/camera_mover_slots.h"
#include "core/original_data/shared/view_state_publication_gate.h"
#include "core/original_data/shared/race_effect_mode_override.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/time/published_clock_ticks.h"
#include "game/race/session/session_race_settings.h"
#include "game/render/scene/scene_view.h"
#include "game/init/game_flow_control.h"
#include "game/camera/motion/camera_impact_shake.h"
#include "game/camera/motion/camera_shake_rig.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "game/camera/controllers/camera_eye_placement.h"
#include "game/math/matrices/matrix.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

// Established provider declarations are reused, not expanded by this owner.
namespace nfs::world { int AmIinATunnel(const void*, int); }
namespace nfs::math { long double Distance3(const float*, const float*); }

namespace nfs::camera {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
long double Wide(float value) { return value; }
unsigned RawFloatBits(const volatile float& value) {
    unsigned bits;
    asm volatile("movl %1, %0" : "=r"(bits) : "m"(value) : "memory");
    return bits;
}
float Narrow(long double value) { volatile float slot = static_cast<float>(value); return slot; }
// These predicates retain the wide first comparison and rounded top input.
float ClampPositiveRange(long double wide, float rounded, float top) {
    unsigned short status;
    const auto& zero = Constant(NFS_AT(sharedFloatZero));
    asm volatile("fldt %1\n\tfcomps %2\n\tfnstsw %%ax"
        : "=a"(status) : "m"(wide), "m"(zero) : "memory", "st");
    if ((status & 0x4100) != 0) return zero;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
        : "=a"(status) : "m"(top), "m"(rounded) : "memory", "st");
    return (status & 0x0500) == 0x0100 ? top : rounded;
}
// Own witnessed prefixes only; none declares a provider allocation extent.
struct CameraRecord {
    float eyeTarget, lookTarget, rollTarget, upTarget;
    unsigned char unk_10[0x30];
    float unk_40[3];
    unsigned char unk_4C[0x54];
    float targetBias[3];
    float unk_AC;
};
static_assert(sizeof(CameraRecord) == 0xb0);
static_assert(offsetof(CameraRecord, unk_40) == 0x40);
static_assert(offsetof(CameraRecord, targetBias) == 0xa0);
struct CubicCoordinates {
    float x;
    unsigned char unk_04[0x20];
    float targetX;
    unsigned char unk_28[4];
    float y;
    unsigned char unk_30[0x20];
    float targetY;
    unsigned char unk_54[4];
    float z;
    unsigned char unk_5C[0x20];
    float targetZ;
};
static_assert(offsetof(CubicCoordinates, y) == 0x2c);
static_assert(offsetof(CubicCoordinates, z) == 0x58);
static_assert(offsetof(CubicCoordinates, targetX) == 0x24);
static_assert(offsetof(CubicCoordinates, targetY) == 0x50);
static_assert(offsetof(CubicCoordinates, targetZ) == 0x7c);
struct AnchorPrefix {
    unsigned char unk_00[0x10]; float speed;
    unsigned char unk_14[0x0c]; float position[3];
    unsigned char unk_2C[0x14]; float angles[3];
    unsigned char unk_4C[0x24]; float up[3];
    unsigned char unk_7C[0x30]; float biasAC, biasB0;
    unsigned char unk_B4[0x0e]; unsigned char restart;
};
static_assert(offsetof(AnchorPrefix, speed) == 0x10);
static_assert(offsetof(AnchorPrefix, position) == 0x20);
static_assert(offsetof(AnchorPrefix, up) == 0x70);
static_assert(offsetof(AnchorPrefix, biasAC) == 0xac);
static_assert(offsetof(AnchorPrefix, biasB0) == 0xb0);
static_assert(offsetof(AnchorPrefix, restart) == 0xc2);
// D3DXVec3Transform writes XYZW. Keep the two destinations disjoint, as
// the original frame does, and keep their W slots away from heldStep.
struct CameraVectors { float up[4], eye[4], look[4]; };
static_assert(offsetof(CameraVectors, eye) == 16);
static_assert(offsetof(CameraVectors, look) == 32);
struct CameraFrame {
    void* pov;
    CameraRecord record;
    float matrix[16];
    float anchorBias[2];
    float accel[3];
    CameraVectors vectors;
    unsigned heldStep;
    bool follows;
    unsigned char settled;
    float frame[16];
};
using PushAccelerationBoundary = void NFS_THISCALL(void*, const float*);
namespace Boundary {
using SampleTable = void NFS_THISCALL(CubicCameraSampleTable*, float*, float);
using Settle = unsigned char NFS_THISCALL(void*, const float*, const float*, const void*);
}
using DistanceBoundary = long double(const float*, const float*);
using TunnelBoundary = int(const void*, int);


// Native publishes current mode while the POV argument word is pending.
__attribute__((naked, noinline)) void* SelectPov(CubicCameraMover*, unsigned) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
        "movl 0x80(%%eax), %%ecx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%edx, 0x9c(%%eax)\n\tcall " NFS_ASM_CODE(4658112) "\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
// Borrowed raw step words do not pass through a caller floating-point value.
void SubtractStep(volatile float& timer, const volatile unsigned& step) {
    asm volatile("flds %0\n\tfsubs %1\n\tfstps %0" : "+m"(timer) : "m"(step) : "memory", "st");
}
// 47D62A..47D71B: targets are published while the first update's three words
// are pending. Only this packet/x87 boundary needs a physical call kernel.
__attribute__((naked, noinline)) void FeedCubics(CubicCameraMover*, const CameraRecord*,
    const float*, const volatile unsigned*, unsigned*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3, -8\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -12\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7, -16\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5, -20\n\t"
        "movl 20(%%esp), %%esi\n\tmovl 24(%%esp), %%edi\n\tmovl 28(%%esp), %%ebp\n\t"
        "movl 0x94(%%esi), %%eax\n\tflds 12(%%edi)\n\tmovl 12(%%edi), %%edx\n\t"
        "fsts 0x50(%%eax)\n\tfstps 0x7c(%%eax)\n\tmovl %%edx, 0x24(%%eax)\n\t"
        "movl 0x84(%%esi), %%eax\n\tmovl 8(%%edi), %%edx\n\tmovl %%edx, 0x24(%%eax)\n\t"
        "movl 0x8c(%%esi), %%eax\n\tflds 4(%%edi)\n\tmovl 4(%%edi), %%edx\n\t"
        "fsts 0x50(%%eax)\n\tfstps 0x7c(%%eax)\n\tmovl %%edx, 0x24(%%eax)\n\t"
        "flds 0xa8(%%edi)\n\tmovl 0x90(%%esi), %%eax\n\tfadds 4(%%ebp)\n\t"
        "movl 32(%%esp), %%edx\n\tmovl (%%edx), %%ebx\n\tmovl 36(%%esp), %%edx\n\tmovl %%ebx, (%%edx)\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "fadds (%%ebp)\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "flds 0xa4(%%edi)\n\tfadds 4(%%ebp)\n\tfadds (%%ebp)\n\t"
        "flds 0xa0(%%edi)\n\tfadds 4(%%ebp)\n\tfadds (%%ebp)\n\t"
        "fstps 0x24(%%eax)\n\tfstps 0x50(%%eax)\n\tfstps 0x7c(%%eax)\n\t"
        "movl 0x88(%%esi), %%eax\n\tflds (%%edi)\n\tmovl (%%edi), %%edx\n\t"
        "fsts 0x50(%%eax)\n\tmovl %%edx, 0x24(%%eax)\n\tfstps 0x7c(%%eax)\n\t"
        "movl 0x94(%%esi), %%ecx\n\tcall " NFS_ASM_CODE(6625664) "\n\t.cfi_adjust_cfa_offset -12\n\t"
        "movl 0x84(%%esi), %%ecx\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6624192) "\n\t.cfi_adjust_cfa_offset -12\n\t"
        "movl 0x88(%%esi), %%ecx\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6625664) "\n\t.cfi_adjust_cfa_offset -12\n\t"
        "movl 0x8c(%%esi), %%ecx\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6625664) "\n\t.cfi_adjust_cfa_offset -12\n\t"
        "movl 0x90(%%esi), %%ecx\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6625664) "\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
struct RollResult { void* cubic; float dy, dz, scratch; unsigned angle, gate; };
static_assert(offsetof(RollResult, angle) == 16);
static_assert(offsetof(RollResult, gate) == 20);
__attribute__((noipa)) int NFS_STDCALL ConvertRoll(void* cubic) {
    return math::IntegerConversion::ToInt32(static_cast<long double>(At<float>(cubic, 0)));
}
// The two transforms, trig arguments and angle arguments remain pending until
// the final native ADD40. The FTOL bridge reuses the canonical conversion.
__attribute__((naked, noinline)) void TransformAndRoll(CubicCameraMover*, CameraVectors*, float*, RollResult*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3, -8\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -12\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7, -16\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5, -20\n\t"
        "movl 20(%%esp), %%ebx\n\tmovl 24(%%esp), %%esi\n\tmovl 28(%%esp), %%edi\n\tmovl 32(%%esp), %%ebp\n\t"
        "leal 16(%%esi), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(7067968) "\n\t"
        "leal 32(%%esi), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(7067968) "\n\t"
        "flds 16(%%esi)\n\tfsubs 32(%%esi)\n\tmovl 0x84(%%ebx), %%eax\n\tmovl %%eax, (%%ebp)\n\t"
        "flds 20(%%esi)\n\tfsubs 36(%%esi)\n\tfstps 4(%%ebp)\n\t"
        "flds 24(%%esi)\n\tfsubs 40(%%esi)\n\tfstps 8(%%ebp)\n\t"
        "fadds 32(%%esi)\n\tflds 4(%%ebp)\n\tfadds 36(%%esi)\n\t"
        "flds 8(%%ebp)\n\tfadds 40(%%esi)\n\tfstps 12(%%ebp)\n\t"
        "movl 12(%%ebp), %%eax\n\tmovl %%eax, 24(%%esi)\n\tfxch %%st(1)\n\t"
        "fstps 16(%%esi)\n\tfstps 20(%%esi)\n\t"
        "pushl (%%ebp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[convert]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movzwl %%ax, %%edi\n\tshrl $1, %%edi\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_CODE(4578096) "\n\tfstps 4(%%ebp)\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_CODE(4578288) "\n\t"
        "fdivrs 4(%%ebp)\n\tfstps 4(%%ebp)\n\t"
        "pushl 4(%%ebp)\n\t.cfi_adjust_cfa_offset 4\n\tpushl $0x3f800000\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(4579024) "\n\tmovl " NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) ", %%edx\n\t"
        "addl $40, %%esp\n\t.cfi_adjust_cfa_offset -40\n\tshll $1, %%eax\n\t"
        "movl %%eax, 16(%%ebp)\n\tmovl %%edx, 20(%%ebp)\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [convert] "i"(&ConvertRoll) : "memory");
}
// Native radial publication rounds into its pending amount word.
__attribute__((naked, noinline)) void SubmitRadial(CubicCameraMover*, float*, const float*, const float*) {
    asm volatile("movl 12(%%esp), %%eax\n\tflds (%%eax)\n\t"
        "movl 16(%%esp), %%eax\n\tflds (%%eax)\n\tfmuls " NFS_ASM_AT(rdata_00894610, +0x0, 0x00894610) "\n\t"
        "movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%edx\n\t"
        "pushl $1\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "fsubrs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\tfmul %%st(1), %%st\n\tfstps (%%esp)\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tfstp %%st(0)\n\t"
        "call %P[radial]\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [radial] "i"(&CameraShakeController::SubmitRadial) : "memory");
}
__attribute__((naked, noinline)) void PublishStep(void*, const float*, unsigned) {
    asm volatile("movl 4(%%esp), %%ecx\n\tpushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[publish]\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        : : [publish] "i"(&::nfs::math::PublishFrameDeltas_4700d0) : "memory");
}
bool SelectFrameRecord(CubicCameraMover& owner, const volatile unsigned& deltaCell, CameraFrame& state) {
    void* const self = &owner;
    auto* const mover = static_cast<volatile CubicCameraMover*>(&owner);
    auto& record = state.record;
    auto& pov = state.pov;
    // 0x0047D3D1..0x0047D3E7: paused and not asked -- nothing.
    if (::nfs::init::GameFlowControl::IsReady() &&
        mover->field_a4 == 0) {
        return false;
    }
    // 0x0047D3ED..0x0047D410
    mover->field_a4 = 0;
    if (mover->field_b4 > Constant(NFS_AT(sharedFloatZero))) {
        SubtractStep(mover->field_b4, deltaCell);
    }

    // 0x0047D416..0x0047D42E: the pov record for the mode.
    const unsigned mode = At<unsigned>(self, 0x98);
    pov = SelectPov(&owner, mode);

    // 0x0047D430..0x0047D4AC: the speed ratio clamped to [0, 1] picks the
    // sample of the camera record.
    float speedFactor;
    {
        auto* const anchor = static_cast<const volatile AnchorPrefix*>(mover->field_80);
        const long double speed =
            Wide(anchor->speed) * Constant(NFS_AT(rdata_00895078));
        StoreWord(state.anchorBias, 0, RawFloatBits(anchor->biasAC));
        StoreWord(state.anchorBias, 4, RawFloatBits(anchor->biasB0));
        const float rounded = Narrow(speed);
        speedFactor = ClampPositiveRange(speed, rounded, Constant(NFS_AT(sharedUnitAndBaseInterface)));
    }
    CubicCameraSampleTable::ReadPose(
        reinterpret_cast<unsigned char*>(NFS_AT(data_008EE02C, 0x14)) +
            At<unsigned>(self, 0x9c) * 20u,
        &record, speedFactor);

    // 0x0047D4B1..0x0047D4EB: four global switches clear three words.
    if (static_cast<volatile ::nfs::race::SessionRaceSettings&>(::nfs::race::SessionRaceSettings::Current()).unk_41 != 0 ||
        Global<int>(NFS_AT(raceEffectModeOverride)) != 0 ||
        static_cast<volatile ::nfs::race::SessionRaceSettings&>(::nfs::race::SessionRaceSettings::Current()).unk_42 != 0 ||
        Global<int>(NFS_AT(cubicCameraDefaultBasisOverride)) != 0) {
        record.unk_40[0] = 0.0f;
        record.unk_40[1] = 0.0f;
        record.unk_40[2] = 0.0f;
    }

    return true;
}

void FeedAccelerationAndCubics(CubicCameraMover& owner, const volatile unsigned& deltaCell, CameraFrame& state) {
    auto* const mover = static_cast<volatile CubicCameraMover*>(&owner);
    auto& record = state.record;
    auto& accel = state.accel;
    // 0x0047D4F6..0x0047D538: the acceleration vector.
    accel[0] = 0.0f;
    accel[1] = 0.0f;
    accel[2] = 0.0f;
    if (mover->field_b4 <= Constant(NFS_AT(sharedFloatZero))) {
        owner.SampleAcceleration(accel);
    }
    ::nfs::CodeAt<PushAccelerationBoundary>(0x00478b70u)(mover->field_e0,
                                                  accel);

    // 0x0047D53D..0x0047D5A8: the larger sideways component against the
    // threshold at 0x009111E0 arms the +0xD8 timer.
    {
        const float absX = __builtin_fabsf(accel[0]);
        const float absY = __builtin_fabsf(accel[1]);
        const float larger = absX > absY ? absX : absY;
        if (larger >= NFS_OBJ(cubicCameraAccelerationThreshold)) {
            auto* const anchor = static_cast<const volatile AnchorPrefix*>(mover->field_80);
            if (anchor->biasAC > Constant(NFS_AT(sharedFloatZero)) &&
                anchor->biasAC > mover->field_d0) {
                mover->field_d0 = anchor->biasAC;
                mover->field_d8 = 1.0f;
            }
        }
    }
    // 0x0047D5AE..0x0047D628: the vertical component arms +0xDC.
    if (accel[2] >= NFS_OBJ(cubicCameraAccelerationThreshold)) {
        const long double ratio =
            (Wide(accel[2]) - NFS_OBJ(cubicCameraAccelerationThreshold)) /
            (Wide(Constant(NFS_AT(sharedFloatThirty))) - NFS_OBJ(cubicCameraAccelerationThreshold));
        const float level = ClampPositiveRange(ratio, Narrow(ratio),
                                            Constant(NFS_AT(sharedUnitAndBaseInterface)));
        if (level > mover->field_d4) {
            mover->field_d4 = level;
            mover->field_dc = 1.0f;
        }
    }

    FeedCubics(&owner, &record, state.anchorBias, &deltaCell, &state.heldStep);
}

void BuildViewVectors(CubicCameraMover& owner, CameraFrame& state) {
    auto* const mover = static_cast<volatile CubicCameraMover*>(&owner);
    auto& record = state.record;
    auto& matrix = state.matrix;
    auto& up = state.vectors.up;
    auto& eye = state.vectors.eye;
    auto& look = state.vectors.look;
    auto& pov = state.pov;
    auto& follows = state.follows;
    // 0x0047D720..0x0047D741: pov kinds 2..6 follow the car.
    const int kind = At<short>(pov, 0x0);
    follows =
        kind == 2 || kind == 3 || kind == 4 || kind == 6 || kind == 5;

    // 0x0047D746..0x0047D7C6: distance and the two view angles, left alone
    // while 0x00911020 is set.
    {
        const auto* const anchorPosition = reinterpret_cast<const float*>(
            static_cast<unsigned char*>(mover->field_80) + 0x20);
        const auto* const viewPosition = reinterpret_cast<const float*>(
            static_cast<unsigned char*>(mover->field_1c) + 0x40);
        const long double distance =
            ::nfs::Named<DistanceBoundary>(&::nfs::math::Distance3)(viewPosition, anchorPosition);
        if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
            At<float>(mover->field_1c, 0xb0) = Narrow(distance);
        }
        if (mover->field_a3 == 0) {
            if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
                At<float>(mover->field_1c, 0xb4) = 15.0f;
                if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
                    At<float>(mover->field_1c, 0xb8) = 65.0f;
                }
            }
        } else if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
            At<float>(mover->field_1c, 0xb4) = 0.0f;
            if (Global<int>(NFS_AT(viewStatePublicationGate)) == 0) {
                At<float>(mover->field_1c, 0xb8) = 0.0f;
            }
        }
    }

    // 0x0047D7CC..0x0047D7F5: the view matrix.
    RefreshCubicCameraReceivers(
        &owner, matrix, static_cast<const CameraReceiverRecord*>(pov),
        reinterpret_cast<const CameraReceiverTuning*>(&record),
        static_cast<unsigned>(mover->field_a2));
    const bool flipped = mover->field_a1 != 0;
    mover->field_a2 = 0;

    // 0x0047D7FE..0x0047D889: the up vector, eye and look-at; x and y of
    // both scaled by -1.0 (0x00890DA8) under +0xA1.
    const float scale =
        flipped ? Constant(NFS_AT(earlySharedFloatNegativeOne)) : Constant(NFS_AT(sharedUnitAndBaseInterface));
    {
        auto* const c94 = static_cast<const volatile CubicCoordinates*>(mover->field_94);
        up[1] = c94->y;
        up[0] = c94->x;
        up[2] = 1.0f;
        if (!follows) {
            auto* const anchor = static_cast<const volatile AnchorPrefix*>(mover->field_80);
            up[0] = anchor->up[0];
            up[1] = anchor->up[1];
            up[2] = anchor->up[2];
        }
        auto* const c88 = static_cast<const volatile CubicCoordinates*>(mover->field_88);
        eye[0] = Narrow(Wide(scale) * c88->x);
        eye[1] = Narrow(Wide(scale) * c88->y);
        eye[2] = c88->z;
        auto* const c8c = static_cast<const volatile CubicCoordinates*>(mover->field_8c);
        look[0] = Narrow(Wide(scale) * c8c->x);
        look[1] = Narrow(Wide(scale) * c8c->y);
        look[2] = c8c->z;
    }

}

void ApplyTimerOffsets(CubicCameraMover& owner, const volatile unsigned& deltaCell, CameraFrame& state) {
    auto* const mover = static_cast<volatile CubicCameraMover*>(&owner);
    auto& eye = state.vectors.eye;
    auto& look = state.vectors.look;
    auto& follows = state.follows;
    auto& settled = state.settled;
    CubicCameraSampleTable table;
    float sampled;
    // 0x0047D88D..0x0047D91A: the sideways timer pulls eye and look-at
    // apart along x (table 0x008EDE8C).
    if (mover->field_d0 > Constant(NFS_AT(sharedFloatZero)) &&
        mover->field_d8 > Constant(NFS_AT(sharedFloatZero))) {
        table.count = 5;
        table.first = 0.0f;
        table.last = 1.0f;
        table.step = 4.0f;
        table.data = reinterpret_cast<const float*>(NFS_AT(data_008EDE38, 0x54));
        ::nfs::CodeAt<Boundary::SampleTable>(0x0046f410u)(
            &table, &sampled, mover->field_d8);
        const long double pull = Wide(sampled) * mover->field_d0 *
                                 Constant(NFS_AT(sharedFloatQuarter));
        eye[0] = Narrow((Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) - pull) * eye[0]);
        look[0] = Narrow((pull + Constant(NFS_AT(sharedUnitAndBaseInterface))) * look[0]);
    }
    // 0x0047D91E..0x0047D953
    if (mover->field_d8 > Constant(NFS_AT(sharedFloatZero))) {
        SubtractStep(mover->field_d8, deltaCell);
    }
    if (mover->field_d8 <= Constant(NFS_AT(sharedFloatZero))) {
        mover->field_d0 = 0.0f;
    }
    // 0x0047D95D..0x0047D9DA: the vertical timer lowers the eye (table
    // 0x0091107C).
    if (mover->field_d4 > Constant(NFS_AT(sharedFloatZero)) &&
        mover->field_dc > Constant(NFS_AT(sharedFloatZero))) {
        table.count = 5;
        table.first = 0.0f;
        table.last = 1.0f;
        table.step = 4.0f;
        table.data = reinterpret_cast<const float*>(NFS_AT(bss_00911060, 0x1c));
        ::nfs::CodeAt<Boundary::SampleTable>(0x0046f410u)(
            &table, &sampled, mover->field_dc);
        eye[2] = Narrow((Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) -
                         Wide(sampled) * mover->field_d4 *
                             Constant(NFS_AT(sharedFloatQuarter))) *
                        eye[2]);
    }
    // 0x0047D9DE..0x0047DA13
    if (mover->field_dc > Constant(NFS_AT(sharedFloatZero))) {
        SubtractStep(mover->field_dc, deltaCell);
    }
    if (mover->field_dc <= Constant(NFS_AT(sharedFloatZero))) {
        mover->field_d4 = 0.0f;
    }

    // 0x0047DA1D..0x0047DB30: following the car, the time since +0xB0
    // (ticks at 0x00925AE8) sways the eye sideways (table 0x008EDE68);
    // past 1.5 s a fast anchor flagged at +0xC2 restarts the clock.
    unsigned ticks = static_cast<unsigned>(NFS_OBJ(publishedWorldClockTicks));
    settled = 0;
    if (follows) {
        const long double since =
            static_cast<long double>(static_cast<int>(ticks - static_cast<unsigned>(mover->field_b0))) *
            Constant(NFS_AT(sharedQuarterMillisecond));
        const float seconds = Narrow(since);
        if (since < Constant(NFS_AT(earlySharedFloat1p5))) {
            float sway;
            table.count = 9;
            table.first = 0.0f;
            table.last = 1.5f;
            // 47DA82 publishes this DWORD directly. An x87 conversion of the
            // decimal literal can instead produce 40AAAAAA under toward-zero.
            table.step = std::bit_cast<float>(0x40aaaaabu);
            table.data = reinterpret_cast<const float*>(NFS_AT(data_008EDE38, 0x30));
            sway = 0.0f;
            ::nfs::CodeAt<Boundary::SampleTable>(0x0046f410u)(&table, &sway,
                                                           seconds);
            const long double speed =
                Wide(At<float>(mover->field_80, 0x10)) *
                Constant(NFS_AT(earlySharedFloat0p01));
            const float fast = ClampPositiveRange(speed, Narrow(speed),
                                               Constant(NFS_AT(sharedUnitAndBaseInterface)));
            eye[0] = Narrow(Wide(__builtin_fabsf(eye[0])) *
                                Constant(NFS_AT(sharedFloat0p2)) *
                                (Wide(Constant(NFS_AT(sharedUnitAndBaseInterface))) - fast) * sway +
                            eye[0]);
            ticks = static_cast<unsigned>(NFS_OBJ(publishedWorldClockTicks));
        } else {
            auto* const anchor = static_cast<const volatile AnchorPrefix*>(mover->field_80);
            if (anchor->speed > Constant(NFS_AT(sharedCameraAndMathFloat10)) &&
                anchor->restart != 0) {
                mover->field_b0 = static_cast<int>(ticks);
                ticks = static_cast<unsigned>(NFS_OBJ(publishedWorldClockTicks));
            }
        }

        // 0x0047DB36..0x0047DBD7: the time since +0xAC, falling from 1.2
        // to 0.0 and folded at 1.0, lowers the eye; while it lasts the
        // ground settling below is skipped.
        const long double left =
            Wide(Constant(NFS_AT(earlySharedFloat1p2))) -
            static_cast<long double>(static_cast<int>(ticks - static_cast<unsigned>(mover->field_ac))) *
                Constant(NFS_AT(sharedQuarterMillisecond)) * Constant(NFS_AT(copManagerActivityLabel));
        const float bounded = ClampPositiveRange(left, Narrow(left),
                                              Constant(NFS_AT(earlySharedFloat1p2)));
        const long double folded =
            bounded > Constant(NFS_AT(sharedUnitAndBaseInterface))
                ? Wide(Constant(NFS_AT(earlySharedFloatTwo))) - bounded
                : Wide(bounded);
        eye[2] = Narrow(Wide(eye[2]) - Constant(NFS_AT(rdata_00894604)) * folded);
        if (folded > Constant(NFS_AT(sharedFloatZero))) {
            settled = 1;
        }
    }

}

void TransformVectorsAndRoll(CubicCameraMover& owner, CameraFrame& state) {
    auto* const mover = static_cast<volatile CubicCameraMover*>(&owner);
    auto& matrix = state.matrix;
    RollResult roll;
    TransformAndRoll(&owner, &state.vectors, matrix, &roll);
    if (roll.gate == 0)
        At<unsigned short>(mover->field_1c, 0xc4) = static_cast<unsigned short>(roll.angle);
}

void PublishFrame(CubicCameraMover& owner, CameraFrame& state) {
    void* const self = &owner;
    auto* const mover = static_cast<volatile CubicCameraMover*>(&owner);
    auto& up = state.vectors.up;
    auto& eye = state.vectors.eye;
    auto& look = state.vectors.look;
    auto& follows = state.follows;
    auto& settled = state.settled;
    auto& frame = state.frame;
    // 0x0047DCA5..0x0047DCEF: the frame, shake and the submit.
    ::nfs::math::BuildLookAtMatrix(frame, eye, look, up);
    ::nfs::camera::ApplyCameraImpactShake(mover->field_10, frame);
    CameraShakeController::SubmitScaled(
        reinterpret_cast<CameraShakeController*>(self), frame,
        std::bit_cast<float>(Global<unsigned>(
            NFS_AT(bss_00911060) + At<unsigned>(self, 0x9c) * 4u)), 1);

    // 0x0047DCF4..0x0047DD7D: outside tunnels a radial shake scaled down
    // with speed (table 0x008EDE00).
    if (::nfs::Named<TunnelBoundary>(&::nfs::world::AmIinATunnel)(
            render::SceneViewRegistry::Get(static_cast<unsigned>(mover->field_10)),
            1) == 0) {
        const float base =
            Global<float>(NFS_AT(data_008EDE00) + At<unsigned>(self, 0x9c) * 4u);
        const long double speed =
            Wide(At<float>(mover->field_80, 0x10)) *
            Constant(NFS_AT(sharedFloatOneThirtieth));
        const float fast = ClampPositiveRange(speed, Narrow(speed),
                                           Constant(NFS_AT(sharedUnitAndBaseInterface)));
        SubmitRadial(&owner, frame, &base, &fast);
    }

    // 0x0047DD82..0x0047DDAA
    {
        const unsigned index = At<unsigned>(self, 0x9c);
        const unsigned tailWord = ::nfs::OpaqueAt<const unsigned>(NFS_AT(data_008EDE38))[index];
        const unsigned firstWord = ::nfs::OpaqueAt<const unsigned>(NFS_AT(data_008EDE1C))[index];
        void* const anchor = mover->field_80;
        PrepareCameraShakeRig(reinterpret_cast<CameraShakeController*>(self),
                              frame, anchor, firstWord, tailWord);
    }
    // 0x0047DDAF..0x0047DDED
    if (follows) {
        PlaceCameraEye(
            static_cast<CameraMover*>(self), frame,
            reinterpret_cast<const float*>(
                static_cast<unsigned char*>(mover->field_80) + 0x20));
        if (settled == 0) {
            unsigned char* const anchor = static_cast<unsigned char*>(mover->field_80);
            ::nfs::CodeAt<Boundary::Settle>(0x0047c6f0u)(
                self, frame, reinterpret_cast<const float*>(anchor + 0x20),
                anchor);
        }
    }
    // 0x0047DDF2..0x0047DDFE
    PublishStep(mover->field_1c, frame, state.heldStep);}

struct FrameEntry {
    __attribute__((noipa)) static void NFS_STDCALL Run(CubicCameraMover* owner, const volatile unsigned* deltaCell) {
        owner->UpdateFrameArguments(*deltaCell);
    }
};
}  // namespace

void CubicCameraMover::UpdateFrameArguments(const volatile unsigned& deltaCell) {
    CameraFrame state;
    if (!SelectFrameRecord(*this, deltaCell, state)) return;
    FeedAccelerationAndCubics(*this, deltaCell, state);
    BuildViewVectors(*this, state);
    ApplyTimerOffsets(*this, deltaCell, state);
    TransformVectorsAndRoll(*this, state);
    PublishFrame(*this, state);
}
// Native 47D3C0: actual incoming S4 remains borrowed through callback phases.
__attribute__((naked)) void NFS_THISCALL Update_47d3c0([[maybe_unused]] void* self,
    [[maybe_unused]] float step) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"
        : : [run] "i"(&FrameEntry::Run) : "memory");
}

// Fixed startup table callback. Keep the original packed cell and value.
void InitializeCubicCameraAccelerationThreshold() {
    NFS_OBJ(cubicCameraAccelerationThreshold) = std::bit_cast<float>(0x41c00000u);
}

}  // namespace nfs::camera
NFS_BIND_CODE(0x0047d3c0, nfs::camera::Update_47d3c0);
NFS_DIAGNOSTIC_CODE(0x0047d3c0, nfs::camera::Update_47d3c0);

NFS_BIND_CODE(0x00884f00, nfs::camera::InitializeCubicCameraAccelerationThreshold);
NFS_DIAGNOSTIC_CODE(0x00884f00, nfs::camera::InitializeCubicCameraAccelerationThreshold);
#endif
