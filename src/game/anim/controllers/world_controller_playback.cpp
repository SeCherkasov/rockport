#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/anim/controllers/animation_clock.h"
#include "game/anim/controllers/world_controller.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstring>
namespace nfs::math { long double FMod_45dac0(float, float); }
namespace nfs::anim {
namespace {
typedef float AliasedFloat __attribute__((may_alias));
long double Wide(float value) { return value; }
float Narrow(long double value) { volatile float result = value; return result; }
float Constant(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
using Fold = long double(float, float);
}
void CWorldAnimCtrl::Seek(float time) {
    unsigned word; std::memcpy(&word, &time, 4); SeekWord(word);
}
void CWorldAnimCtrl::SeekWord(unsigned timeWord) { volatile unsigned word = timeWord; SeekArgument(word); }
void CWorldAnimCtrl::SeekArgument(volatile unsigned& word) {
    cursorWord = word;
    directionState = 0;
    secondBlendTimeWord = 0;
    const unsigned capturedFlags = flags;
    if ((capturedFlags & 0x10u) == 0) return;
    long double end;
    if ((capturedFlags & 0x40u) != 0) {
        const int frame = lastFrame;
        const float capturedSpeed = speed;
        const long double scaled = static_cast<long double>(frame) * capturedSpeed;
        const float capturedRate = frameRate;
        end = scaled * capturedRate;
    } else end = length;
    const float time = *reinterpret_cast<const volatile AliasedFloat*>(&word);
    if (Wide(time) > end) {
        const float again = *reinterpret_cast<const volatile AliasedFloat*>(&word);
        long double input = Wide(again);
        directionState = 1;
        asm volatile("" : "+t"(input) : : "memory");
        cursor = Narrow(end - (input - end));
    }
}
long double CWorldAnimCtrl::FramePosition(int frame) {
    const float rate = frameRate;
    const long double scaled = static_cast<long double>(frame) * rate;
    const float capturedSpeed = speed;
    return scaled * capturedSpeed;
}
int CWorldAnimCtrl::Advance(float elapsed) {
    unsigned raw; std::memcpy(&raw, &elapsed, 4); return AdvanceWord(raw);
}
int CWorldAnimCtrl::AdvanceWord(unsigned elapsedWord) {
    volatile unsigned actual = elapsedWord; return AdvanceArgument(actual);
}
int CWorldAnimCtrl::AdvanceArgument(volatile unsigned& actual) {
    const float rate = frameRate;
    unsigned entry = flags;
    const float capturedSpeed = speed;
    const long double wideSpeed = Wide(rate) * capturedSpeed;
    const float roundedSpeed = Narrow(wideSpeed);
    const float elapsed = *reinterpret_cast<const volatile AliasedFloat*>(&actual);
    const float step = Narrow((wideSpeed * elapsed) * AnimationFramesPerSecond());
    const float firstTime = firstBlendTime;
    const float turnA = Narrow((Wide(roundedSpeed) * firstTime) * AnimationFramesPerSecond());
    const float firstSpan = firstBlendSpan;
    const float stopA = Narrow(Wide(firstSpan) * AnimationFramesPerSecond());
    const float secondTime = secondBlendTime;
    const float turnB = Narrow((Wide(roundedSpeed) * secondTime) * AnimationFramesPerSecond());
    const float secondSpan = secondBlendSpan;
    const float stopB = Narrow(Wide(secondSpan) * AnimationFramesPerSecond());
    const bool fenced = (entry & 0x40u) != 0;
    float span;
    if (fenced) {
        const int upper = lastFrame;
        const long double high = FramePosition(upper);
        const int lower = firstFrame;
        const long double low = FramePosition(lower);
        span = Narrow(high - low);
    } else span = length;
    const float low = fenced ? Narrow(FramePosition(firstFrame)) : 0.0f;
    const float high = fenced ? Narrow(FramePosition(lastFrame)) : length;
    const bool marksEnd = (entry & 0x800u) != 0;
    bool forward = (entry & 8u) != 0;
    auto& wraps = *reinterpret_cast<volatile unsigned char*>(&actual);
    wraps = ((entry & 0x20u) != 0 && !marksEnd) ? 1 : 0;
    bool backward = (entry & 0x10u) != 0;
    if (forward && backward) {
        entry &= ~0x10u; backward = false; flags = entry;
    } else if (!forward && !backward) {
        entry |= 8u; forward = true; flags = entry;
    }
    const unsigned live = flags;
    bool blendA = false;
    if ((live & 0x80u) != 0 && turnA < stopA) blendA = cursor < high;
    bool blendB = false;
    if ((live & 0x100u) != 0 && turnB < stopB) blendB = cursor < high;
    const int state = playbackState;
    const float where = cursor;
    if (state != 1) return 0;
    if (blendA) {
        const volatile long double moved = Wide(turnA) + step;
        const float rounded = Narrow(moved);
        long double carried = where;
        if (moved > stopA) carried = Named<Fold>(&math::FMod_45dac0)(rounded, stopA) + where;
        const long double normalized = Wide(rounded) / roundedSpeed;
        firstBlendTime = Narrow(normalized * Constant(NFS_AT(sharedFloatOneThirtieth)));
        cursor = Narrow(carried);
        return 0;
    }
    if (blendB) {
        const volatile long double moved = Wide(turnB) + step;
        const float rounded = Narrow(moved);
        long double carried = where;
        if (moved > stopB) carried = Named<Fold>(&math::FMod_45dac0)(rounded, stopB) + where;
        const long double normalized = Wide(rounded) / roundedSpeed;
        secondBlendTime = Narrow(normalized * Constant(NFS_AT(sharedFloatOneThirtieth)));
        cursor = Narrow(carried);
        return 0;
    }
    if (forward) {
        if ((flags & 0x1000u) != 0) {
            const long double moved = Wide(where) - step;
            if (moved < low) {
                if (wraps != 0) {
                    const long double wrapped = moved + span;
                    asm volatile("" : : "t"(wrapped) : "memory");
                    secondBlendTimeWord = 0; cursor = Narrow(wrapped); return 0;
                }
                cursor = low; return 1;
            }
            cursor = Narrow(moved); return 0;
        }
        const long double moved = Wide(where) + step;
        if (moved > high) {
            if (wraps != 0) {
                const long double wrapped = moved - span;
                asm volatile("" : : "t"(wrapped) : "memory");
                secondBlendTimeWord = 0; cursor = Narrow(wrapped); return 0;
            }
            cursor = high; return 1;
        }
        cursor = Narrow(moved); return 0;
    }
    if (backward) {
        const unsigned leg = directionState;
        if (leg == 0) {
            const long double moved = Wide(where) + step;
            if (moved > high) {
                if (marksEnd) playbackState = 2;
                long double overshoot = moved - high;
                asm volatile("" : "+t"(overshoot) : : "memory");
                directionState = 1;
                cursor = Narrow(Wide(high) - overshoot); return 0;
            }
            cursor = Narrow(moved); return 0;
        }
        if (leg == 1) {
            const long double moved = Wide(where) - step;
            if (moved < low) {
                if (marksEnd) playbackState = 2;
                cursor = low; directionState = 0; secondBlendTimeWord = 0; return 0;
            }
            cursor = Narrow(moved); return 0;
        }
    }
    cursor = where; return 0;
}
}  // namespace nfs::anim

#else
#include <cstring>

#include "game/anim/controllers/animation_clock.h"
#include "game/anim/controllers/world_controller.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::math {
Calculation FMod_45dac0(float, float);
}
namespace nfs::anim {
namespace {
typedef float AliasedFloat __attribute__((may_alias));
template <class Real>
Real Wide(float value) {
    return value;
}
float Narrow(math::Calculation value) {
    volatile float result = value;
    return result;
}
inline constexpr float kFrameScale = .033333335f;

}  // namespace
void CWorldAnimCtrl::Seek(float time) {
    return math::WithPrecision([&]<class Real>() -> void {
        unsigned word;
        std::memcpy(&word, &time, 4);
        SeekWord(word);
    });
}
void CWorldAnimCtrl::SeekWord(unsigned timeWord) {
    return math::WithPrecision([&]<class Real>() -> void {
        volatile unsigned word = timeWord;
        SeekArgument(word);
    });
}
void CWorldAnimCtrl::SeekArgument(volatile unsigned& word) {
    return math::WithPrecision([&]<class Real>() -> void {
        cursorWord = word;
        directionState = 0;
        secondBlendTimeWord = 0;
        const unsigned capturedFlags = flags;
        if ((capturedFlags & 0x10u) == 0) return;
        Real end;
        if ((capturedFlags & 0x40u) != 0) {
            const int frame = lastFrame;
            const float capturedSpeed = speed;
            const Real scaled = math::IntegerFloatProduct<Real>(frame, capturedSpeed);
            const float capturedRate = frameRate;
            end = scaled * capturedRate;
        } else
            end = length;
        const float time = *reinterpret_cast<const volatile AliasedFloat*>(&word);
        if (Wide<Real>(time) > end) {
            const float again = *reinterpret_cast<const volatile AliasedFloat*>(&word);
            Real input = Wide<Real>(again);
            directionState = 1;
            asm volatile("" : "+x"(input)::"memory");
            cursor = Narrow(end - (input - end));
        }
    });
}
math::Calculation CWorldAnimCtrl::FramePosition(int frame) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const float rate = frameRate;
        const Real scaled = math::IntegerFloatProduct<Real>(frame, rate);
        const float capturedSpeed = speed;
        return scaled * capturedSpeed;
    });
}
int CWorldAnimCtrl::Advance(float elapsed) {
    return math::WithPrecision([&]<class Real>() -> int {
        unsigned raw;
        std::memcpy(&raw, &elapsed, 4);
        return AdvanceWord(raw);
    });
}
int CWorldAnimCtrl::AdvanceWord(unsigned elapsedWord) {
    return math::WithPrecision([&]<class Real>() -> int {
        volatile unsigned actual = elapsedWord;
        return AdvanceArgument(actual);
    });
}
int CWorldAnimCtrl::AdvanceArgument(volatile unsigned& actual) {
    return math::WithPrecision([&]<class Real>() -> int {
        const float rate = frameRate;
        unsigned entry = flags;
        const float capturedSpeed = speed;
        const Real wideSpeed = Wide<Real>(rate) * capturedSpeed;
        const float roundedSpeed = Narrow(wideSpeed);
        const float elapsed = *reinterpret_cast<const volatile AliasedFloat*>(&actual);
        const float step = Narrow((wideSpeed * elapsed) * AnimationFramesPerSecond());
        const float firstTime = firstBlendTime;
        const float turnA =
            Narrow((Wide<Real>(roundedSpeed) * firstTime) * AnimationFramesPerSecond());
        const float firstSpan = firstBlendSpan;
        const float stopA = Narrow(Wide<Real>(firstSpan) * AnimationFramesPerSecond());
        const float secondTime = secondBlendTime;
        const float turnB =
            Narrow((Wide<Real>(roundedSpeed) * secondTime) * AnimationFramesPerSecond());
        const float secondSpan = secondBlendSpan;
        const float stopB = Narrow(Wide<Real>(secondSpan) * AnimationFramesPerSecond());
        const bool fenced = (entry & 0x40u) != 0;
        float span;
        if (fenced) {
            const int upper = lastFrame;
            const Real high = FramePosition(upper);
            const int lower = firstFrame;
            const Real low = FramePosition(lower);
            span = Narrow(high - low);
        } else
            span = length;
        const float low = fenced ? Narrow(FramePosition(firstFrame)) : 0.0f;
        const float high = fenced ? Narrow(FramePosition(lastFrame)) : length;
        const bool marksEnd = (entry & 0x800u) != 0;
        bool forward = (entry & 8u) != 0;
        auto& wraps = *reinterpret_cast<volatile unsigned char*>(&actual);
        wraps = ((entry & 0x20u) != 0 && !marksEnd) ? 1 : 0;
        bool backward = (entry & 0x10u) != 0;
        if (forward && backward) {
            entry &= ~0x10u;
            backward = false;
            flags = entry;
        } else if (!forward && !backward) {
            entry |= 8u;
            forward = true;
            flags = entry;
        }
        const unsigned live = flags;
        bool blendA = false;
        if ((live & 0x80u) != 0 && turnA < stopA) blendA = cursor < high;
        bool blendB = false;
        if ((live & 0x100u) != 0 && turnB < stopB) blendB = cursor < high;
        const int state = playbackState;
        const float where = cursor;
        if (state != 1) return 0;
        if (blendA) {
            const volatile Real moved = Wide<Real>(turnA) + step;
            const float rounded = Narrow(moved);
            Real carried = where;
            if (moved > stopA) carried = math::FMod_45dac0(rounded, stopA) + where;
            const Real normalized = Wide<Real>(rounded) / roundedSpeed;
            firstBlendTime = Narrow(normalized * kFrameScale);
            cursor = Narrow(carried);
            return 0;
        }
        if (blendB) {
            const volatile Real moved = Wide<Real>(turnB) + step;
            const float rounded = Narrow(moved);
            Real carried = where;
            if (moved > stopB) carried = math::FMod_45dac0(rounded, stopB) + where;
            const Real normalized = Wide<Real>(rounded) / roundedSpeed;
            secondBlendTime = Narrow(normalized * kFrameScale);
            cursor = Narrow(carried);
            return 0;
        }
        if (forward) {
            if ((flags & 0x1000u) != 0) {
                const Real moved = Wide<Real>(where) - step;
                if (moved < low) {
                    if (wraps != 0) {
                        const Real wrapped = moved + span;
                        asm volatile("" ::"x"(wrapped) : "memory");
                        secondBlendTimeWord = 0;
                        cursor = Narrow(wrapped);
                        return 0;
                    }
                    cursor = low;
                    return 1;
                }
                cursor = Narrow(moved);
                return 0;
            }
            const Real moved = Wide<Real>(where) + step;
            if (moved > high) {
                if (wraps != 0) {
                    const Real wrapped = moved - span;
                    asm volatile("" ::"x"(wrapped) : "memory");
                    secondBlendTimeWord = 0;
                    cursor = Narrow(wrapped);
                    return 0;
                }
                cursor = high;
                return 1;
            }
            cursor = Narrow(moved);
            return 0;
        }
        if (backward) {
            const unsigned leg = directionState;
            if (leg == 0) {
                const Real moved = Wide<Real>(where) + step;
                if (moved > high) {
                    if (marksEnd) playbackState = 2;
                    Real overshoot = moved - high;
                    asm volatile("" : "+x"(overshoot)::"memory");
                    directionState = 1;
                    cursor = Narrow(Wide<Real>(high) - overshoot);
                    return 0;
                }
                cursor = Narrow(moved);
                return 0;
            }
            if (leg == 1) {
                const Real moved = Wide<Real>(where) - step;
                if (moved < low) {
                    if (marksEnd) playbackState = 2;
                    cursor = low;
                    directionState = 0;
                    secondBlendTimeWord = 0;
                    return 0;
                }
                cursor = Narrow(moved);
                return 0;
            }
        }
        cursor = where;
        return 0;
    });
}
}  // namespace nfs::anim
#endif
