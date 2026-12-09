#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/car/render/car_render_damage_state.h"
#include "game/car/render/car_render_conn.h"
#include "game/world/vehicles/vehiclerenderconn.h"
#include "game/car/render/vehicle_wheel_frame.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { void NFS_THISCALL AdvanceGuardedTimer(void*); }

namespace nfs::car {
struct __attribute__((may_alias)) RenderInfoFrame {
    volatile unsigned phaseBits;
    unsigned char unk_04[0x1178];
    volatile unsigned lampState;
    volatile unsigned short steering[2];
    unsigned char unk_1184[0x49c];
    volatile unsigned motionFlags;
    volatile unsigned lightFlags;
    unsigned char unk_1628[0x17c];
    volatile unsigned stepBits;
    unsigned char unk_17a8[0x18];
    volatile unsigned char flashing;
};
static_assert(offsetof(RenderInfoFrame, lampState) == 0x117c);
static_assert(offsetof(RenderInfoFrame, steering) == 0x1180);
static_assert(offsetof(RenderInfoFrame, motionFlags) == 0x1620);
static_assert(offsetof(RenderInfoFrame, lightFlags) == 0x1624);
static_assert(offsetof(RenderInfoFrame, stepBits) == 0x17a4);
static_assert(offsetof(RenderInfoFrame, flashing) == 0x17c0);
namespace {
using AliasFloat = float __attribute__((may_alias));
using AliasWord = unsigned __attribute__((may_alias));
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
const volatile AliasFloat& Step(volatile RenderFrameArguments& incoming) {
    return reinterpret_cast<const volatile AliasFloat&>(incoming.stepBits);
}
unsigned PhaseBits(const volatile float& phase) {
    return *reinterpret_cast<const volatile AliasWord*>(&phase);
}

// Native 7565AC..75663A reuses held DWORDs with MOV/PUSH. Keep those
// transports raw while calling the existing typed provider entries. These
// fixed-arity seams own no resources and the targets retain their RET n.
template<auto Target> __attribute__((naked, noipa))
void StepStage(void*, unsigned) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "movl 8(%%ebp),%%ecx; pushl 12(%%ebp); call %P[target];"
        "leave; .cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret"
        : : [target] "i"(Target) : "memory");
}
template<auto Target> __attribute__((naked, noipa))
void StateStage(void*, unsigned, RenderFrameState*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "movl 8(%%ebp),%%ecx; pushl 16(%%ebp); pushl 12(%%ebp);"
        "call %P[target]; leave; .cfi_restore %%ebp;"
        ".cfi_def_cfa %%esp,4; ret"
        : : [target] "i"(Target) : "memory");
}
template<auto Target> __attribute__((naked, noipa))
void SpeedStage(void*, unsigned, unsigned, RenderFrameState*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "movl 8(%%ebp),%%ecx; pushl 20(%%ebp); pushl 16(%%ebp);"
        "pushl 12(%%ebp); call %P[target]; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret"
        : : [target] "i"(Target) : "memory");
}
__attribute__((noipa)) void UpdateIncoming(CarRenderConn* owner,
                                          volatile RenderFrameArguments* incoming) {
    owner->UpdateIncoming(*incoming);
}
}  // namespace

void CarRenderConn::PublishState(RenderInfoFrame& info, RenderFrameState& state,
                                 volatile RenderFrameArguments& incoming) {
    reinterpret_cast<CarRenderDamageState*>(&info)->Apply(state.damageWords);
    info.stepBits = incoming.stepBits;
    info.motionFlags = state.motionFlags;
    info.lightFlags = state.lightFlags;
    info.flashing = state.flashing;
    math::AdvanceGuardedTimer(&info);
    info.lampState = state.lampState;
    info.steering[0] = static_cast<unsigned short>(math::IntegerConversion::ToInt32(
        static_cast<long double>(steering[0]) * NFS_OBJ(sharedAngleUnitsPerRadian)));
    info.steering[1] = static_cast<unsigned short>(math::IntegerConversion::ToInt32(
        static_cast<long double>(steering[1]) * NFS_OBJ(sharedAngleUnitsPerRadian)));
}

void CarRenderConn::PublishMotion(RenderInfoFrame& info,
                                  volatile RenderFrameArguments& incoming) {
    const float* heldVelocity = velocity;
    // Native loads Z/Y/X before squaring X, Y and Z at wide precision.
    const long double z = heldVelocity[2];
    const long double y = heldVelocity[1];
    const long double x = heldVelocity[0];
    reinterpret_cast<volatile AliasFloat&>(incoming.stateOrSpeedBits) =
        static_cast<float>(::nfs::SquareRoot(x*x + y*y + z*z));

    const long double advanced = static_cast<long double>(Step(incoming)) + phase;
    const float wrap = NFS_OBJ(earlySharedFloatTen, .value);
    phase = static_cast<float>(advanced);
    // Native C0 skips wrapping both less-than and unordered replies.
    if (advanced >= wrap) phase = static_cast<float>(advanced - wrap);
    info.phaseBits = PhaseBits(phase);
}

void CarRenderConn::UpdateWeather() {
    const bool rain = reinterpret_cast<world::VehicleRenderConn*>(this)->HasRainInViews() != 0;
    const unsigned flags = weatherFlags;
    weatherFlags = rain ? (flags | 8u) : (flags & ~8u);
}

void CarRenderConn::FinishFrame() {
    if (lifecycle >= 2) {
        lifecycle = 3;
        framePending = 0;
    }
}

void CarRenderConn::UpdateIncoming(volatile RenderFrameArguments& incoming) {
    auto* owner = this;
    if (owner->lifecycle < 2) return;
    auto* info = owner->renderInfo;
    if (!info) return;
    auto* state = reinterpret_cast<RenderFrameState*>(incoming.stateOrSpeedBits);
    asm volatile("" : "+r"(owner), "+r"(info), "+r"(state) : : "memory");

    owner->PublishState(*info, *state, incoming);
    owner->PublishMotion(*info, incoming);
    unsigned heldStep = incoming.stepBits;
    asm volatile("" : "+r"(heldStep) : : "memory");
    StateStage<&UpdateCarRenderParts>(owner, heldStep, state);
    StepStage<&BuildCarRenderMotionFrame>(owner, heldStep);
    owner->UpdateWeather();
    StateStage<&UpdateCarRenderSteering>(owner, heldStep, state);

    // 756604 reads the repurposed physical first formal after steering.
    unsigned heldSpeed = incoming.stateOrSpeedBits;
    asm volatile("" : "+r"(heldSpeed) : : "memory");
    SpeedStage<&UpdateVehicleWheelFrame>(owner, heldStep, heldSpeed, state);
    SpeedStage<&UpdateCarRoadNoise>(owner, heldStep, heldSpeed, state);
    StateStage<&UpdateCarBodyAnimation>(owner, heldStep, state);
    StateStage<&UpdateCarEngineAnimation>(owner, heldStep, state);
    StepStage<&UpdateCarEnginePose>(owner, heldStep);
    UpdateCarAttachedEffects(owner, state, heldStep);
    owner->FinishFrame();
}

__attribute__((naked, noipa)) void NFS_THISCALL UpdateCarRenderConnection(
    CarRenderConn*, RenderFrameState*, unsigned) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[update]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $8"
        : : [update] "i"(&UpdateIncoming) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x007564c0, nfs::car::UpdateCarRenderConnection);
NFS_DIAGNOSTIC_CODE(0x007564c0, nfs::car::UpdateCarRenderConnection);
