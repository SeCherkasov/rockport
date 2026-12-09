#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/anim/controllers/animation_clock.h"
#include "game/anim/controllers/character_controller.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstring>
namespace nfs::math { long double FMod_45dac0(float, float); }
namespace nfs::anim {
namespace {
long double Wide(float value) { return value; }
float Narrow(long double value) { volatile float result = value; return result; }
float Constant(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
using FoldFn = long double(float, float);
}
int CAnimCtrl::Advance(float elapsed) {
    unsigned raw; std::memcpy(&raw, &elapsed, 4);
    return AdvanceWord(raw);
}
int CAnimCtrl::AdvanceWord(unsigned elapsedWord) {
    volatile unsigned actual = elapsedWord;
    return AdvanceArgument(actual);
}
int CAnimCtrl::AdvanceArgument(volatile unsigned& actual) {
    const float elapsed = *reinterpret_cast<const volatile float*>(&actual);
    const float speedAtEntry = this->speed;
    const long double scaled = Wide(elapsed) * speedAtEntry;
    unsigned flags = this->flags;
    const float step = Narrow(scaled * AnimationFramesPerSecond());
    const float timeA = this->firstBlendTime;
    const float speedA = this->speed;
    const long double productA = Wide(timeA) * speedA;
    const float rateA = Narrow(productA * AnimationFramesPerSecond());
    const float extentA = this->firstBlendSpan;
    const float spanA = Narrow(Wide(extentA) * AnimationFramesPerSecond());
    const float timeB = this->secondBlendTime;
    const float speedB = this->speed;
    const long double productB = Wide(timeB) * speedB;
    const float rateB = Narrow(productB * AnimationFramesPerSecond());
    const float extentB = this->secondBlendSpan;
    const float spanB = Narrow(Wide(extentB) * AnimationFramesPerSecond());
    const bool ranged = (flags & 0x40u) != 0u;

    float length;
    if (ranged) {
        const float upper = this->rangeEnd;
        const float lower = this->rangeStart;
        length = Narrow(Wide(upper) - lower);
    } else length = this->length;
    const float lowEnd = ranged ? this->rangeStart : 0.0f;
    const float highEnd = ranged ? this->rangeEnd : this->length;

    bool forward = (flags & 0x08u) != 0u;
    bool pingPong = (flags & 0x10u) != 0u;
    const bool wraps = (flags & 0x20u) != 0u;

    if (forward) {
        if (pingPong) {
            flags &= 0xffffffefu;
            pingPong = false;
            this->flags = flags;
        }
    } else if (!pingPong) {
        flags |= 0x08u;
        forward = true;
        this->flags = flags;
    }

    flags = this->flags;
    // Native uses the low byte of its physical elapsed stack cell as blend scratch.
    auto& blendScratch = *reinterpret_cast<volatile unsigned char*>(&actual);
    if ((flags & 0x80u) != 0u && rateA < spanA) {
        const float value = this->cursor;
        blendScratch = 1;
        if (!(value < highEnd)) blendScratch = 0;
    } else blendScratch = 0;
    const bool blendB = (flags & 0x100u) != 0u && rateB < spanB && this->cursor < highEnd;
    const bool blendA = blendScratch != 0;
    const float cursor = this->cursor;

    if (blendA) {
        const volatile long double raised = Wide(rateA) + step;
        const float rounded = Narrow(raised);
        long double settled = cursor;
        if (raised > spanA) {
            settled = ::nfs::Named<FoldFn>(&::nfs::math::FMod_45dac0)(rounded, spanA) + cursor;
        }
        const float currentSpeed = this->speed;
        const long double normalized = Wide(rounded) / currentSpeed;
        const float frameScale = Constant(NFS_AT(sharedFloatOneThirtieth));
        this->firstBlendTime = Narrow(normalized * frameScale);
        this->cursor = Narrow(settled);
        return 0;
    }

    if (blendB) {
        const volatile long double raised = Wide(rateB) + step;
        const float rounded = Narrow(raised);
        long double settled = cursor;
        if (raised > spanB) {
            settled = ::nfs::Named<FoldFn>(&::nfs::math::FMod_45dac0)(rounded, spanB) + cursor;
        }
        const float currentSpeed = this->speed;
        const long double normalized = Wide(rounded) / currentSpeed;
        const float frameScale = Constant(NFS_AT(sharedFloatOneThirtieth));
        this->secondBlendTime = Narrow(normalized * frameScale);
        this->cursor = Narrow(settled);
        return 0;
    }

    if (forward) {
        const long double moved = Wide(cursor) + step;
        if (!(moved > highEnd)) {
            this->cursor = Narrow(moved);
            return 0;
        }
        if (wraps) {
            this->secondBlendTime = 0;
            this->cursor = Narrow(moved - length);
            return 0;
        }
        this->cursor = highEnd;
        return 1;
    }

    if (!pingPong) {
        this->cursor = cursor;
        return 0;
    }

    const int state = this->directionState;
    if (state == 0) {
        const long double moved = Wide(cursor) + step;
        if (!(moved > highEnd)) {
            this->cursor = Narrow(moved);
            return 0;
        }
        long double overshoot = moved - highEnd;
        asm volatile("" : "+t"(overshoot) :: "memory");
        this->directionState = 1;
        this->cursor = Narrow(Wide(highEnd) - overshoot);
        return 0;
    }

    if (state == 1) {
        const long double moved = Wide(cursor) - step;
        if (moved < lowEnd) {
            this->cursor = lowEnd;
            this->directionState = 0;
            this->secondBlendTime = 0;
            return 0;
        }
        this->cursor = Narrow(moved);
        return 0;
    }

    this->cursor = cursor;
    return 0;
}

}  // namespace nfs::anim

#else
#include <cstring>

#include "game/anim/controllers/animation_clock.h"
#include "game/anim/controllers/character_controller.h"
#include "game/math/precision_arithmetic.h"
namespace nfs::math {
Calculation FMod_45dac0(float, float);
}
namespace nfs::anim {
namespace {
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
int CAnimCtrl::Advance(float elapsed) {
    return math::WithPrecision([&]<class Real>() -> int {
        unsigned raw;
        std::memcpy(&raw, &elapsed, 4);
        return AdvanceWord(raw);
    });
}
int CAnimCtrl::AdvanceWord(unsigned elapsedWord) {
    return math::WithPrecision([&]<class Real>() -> int {
        volatile unsigned actual = elapsedWord;
        return AdvanceArgument(actual);
    });
}
int CAnimCtrl::AdvanceArgument(volatile unsigned& actual) {
    return math::WithPrecision([&]<class Real>() -> int {
        const float elapsed = *reinterpret_cast<const volatile float*>(&actual);
        const float speedAtEntry = this->speed;
        const Real scaled = Wide<Real>(elapsed) * speedAtEntry;
        unsigned flags = this->flags;
        const float step = Narrow(scaled * AnimationFramesPerSecond());
        const float timeA = this->firstBlendTime;
        const float speedA = this->speed;
        const Real productA = Wide<Real>(timeA) * speedA;
        const float rateA = Narrow(productA * AnimationFramesPerSecond());
        const float extentA = this->firstBlendSpan;
        const float spanA = Narrow(Wide<Real>(extentA) * AnimationFramesPerSecond());
        const float timeB = this->secondBlendTime;
        const float speedB = this->speed;
        const Real productB = Wide<Real>(timeB) * speedB;
        const float rateB = Narrow(productB * AnimationFramesPerSecond());
        const float extentB = this->secondBlendSpan;
        const float spanB = Narrow(Wide<Real>(extentB) * AnimationFramesPerSecond());
        const bool ranged = (flags & 0x40u) != 0u;

        float length;
        if (ranged) {
            const float upper = this->rangeEnd;
            const float lower = this->rangeStart;
            length = Narrow(Wide<Real>(upper) - lower);
        } else
            length = this->length;
        const float lowEnd = ranged ? this->rangeStart : 0.0f;
        const float highEnd = ranged ? this->rangeEnd : this->length;

        bool forward = (flags & 0x08u) != 0u;
        bool pingPong = (flags & 0x10u) != 0u;
        const bool wraps = (flags & 0x20u) != 0u;

        if (forward) {
            if (pingPong) {
                flags &= 0xffffffefu;
                pingPong = false;
                this->flags = flags;
            }
        } else if (!pingPong) {
            flags |= 0x08u;
            forward = true;
            this->flags = flags;
        }

        flags = this->flags;
        // Native uses the low byte of its physical elapsed stack cell as blend scratch.
        auto& blendScratch = *reinterpret_cast<volatile unsigned char*>(&actual);
        if ((flags & 0x80u) != 0u && rateA < spanA) {
            const float value = this->cursor;
            blendScratch = 1;
            if (!(value < highEnd)) blendScratch = 0;
        } else
            blendScratch = 0;
        const bool blendB =
            (flags & 0x100u) != 0u && rateB < spanB && this->cursor < highEnd;
        const bool blendA = blendScratch != 0;
        const float cursor = this->cursor;

        if (blendA) {
            const volatile Real raised = Wide<Real>(rateA) + step;
            const float rounded = Narrow(raised);
            Real settled = cursor;
            if (raised > spanA) {
                settled = math::FMod_45dac0(rounded, spanA) + cursor;
            }
            const float currentSpeed = this->speed;
            const Real normalized = Wide<Real>(rounded) / currentSpeed;
            const float frameScale = kFrameScale;
            this->firstBlendTime = Narrow(normalized * frameScale);
            this->cursor = Narrow(settled);
            return 0;
        }

        if (blendB) {
            const volatile Real raised = Wide<Real>(rateB) + step;
            const float rounded = Narrow(raised);
            Real settled = cursor;
            if (raised > spanB) {
                settled = math::FMod_45dac0(rounded, spanB) + cursor;
            }
            const float currentSpeed = this->speed;
            const Real normalized = Wide<Real>(rounded) / currentSpeed;
            const float frameScale = kFrameScale;
            this->secondBlendTime = Narrow(normalized * frameScale);
            this->cursor = Narrow(settled);
            return 0;
        }

        if (forward) {
            const Real moved = Wide<Real>(cursor) + step;
            if (!(moved > highEnd)) {
                this->cursor = Narrow(moved);
                return 0;
            }
            if (wraps) {
                this->secondBlendTime = 0;
                this->cursor = Narrow(moved - length);
                return 0;
            }
            this->cursor = highEnd;
            return 1;
        }

        if (!pingPong) {
            this->cursor = cursor;
            return 0;
        }

        const int state = this->directionState;
        if (state == 0) {
            const Real moved = Wide<Real>(cursor) + step;
            if (!(moved > highEnd)) {
                this->cursor = Narrow(moved);
                return 0;
            }
            Real overshoot = moved - highEnd;
            asm volatile("" : "+x"(overshoot)::"memory");
            this->directionState = 1;
            this->cursor = Narrow(Wide<Real>(highEnd) - overshoot);
            return 0;
        }

        if (state == 1) {
            const Real moved = Wide<Real>(cursor) - step;
            if (moved < lowEnd) {
                this->cursor = lowEnd;
                this->directionState = 0;
                this->secondBlendTime = 0;
                return 0;
            }
            this->cursor = Narrow(moved);
            return 0;
        }

        this->cursor = cursor;
        return 0;
    });
}

}  // namespace nfs::anim
#endif
