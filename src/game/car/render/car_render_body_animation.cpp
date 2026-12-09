#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/cinematic_storage.h"
#include "game/render/scene/vehicle_effect_scale.h"
#include "game/car/original_data/objects.h"
#include "game/car/render/car_render_conn.h"
#include "core/hook.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high);
}

namespace nfs::car {
// The source cell becomes the lateral span, then the forward pull. The
// original amount cell becomes the lateral pull after the first mapping.
struct __attribute__((may_alias)) CarBodyAnimationArguments {
    volatile unsigned amountOrLateralPull;
    volatile unsigned sourceSpanOrForwardPull;
};
struct __attribute__((may_alias)) CarBodyResponse {
    volatile float amplitude;
    volatile float span;
    volatile float rate;
};
struct __attribute__((may_alias)) CarBodyRig {
    unsigned char unk_00[0xa0];
    volatile float lateralAmplitude;
    volatile float lateralSpan;
    volatile float lateralRate;
    CarBodyResponse forward;
    CarBodyResponse backward;
};
struct __attribute__((may_alias)) CarBodySource {
    unsigned char unk_00[0x84];
    volatile float lateralResponse;
    volatile float forwardResponse;
};
// This view borrows the same render connection; it owns neither the rig nor
// the three vectors. Only fields read by this operation are described here.
struct __attribute__((may_alias)) CarBodyPose {
    unsigned char unk_00[0x1c];
    const CarBodyRig* volatile rig;
    unsigned char unk_20[0x18];
    const volatile float* volatile velocity;
    const volatile float* volatile projection;
    unsigned char unk_40[0x2f0];
    volatile float forwardAxis[3];
    unsigned char unk_33c[4];
    volatile float lateralAxis[3];
    unsigned char unk_34c[0x24];
    volatile float angles[2];
};
static_assert(sizeof(CarBodyAnimationArguments) == 8);
static_assert(sizeof(CarBodyResponse) == 12);
static_assert(offsetof(CarBodyRig, forward) == 0xac);
static_assert(offsetof(CarBodyRig, backward) == 0xb8);
static_assert(offsetof(CarBodySource, forwardResponse) == 0x88);
static_assert(offsetof(CarBodyPose, velocity) == 0x38);
static_assert(offsetof(CarBodyPose, projection) == 0x3c);
static_assert(offsetof(CarBodyPose, forwardAxis) == 0x330);
static_assert(offsetof(CarBodyPose, lateralAxis) == 0x340);
static_assert(offsetof(CarBodyPose, angles) == 0x370);

struct CarBodyAnimationFrame {
    CarBodyPose* pose;
    const CarBodyRig* rig;
    const CarBodyResponse* response;
    volatile float sideways;
    volatile float forward;
    long double forwardWide;
    volatile float forwardAmplitude;
    volatile float forwardStep;
    volatile float lateralStep;
};

namespace {
using BodyFloat = float __attribute__((may_alias));
using BodyWord = unsigned __attribute__((may_alias));
template<class T> const volatile T& Global(std::uintptr_t address) {
    return *reinterpret_cast<const volatile T*>(address);
}
volatile BodyFloat& LateralPull(volatile CarBodyAnimationArguments& incoming) {
    return reinterpret_cast<volatile BodyFloat&>(incoming.amountOrLateralPull);
}
volatile BodyFloat& ForwardPull(volatile CarBodyAnimationArguments& incoming) {
    return reinterpret_cast<volatile BodyFloat&>(incoming.sourceSpanOrForwardPull);
}
unsigned Raw(const volatile float& value) {
    return *reinterpret_cast<const volatile BodyWord*>(&value);
}
void StoreRaw(volatile float& value, unsigned bits) {
    *reinterpret_cast<volatile BodyWord*>(&value) = bits;
}
long double SquareRoot(long double value) {
    long double result;
    asm("fsqrt" : "=t"(result) : "0"(value));
    return result;
}
// The accepted cdecl3 provider leaves its result in ST0. The native caller
// consumes that wide result without a float-return spill. Keep its three
// raw F32 words and wide reply at this small boundary; no provider is copied.
__attribute__((naked, noipa)) long double MapBodyCurveRaw(unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "pushl 16(%%ebp); pushl 12(%%ebp); pushl 8(%%ebp);"
        "call %P[map]; addl $12,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret"
        : : [map] "i"(&math::InverseLerp_401ae0) : "memory");
}
void FoldDeadzone(volatile float& stored, long double wide) {
    if (wide < Global<float>(NFS_AT(sharedFloatZero))) wide = -wide;
    if (wide < Global<float>(NFS_AT(sharedFloat0p2))) StoreRaw(stored, 0u);
}
void ApproachBodyAngle(volatile float& angle, const volatile float& target,
                       const volatile float& step) {
    if (target > angle) {
        const long double moved = static_cast<long double>(step) + angle;
        const bool remainsBelow = moved < target;
        // 74667F/7466E5 publish the rounded intermediate before selecting
        // the final reply. A target alias must observe that publication.
        angle = static_cast<float>(moved);
        if (remainsBelow) angle = static_cast<float>(moved);
        else angle = target;
    } else if (target < angle) {
        const long double moved = static_cast<long double>(angle) - step;
        const bool remainsAbove = moved > target;
        angle = static_cast<float>(moved);
        if (remainsAbove) angle = static_cast<float>(moved);
        else angle = target;
    }
}
__attribute__((noipa)) void UpdateBodyIncoming(CarRenderConn* owner,
                                             volatile CarBodyAnimationArguments* incoming) {
    owner->UpdateBodyAnimationIncoming(*incoming);
}
}  // namespace

void CarRenderConn::PrepareBodyMotion(CarBodyAnimationFrame& frame,
                                      volatile CarBodyAnimationArguments& incoming) {
    auto& pose = *frame.pose;
    const volatile float* projection = pose.projection;
    const long double lateralZ = static_cast<long double>(pose.lateralAxis[2]) * projection[2];
    frame.rig = pose.rig;
    frame.sideways = static_cast<float>(
        (lateralZ + static_cast<long double>(pose.lateralAxis[1]) * projection[1] +
         static_cast<long double>(projection[0]) * pose.lateralAxis[0]) *
        Global<float>(NFS_AT(rdata_008B4BC0)));
    frame.forwardWide =
        (static_cast<long double>(pose.forwardAxis[2]) * projection[2] +
         static_cast<long double>(pose.forwardAxis[1]) * projection[1] +
         static_cast<long double>(pose.forwardAxis[0]) * projection[0]) *
        Global<float>(NFS_AT(rdata_008B4BC0));
    frame.forward = static_cast<float>(frame.forwardWide);
    frame.response = frame.forwardWide < Global<float>(NFS_AT(sharedFloatZero))
        ? &frame.rig->backward : &frame.rig->forward;
    auto* source = reinterpret_cast<const CarBodySource*>(incoming.sourceSpanOrForwardPull);
    asm volatile("" : "+r"(source) : : "memory");
    frame.forwardAmplitude = static_cast<float>(
        static_cast<long double>(source->forwardResponse) * frame.response->amplitude *
        Global<float>(NFS_AT(rdata_008AAE90)));
    frame.forwardStep = static_cast<float>(
        static_cast<long double>(LateralPull(incoming)) * frame.response->rate *
        Global<float>(NFS_AT(rdata_008AAE90)));
    // The original source pointer has been held before its actual cell is
    // overwritten at 746552. The amount is reread after that store.
    ForwardPull(incoming) = static_cast<float>(
        static_cast<long double>(source->lateralResponse) * frame.rig->lateralAmplitude *
        Global<float>(NFS_AT(rdata_008AAE90)));
    frame.lateralStep = static_cast<float>(
        static_cast<long double>(LateralPull(incoming)) * frame.rig->lateralRate *
        Global<float>(NFS_AT(rdata_008AAE90)));
    FoldDeadzone(frame.sideways, frame.sideways);
    FoldDeadzone(frame.forward, frame.forwardWide);
}

void CarRenderConn::MapBodyPulls(CarBodyAnimationFrame& frame,
                                 volatile CarBodyAnimationArguments& incoming) {
    const unsigned highLateral = Raw(frame.rig->lateralSpan);
    volatile float lowLateral = static_cast<float>(-static_cast<long double>(frame.rig->lateralSpan));
    long double mapped = MapBodyCurveRaw(Raw(frame.sideways), Raw(lowLateral), highLateral) -
                         Global<float>(NFS_AT(sharedGeneralHalf));
    // High is held before publishing the first pull. Low reads the profile
    // again afterwards, matching 7465DD /7465ED /7465F1 even when aliased.
    const unsigned highForward = Raw(frame.response->span);
    mapped *= ForwardPull(incoming);
    LateralPull(incoming) = static_cast<float>(mapped + mapped);
    volatile float lowForward = static_cast<float>(-static_cast<long double>(frame.response->span));
    volatile float forwardValue = static_cast<float>(
        static_cast<long double>(frame.forward) * Global<float>(NFS_AT(rdata_008B4BC4)));
    mapped = MapBodyCurveRaw(Raw(forwardValue), Raw(lowForward), highForward) -
             Global<float>(NFS_AT(sharedGeneralHalf));
    const volatile float* velocity = frame.pose->velocity;
    asm volatile("" : "+r"(velocity) : : "memory");
    mapped *= frame.forwardAmplitude;
    ForwardPull(incoming) = static_cast<float>(mapped + mapped);
    const long double z = velocity[2];
    const long double y = velocity[1];
    const long double x = velocity[0];
    if (SquareRoot((x * x + y * y) + z * z) < Global<float>(NFS_AT(sharedUnitAndBaseInterface))) {
        incoming.amountOrLateralPull = 0u;
        incoming.sourceSpanOrForwardPull = 0u;
    }
}

void CarRenderConn::UpdateBodyAnimationIncoming(volatile CarBodyAnimationArguments& incoming) {
    const long double baseReach = ::nfs::render::VehicleEffectScale();
    const unsigned overrideActive = Global<unsigned>(::nfs::sim::CinematicDirectorAddress());
    const volatile float reach = static_cast<float>(baseReach * Global<float>(NFS_AT(carRenderReachAndLodThreshold)));
    auto* pose = reinterpret_cast<CarBodyPose*>(this);
    if (!CanUpdateSteering(reach, overrideActive)) {
        StoreRaw(pose->angles[0], Global<unsigned>(NFS_AT(rdata_008A2FAC)));
        StoreRaw(pose->angles[1], Global<unsigned>(NFS_AT(rdata_008A2FB0)));
        return;
    }
    CarBodyAnimationFrame frame;
    frame.pose = pose;
    PrepareBodyMotion(frame, incoming);
    MapBodyPulls(frame, incoming);
    ApproachBodyAngle(pose->angles[0], LateralPull(incoming), frame.lateralStep);
    ApproachBodyAngle(pose->angles[1], ForwardPull(incoming), frame.forwardStep);
}

__attribute__((naked, noipa)) void NFS_THISCALL UpdateCarBodyAnimation(
    CarRenderConn*, unsigned, RenderFrameState*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[update]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $8"
        : : [update] "i"(&UpdateBodyIncoming) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00746440, nfs::car::UpdateCarBodyAnimation);
NFS_DIAGNOSTIC_CODE(0x00746440, nfs::car::UpdateCarBodyAnimation);
