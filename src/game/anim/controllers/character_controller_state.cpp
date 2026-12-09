#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/anim/controllers/animation_clock.h"
#include "game/anim/controllers/character_controller.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
}  // namespace

void CAnimCtrl::Reset() { ResetPlayback(); }

void CAnimCtrl::SetLoopRange(int first, int second) {
    const volatile unsigned words[] = {static_cast<unsigned>(first), static_cast<unsigned>(second)};
    unsigned capturedSecond;
    SetLoopRangeArguments(words, capturedSecond);
}

unsigned CAnimCtrl::SetLoopRangeArguments(const volatile unsigned* words, unsigned& capturedSecond) {
    unsigned firstWord, secondWord;
    // Signed FILD and the raw argument reloads straddle stores that may alias
    // the incoming cells. Keep the first product wide until its sole FST32.
    asm volatile(
        "fildl (%[words]); movl %[flags],%%eax; movl 4(%[words]),%%edx; "
        "orl $0x40,%%eax; fmuls %[speed]; movl %%eax,%[flags]; "
        "movl (%[words]),%%eax; movl %%eax,%[first]; fstps %[firstScaled]; "
        "movl %%edx,%[second]; fildl 4(%[words]); fmuls %[speed]; fstps %[secondScaled]"
        : "=&a"(firstWord), "=&d"(secondWord), [flags] "+m"(flags),
          [first] "=m"(loopStartFrame), [firstScaled] "=m"(rangeStart),
          [second] "=m"(loopEndFrame), [secondScaled] "=m"(rangeEnd)
        : [words] "S"(words), [speed] "m"(speed)
        : "memory", "cc", "st");
    capturedSecond = secondWord;
    return firstWord;
}

void CAnimCtrl::Step() { StepStatus(); }

unsigned short CAnimCtrl::StepStatus() {
    unsigned short status;
    // FST keeps the unrounded sum on ST0 for the comparison. A C++ float
    // temporary here would compare the rounded cursor instead.
    asm volatile(
        "flds %[increment]; fmuls %[speed]; fadds %[cursor]; fsts %[cursor]; "
        "fcomps %[length]; fnstsw %%ax; testb $0x41,%%ah; jne 1f; "
        "movl $0,%[cursor]; 1:"
        : "=&a"(status), [cursor] "+m"(cursor)
        : [increment] "m"(Constant(NFS_AT(data_008EC2A8))),
          [speed] "m"(speed), [length] "m"(length)
        : "memory", "cc", "st");
    return status;
}

long double CAnimCtrl::GetFrameCursor() const {
    const long double value = cursor;
    // Materialize the numerator before reading the divisor, as in the original x87 path.
    asm volatile("" :: "t"(value) : "memory");
    const long double rate = speed;
    const long double frame = value / rate;
    asm volatile("" :: "t"(frame) : "memory");
    return frame * Constant(NFS_AT(sharedFloatOneThirtieth));
}

void CAnimCtrl::SetFrameCursor(float frames) {
    const volatile float cell = frames;
    SetFrameCursorArgument(cell);
}

void CAnimCtrl::SetFrameCursorArgument(const volatile float& frames) {
    const long double value = frames;
    const long double scaled = value * speed;
    asm volatile("" :: "t"(scaled) : "memory");
    cursor = scaled * AnimationFramesPerSecond();
}

long double CAnimCtrl::GetFrameLength() const {
    const long double value = length;
    // Materialize the numerator before reading the divisor, as in the original x87 path.
    asm volatile("" :: "t"(value) : "memory");
    const long double rate = speed;
    const long double frame = value / rate;
    asm volatile("" :: "t"(frame) : "memory");
    return frame * Constant(NFS_AT(sharedFloatOneThirtieth));
}
}  // namespace nfs::anim

#else
#include "game/anim/controllers/animation_clock.h"
#include "game/anim/controllers/character_controller.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::anim {
void CAnimCtrl::ResetPlayback() {
    channels[0] = nullptr;
    channels[1] = nullptr;
    channels[2] = nullptr;
    channels[3] = nullptr;
    flags = 0;
    unknown38 = 0;
    unknown3c = 0;
    rangeStartWord = 0;
    rangeEndWord = 0;
    unknown58 = 0;
    unknown5c = 0;
    speedWord = 0x3f800000u;
    lengthWord = 0;
    lastPoseTime = 0;
    frameStamp = 0;
    cursorWord = 0;
    firstBlendSpanWord = 0;
    secondBlendSpanWord = 0;
    channelReady = 0;
    secondBlendTimeWord = 0;
    firstBlendTimeWord = 0;
    directionState = 0;
    unknown10 = 0;
    unknown0c = 0;
}
namespace {
inline constexpr float kFrameScale = .033333335f;
template <class Real>
unsigned Compare(Real left, float right) {
    return left > right ? 0u : left < right ? 0x100u : left == right ? 0x4000u : 0x4500u;
}
}  // namespace

void CAnimCtrl::Reset() {
    return math::WithPrecision([&]<class Real>() -> void { ResetPlayback(); });
}

void CAnimCtrl::SetLoopRange(int first, int second) {
    return math::WithPrecision([&]<class Real>() -> void {
        const volatile unsigned words[] = {static_cast<unsigned>(first),
                                           static_cast<unsigned>(second)};
        unsigned capturedSecond;
        SetLoopRangeArguments(words, capturedSecond);
    });
}

unsigned CAnimCtrl::SetLoopRangeArguments(const volatile unsigned* words,
                                          unsigned& capturedSecond) {
    return math::WithPrecision([&]<class Real>() -> unsigned {
        const math::Calculation firstProduct =
            math::IntegerFloatProduct<Real>(int(words[0]), speed);
        const unsigned heldFlags = flags, second = words[1];
        flags = heldFlags | 0x40u;
        const unsigned first = words[0];
        loopStartFrame = first;
        rangeStart = firstProduct;
        loopEndFrame = second;
        rangeEnd = math::IntegerFloatProduct<Real>(int(words[1]), speed);
        capturedSecond = second;
        return first;
    });
}

void CAnimCtrl::Step() {
    return math::WithPrecision([&]<class Real>() -> void { StepStatus(); });
}

unsigned short CAnimCtrl::StepStatus() {
    return math::WithPrecision([&]<class Real>() -> unsigned short {
        const Real delta = Real(*manualStep) * speed;
        const Real next = delta + cursor;
        cursor = next;
        const auto status = Compare(next, length);
        if ((status & 0x4100u) == 0) cursorWord = 0;
        return status;
    });
}

math::Calculation CAnimCtrl::GetFrameCursor() const {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const Real value = cursor;
        // Materialize the numerator before reading the divisor, as in the original x87
        // path.
        asm volatile("" ::"x"(value) : "memory");
        const Real rate = speed;
        const Real frame = value / rate;
        asm volatile("" ::"x"(frame) : "memory");
        return frame * kFrameScale;
    });
}

void CAnimCtrl::SetFrameCursor(float frames) {
    return math::WithPrecision([&]<class Real>() -> void {
        const volatile float cell = frames;
        SetFrameCursorArgument(cell);
    });
}

void CAnimCtrl::SetFrameCursorArgument(const volatile float& frames) {
    return math::WithPrecision([&]<class Real>() -> void {
        const Real value = frames;
        const Real scaled = value * speed;
        asm volatile("" ::"x"(scaled) : "memory");
        cursor = scaled * AnimationFramesPerSecond();
    });
}

math::Calculation CAnimCtrl::GetFrameLength() const {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const Real value = length;
        // Materialize the numerator before reading the divisor, as in the original x87
        // path.
        asm volatile("" ::"x"(value) : "memory");
        const Real rate = speed;
        const Real frame = value / rate;
        asm volatile("" ::"x"(frame) : "memory");
        return frame * kFrameScale;
    });
}
}  // namespace nfs::anim
#endif
