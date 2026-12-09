#include "game/car/render/car_render_conn.h"
#include "game/math/transforms/transform.h"
#include "core/hook.h"
#include <bit>

namespace nfs::math {
void MatrixToTurns(const void*, void*);
void* eMulVector(void*, const void*, const void*);
}

namespace nfs::car {
// Motion-facing portions of the existing connection and render-info record.
// These views borrow storage; building a frame allocates and owns nothing.
struct __attribute__((may_alias)) RenderKinematics {
    unsigned char unk_00[0x10];
    volatile float previousVelocity[3];
    unsigned char unk_1c[4];
    volatile float angularVelocity[3];
    unsigned char unk_2c[4];
    volatile float velocityDelta[3];
};
struct __attribute__((may_alias)) CarMotionState {
    unsigned char unk_00[0x34];
    const math::Matrix4* volatile sourcePose;
    const volatile float* volatile velocity;
    unsigned char unk_3c[8];
    RenderKinematics* volatile kinematics;
    unsigned char unk_48[8];
    volatile unsigned anchorBits[4];
    unsigned char unk_60[0x2d0];
    math::Matrix4 pose;
};
static_assert(offsetof(RenderKinematics, previousVelocity) == 0x10);
static_assert(offsetof(RenderKinematics, angularVelocity) == 0x20);
static_assert(offsetof(RenderKinematics, velocityDelta) == 0x30);
static_assert(offsetof(CarMotionState, sourcePose) == 0x34);
static_assert(offsetof(CarMotionState, velocity) == 0x38);
static_assert(offsetof(CarMotionState, kinematics) == 0x44);
static_assert(offsetof(CarMotionState, anchorBits) == 0x50);
static_assert(offsetof(CarMotionState, pose) == 0x330);

struct RenderMotionFrame {
    CarMotionState* state;
    RenderKinematics* heldKinematics;
    const volatile unsigned* actualStep;
    unsigned anchorBits[4];
};
namespace {
using MotionWord = unsigned __attribute__((may_alias));
using MotionFloat = float __attribute__((may_alias));
const volatile MotionFloat& Step(const volatile unsigned& word) {
    return reinterpret_cast<const volatile MotionFloat&>(word);
}
unsigned Bits(const volatile float& value) {
    return *reinterpret_cast<const volatile MotionWord*>(&value);
}
void StoreRaw(volatile float& destination, unsigned word) {
    *reinterpret_cast<volatile MotionWord*>(&destination) = word;
}
// Native 739259..73927F uses ordered FCOMP/C0|C3, including unordered
// rejection. No intermediate float copy is allowed before this comparison.
bool PositiveStep(const volatile unsigned& stepBits) {
    static constexpr float zero = 0.0f;
    unsigned short status;
    asm volatile("flds %[step]; fcomps %[zero]; fnstsw %%ax"
        : "=a"(status) : [step] "m"(Step(stepBits)), [zero] "m"(zero) : "st", "cc", "memory");
    return (status & 0x4100u) == 0;
}
// Z is rounded and published first, while X/Y remain wide. A destination
// may alias subsequent source fields; do not reverse this order to XYZ.
void PublishRates(volatile float* destination, const volatile float* difference,
                  long double scale) {
    const long double x = static_cast<long double>(difference[0]) * scale;
    const long double y = static_cast<long double>(difference[1]) * scale;
    const long double z = static_cast<long double>(difference[2]) * scale;
    volatile float roundedZ = static_cast<float>(z);
    StoreRaw(destination[2], Bits(roundedZ));
    destination[0] = static_cast<float>(x);
    destination[1] = static_cast<float>(y);
}
}

void CarRenderConn::PublishMotionRates(RenderMotionFrame& frame) {
    auto& state = *frame.state;
    auto& record = *frame.heldKinematics;
    float previousTurns[4];
    float currentTurns[4];
    math::MatrixToTurns(&state.pose, previousTurns);
    math::MatrixToTurns(state.sourcePose, currentTurns);

    volatile float angleDifference[3];
    angleDifference[0] = static_cast<float>(static_cast<long double>(currentTurns[0]) - previousTurns[0]);
    angleDifference[1] = static_cast<float>(static_cast<long double>(currentTurns[1]) - previousTurns[1]);
    angleDifference[2] = static_cast<float>(static_cast<long double>(currentTurns[2]) - previousTurns[2]);
    // The original physical step is read again after both callbacks. Keep
    // the reciprocal wide and reuse it for both publications (7392DB).
    const long double inverse = 1.0L / Step(*frame.actualStep);
    const long double angularScale = static_cast<long double>(std::bit_cast<float>(0x40c90fdbu)) * inverse;
    PublishRates(record.angularVelocity, angleDifference, angularScale);

    const unsigned previousX = Bits(record.previousVelocity[0]);
    const unsigned previousY = Bits(record.previousVelocity[1]);
    const unsigned previousZ = Bits(record.previousVelocity[2]);
    const volatile float* current = state.velocity;
    const unsigned currentX = Bits(current[0]);
    const unsigned currentY = Bits(current[1]);
    const unsigned currentZ = Bits(current[2]);
    volatile float velocityDifference[3];
    velocityDifference[0] = static_cast<float>(static_cast<long double>(std::bit_cast<float>(currentX)) - std::bit_cast<float>(previousX));
    velocityDifference[1] = static_cast<float>(static_cast<long double>(std::bit_cast<float>(currentY)) - std::bit_cast<float>(previousY));
    velocityDifference[2] = static_cast<float>(static_cast<long double>(std::bit_cast<float>(currentZ)) - std::bit_cast<float>(previousZ));
    PublishRates(record.velocityDelta, velocityDifference, inverse);

    // Reacquire after rate stores. Native 739387..73939B captures Y/Z
    // through x87 before publishing raw X, then rounds Y followed by Z.
    const volatile float* fresh = state.velocity;
    const long double y = fresh[1];
    const long double z = fresh[2];
    const unsigned x = Bits(fresh[0]);
    StoreRaw(record.previousVelocity[0], x);
    record.previousVelocity[1] = static_cast<float>(y);
    record.previousVelocity[2] = static_cast<float>(z);
}

void CarRenderConn::RebaseMotionPose(RenderMotionFrame& frame) {
    auto& state = *frame.state;
    math::CopyMatrix4x4_444fe0(&state.pose, state.sourcePose);
    float carriedAnchor[4];
    math::eMulVector(carriedAnchor, state.sourcePose, frame.anchorBits);
    auto& x = reinterpret_cast<volatile MotionFloat&>(state.pose.rows[3][0]);
    auto& y = reinterpret_cast<volatile MotionFloat&>(state.pose.rows[3][1]);
    auto& z = reinterpret_cast<volatile MotionFloat&>(state.pose.rows[3][2]);
    x = static_cast<float>(static_cast<long double>(x) - carriedAnchor[0]);
    y = static_cast<float>(static_cast<long double>(y) - carriedAnchor[1]);
    z = static_cast<float>(static_cast<long double>(z) - carriedAnchor[2]);
}

void CarRenderConn::BuildMotionIncoming(const volatile unsigned& stepBits) {
    const bool positive = PositiveStep(stepBits);
    auto* state = reinterpret_cast<CarMotionState*>(this);
    RenderMotionFrame frame;
    frame.state = state;
    frame.actualStep = &stepBits;
    frame.anchorBits[0] = state->anchorBits[0];
    frame.anchorBits[1] = state->anchorBits[1];
    frame.anchorBits[2] = state->anchorBits[2];
    frame.anchorBits[3] = state->anchorBits[3];
    frame.heldKinematics = state->kinematics;
    if (positive) PublishMotionRates(frame);
    RebaseMotionPose(frame);
}

namespace {
__attribute__((noipa)) void BuildMotionIncoming(CarRenderConn* owner,
                                               const volatile unsigned* stepBits) {
    owner->BuildMotionIncoming(*stepBits);
}
}
// Native 739250 borrows the same S+4 cell for its initial gate and late
// reciprocal. This minimal adapter retains that physical cell and RET4.
__attribute__((naked, noipa)) void NFS_THISCALL BuildCarRenderMotionFrame(
    CarRenderConn*, unsigned) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[build]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $4"
        : : [build] "i"(&BuildMotionIncoming) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00739250, nfs::car::BuildCarRenderMotionFrame);
NFS_DIAGNOSTIC_CODE(0x00739250, nfs::car::BuildCarRenderMotionFrame);
