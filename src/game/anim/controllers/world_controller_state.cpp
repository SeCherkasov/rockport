#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/anim/controllers/animation_clock.h"
#include "game/anim/controllers/world_controller.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

const volatile float& WorldAnimationStepSeconds() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return Constant(0x00893340u);
#else
static constexpr float stepSeconds = 0.08f;
return stepSeconds;
#endif
}

long double ScaleFrame(int frame, const volatile float& speed,
                       const volatile float& rate) {
    const long double value = frame;
    asm volatile("" ::"t"(value) : "memory");
    const long double scaled = value * speed;
    asm volatile("" ::"t"(scaled) : "memory");
    return scaled * rate;
}

template <unsigned EnableBit>
unsigned BlendThreshold(const CWorldAnimCtrl& controller, const volatile float& time,
                        const volatile float& span) {
    unsigned result;
    // Keep the position wide across the enable gate and both ordered compares.
    // FNSTSW replaces AX, while the false/true result replaces AL alone.
    asm volatile(
        "movl %[flags],%%eax; testb $0x40,%%al; jz 1f; "
        "fildl %[last]; fmuls %[speed]; fmuls %[rate]; jmp 2f; "
        "1: flds %[length]; 2: testl $%c[enabled],%%eax; jz 4f; "
        "flds %[speed]; fmuls %[rate]; fmuls %[time]; fmuls %[scale]; "
        "flds %[span]; fmuls %[scale]; fcompp; fnstsw %%ax; "
        "testb $0x41,%%ah; jne 4f; fcomps %[cursor]; fnstsw %%ax; "
        "testb $0x41,%%ah; jne 5f; movb $1,%%al; jmp 6f; "
        "4: fstp %%st(0); 5: xorb %%al,%%al; 6:"
        : "=&a"(result)
        : [flags] "m"(controller.flags), [last] "m"(controller.lastFrame),
          [speed] "m"(controller.speed), [rate] "m"(controller.frameRate),
          [length] "m"(controller.length), [time] "m"(time), [span] "m"(span),
          [scale] "m"(AnimationFramesPerSecond()), [cursor] "m"(controller.cursor),
          [enabled] "i"(EnableBit)
        : "memory", "cc", "st", "st(1)", "st(2)");
    return result;
}
}  // namespace

void CWorldAnimCtrl::Reset() { ResetPlayback(); }

void CWorldAnimCtrl::SetLoopRange(int first, int second) {
    const volatile unsigned words[] = {static_cast<unsigned>(first),
                                       static_cast<unsigned>(second)};
    unsigned capturedSecond;
    SetLoopRangeArguments(words, capturedSecond);
}

unsigned CWorldAnimCtrl::SetLoopRangeArguments(const volatile unsigned* words,
                                               unsigned& capturedSecond) {
    const unsigned oldFlags = flags;
    const unsigned second = words[1];
    flags = oldFlags | 0x40;
    const unsigned first = words[0];
    firstFrameWord = first;
    lastFrameWord = second;
    capturedSecond = second;
    return first;
}

long double CWorldAnimCtrl::GetLoopStartTime() const {
    return ScaleFrame(firstFrame, speed, frameRate);
}

long double CWorldAnimCtrl::GetLoopEndTime() const {
    return ScaleFrame(lastFrame, speed, frameRate);
}

void CWorldAnimCtrl::Step() { StepStatus(); }

unsigned short CWorldAnimCtrl::StepStatus() {
    unsigned short status;
    // The native comparison uses the wide sum retained after FST32.
    asm volatile(
        "flds %[speed]; fmuls %[rate]; fmuls %[step]; fadds %[cursor]; "
        "fsts %[cursor]; fcomps %[length]; fnstsw %%ax; "
        "testb $0x41,%%ah; jne 1f; movl $0,%[cursor]; 1:"
        : "=&a"(status), [cursor] "+m"(cursor)
        : [speed] "m"(speed), [rate] "m"(frameRate),
          [step] "m"(WorldAnimationStepSeconds()), [length] "m"(length)
        : "memory", "cc", "st");
    return status;
}

void CWorldAnimCtrl::HoldAtEnd() { HoldAtEndResult(); }

unsigned CWorldAnimCtrl::HoldAtEndResult() {
    const unsigned heldLength = lengthWord;
    cursorWord = heldLength;
    playbackState = 2;
    directionState = 1;
    return heldLength;
}

void CWorldAnimCtrl::HoldAtStart() {
    cursorWord = 0;
    playbackState = 2;
    directionState = 0;
}

bool CWorldAnimCtrl::IsFirstBlendReady() const {
    return (FirstBlendResult() & 0xff) != 0;
}

bool CWorldAnimCtrl::IsSecondBlendReady() const {
    return (SecondBlendResult() & 0xff) != 0;
}

unsigned CWorldAnimCtrl::FirstBlendResult() const {
    return BlendThreshold<0x80>(*this, firstBlendTime, firstBlendSpan);
}

unsigned CWorldAnimCtrl::SecondBlendResult() const {
    return BlendThreshold<0x100>(*this, secondBlendTime, secondBlendSpan);
}

long double CWorldAnimCtrl::GetFrameCursor() const {
    const long double value = cursor;
    asm volatile("" ::"t"(value) : "memory");
    const long double numerator = value * Constant(NFS_AT(sharedFloatOneThirtieth));
    asm volatile("" ::"t"(numerator) : "memory");
    const long double capturedSpeed = speed;
    asm volatile("" ::"t"(capturedSpeed) : "memory");
    const long double denominator = capturedSpeed * frameRate;
    asm volatile("" ::"t"(denominator) : "memory");
    return numerator / denominator;
}

void CWorldAnimCtrl::SetFrameCursor(float frames) {
    const volatile float cell = frames;
    SetFrameCursorArgument(cell);
}

void CWorldAnimCtrl::SetFrameCursorArgument(const volatile float& frames) {
    const long double capturedSpeed = speed;
    asm volatile("" ::"t"(capturedSpeed) : "memory");
    const long double rate = capturedSpeed * frameRate;
    asm volatile("" ::"t"(rate) : "memory");
    const long double scaled = rate * frames;
    asm volatile("" ::"t"(scaled) : "memory");
    cursor = scaled * AnimationFramesPerSecond();
}

long double CWorldAnimCtrl::GetFrameLength() const {
    const long double value = length;
    asm volatile("" ::"t"(value) : "memory");
    const long double numerator = value * Constant(NFS_AT(sharedFloatOneThirtieth));
    asm volatile("" ::"t"(numerator) : "memory");
    const long double capturedSpeed = speed;
    asm volatile("" ::"t"(capturedSpeed) : "memory");
    const long double denominator = capturedSpeed * frameRate;
    asm volatile("" ::"t"(denominator) : "memory");
    return numerator / denominator;
}
}  // namespace nfs::anim

#else
#include "game/anim/controllers/animation_clock.h"
#include "game/anim/controllers/world_controller.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::anim {
void CWorldAnimCtrl::ResetPlayback() {
    channels[0] = nullptr;
    channels[1] = nullptr;
    channels[2] = nullptr;
    channels[3] = nullptr;
    flags = 0;
    firstFrame = 0;
    lastFrame = 0;
    unknown54 = 0;
    unknown58 = 0;
    speedWord = 0x3f800000u;
    lengthWord = 0;
    cursorWord = 0;
    firstBlendSpanWord = 0;
    secondBlendSpanWord = 0;
    channelReady = 0;
    secondBlendTimeWord = 0;
    firstBlendTimeWord = 0;
    directionState = 0;
    playbackState = 0;
    unknown0c = 0;
    frameRateWord = 0x3f800000u;
}
namespace {
inline constexpr float kFrameScale = .033333335f;
template <class Real>
unsigned Compare(Real left, float right) {
    return left > right ? 0u : left < right ? 0x100u : left == right ? 0x4000u : 0x4500u;
}
template <unsigned EnableBit>
unsigned BlendThreshold(const CWorldAnimCtrl& c, const volatile float& time,
                        const volatile float& span) {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        const unsigned flags = c.flags;
        const Real high =
            (flags & 0x40u)
                ? Real(math::IntegerFloatProduct<Real>(c.lastFrame, c.speed)) *
                      c.frameRate
                : Real(c.length);
        if (!(flags & EnableBit)) return 0;
        const Real speed = Real(c.speed) * c.frameRate;
        const Real blend = speed * time * AnimationFramesPerSecond();
        const Real extent = Real(span) * AnimationFramesPerSecond();
        return extent > blend && high > c.cursor;
    });
}
}  // namespace

void CWorldAnimCtrl::Reset() {
    return math::WithPrecision([&]<class Real>() -> void { ResetPlayback(); });
}

void CWorldAnimCtrl::SetLoopRange(int first, int second) {
    return math::WithPrecision([&]<class Real>() -> void {
        const volatile unsigned words[] = {static_cast<unsigned>(first),
                                           static_cast<unsigned>(second)};
        unsigned capturedSecond;
        SetLoopRangeArguments(words, capturedSecond);
    });
}

unsigned CWorldAnimCtrl::SetLoopRangeArguments(const volatile unsigned* words,
                                               unsigned& capturedSecond) {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        const unsigned oldFlags = flags;
        const unsigned second = words[1];
        flags = oldFlags | 0x40;
        const unsigned first = words[0];
        firstFrameWord = first;
        lastFrameWord = second;
        capturedSecond = second;
        return first;
    });
}

math::Calculation CWorldAnimCtrl::GetLoopStartTime() const {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return Real(math::IntegerFloatProduct<Real>(firstFrame, speed)) * frameRate;
    });
}

math::Calculation CWorldAnimCtrl::GetLoopEndTime() const {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return Real(math::IntegerFloatProduct<Real>(lastFrame, speed)) * frameRate;
    });
}

void CWorldAnimCtrl::Step() {
    return math::WithPrecision([&]<class Real>() -> void { StepStatus(); });
}

unsigned short CWorldAnimCtrl::StepStatus() {
    return math::WithPrecision([&]<class Real>() -> unsigned short {
        const Real delta = Real(speed) * frameRate * .08f;
        const Real next = delta + cursor;
        cursor = next;
        const auto status = Compare(next, length);
        if ((status & 0x4100u) == 0) cursorWord = 0;
        return status;
    });
}

void CWorldAnimCtrl::HoldAtEnd() {
    return math::WithPrecision([&]<class Real>() -> void { HoldAtEndResult(); });
}

unsigned CWorldAnimCtrl::HoldAtEndResult() {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        const unsigned heldLength = lengthWord;
        cursorWord = heldLength;
        playbackState = 2;
        directionState = 1;
        return heldLength;
    });
}

void CWorldAnimCtrl::HoldAtStart() {
    return math::WithPrecision([&]<class Real>() -> void {
        cursorWord = 0;
        playbackState = 2;
        directionState = 0;
    });
}

bool CWorldAnimCtrl::IsFirstBlendReady() const {
    return math::WithPrecision(
        [&]<class Real>() -> bool { return (FirstBlendResult() & 0xff) != 0; });
}

bool CWorldAnimCtrl::IsSecondBlendReady() const {
    return math::WithPrecision(
        [&]<class Real>() -> bool { return (SecondBlendResult() & 0xff) != 0; });
}

unsigned CWorldAnimCtrl::FirstBlendResult() const {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        return BlendThreshold<0x80>(*this, firstBlendTime, firstBlendSpan);
    });
}

unsigned CWorldAnimCtrl::SecondBlendResult() const {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        return BlendThreshold<0x100>(*this, secondBlendTime, secondBlendSpan);
    });
}

math::Calculation CWorldAnimCtrl::GetFrameCursor() const {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const Real value = cursor;
        asm volatile("" ::"x"(value) : "memory");
        const Real numerator = value * kFrameScale;
        asm volatile("" ::"x"(numerator) : "memory");
        const Real capturedSpeed = speed;
        asm volatile("" ::"x"(capturedSpeed) : "memory");
        const Real denominator = capturedSpeed * frameRate;
        asm volatile("" ::"x"(denominator) : "memory");
        return numerator / denominator;
    });
}

void CWorldAnimCtrl::SetFrameCursor(float frames) {
    return math::WithPrecision([&]<class Real>() -> void {
        const volatile float cell = frames;
        SetFrameCursorArgument(cell);
    });
}

void CWorldAnimCtrl::SetFrameCursorArgument(const volatile float& frames) {
    return math::WithPrecision([&]<class Real>() -> void {
        const Real capturedSpeed = speed;
        asm volatile("" ::"x"(capturedSpeed) : "memory");
        const Real rate = capturedSpeed * frameRate;
        asm volatile("" ::"x"(rate) : "memory");
        const Real scaled = rate * frames;
        asm volatile("" ::"x"(scaled) : "memory");
        cursor = scaled * AnimationFramesPerSecond();
    });
}

math::Calculation CWorldAnimCtrl::GetFrameLength() const {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const Real value = length;
        asm volatile("" ::"x"(value) : "memory");
        const Real numerator = value * kFrameScale;
        asm volatile("" ::"x"(numerator) : "memory");
        const Real capturedSpeed = speed;
        asm volatile("" ::"x"(capturedSpeed) : "memory");
        const Real denominator = capturedSpeed * frameRate;
        asm volatile("" ::"x"(denominator) : "memory");
        return numerator / denominator;
    });
}
}  // namespace nfs::anim
#endif
