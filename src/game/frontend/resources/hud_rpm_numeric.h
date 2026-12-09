#pragma once
#include <cstdint>

namespace nfs::frontend {
struct HudRpmLinePair { const volatile float* split; const volatile float* normal; };
struct HudRpmLineRung { const volatile float* threshold; HudRpmLinePair line; };
struct HudRpmLineBand { const HudRpmLineRung* rungs; unsigned count; HudRpmLinePair fallback; };
struct HudRpmLineData {
    const volatile float* steps[4];
    HudRpmLineBand bands[4];
    const char* splitFormat;
    const char* normalFormat;
};
struct HudRpmArguments {
    volatile unsigned layout;
    unsigned* volatile texture;
    float* volatile position;
};
struct HudRpmRecord { const volatile float* upper; const volatile float* lower; };

// Collection/attribute credits and external FE resource data belong to the
// owner. Threshold decisions, resource naming/hash and output publication are
// performed by the consumer below. No default owner implementation is used.
struct HudRpmOwner {
    virtual ~HudRpmOwner() = default;
    virtual unsigned CollectionKey() = 0;
    virtual void BindLines(unsigned key) = 0;
    virtual HudRpmRecord BindRecord() = 0;
    virtual unsigned CustomizationIndex() = 0;
    virtual void ReleaseRecord() = 0;
    virtual std::uintptr_t ReleaseLines() = 0;
};
std::uintptr_t ResolveHudRpmLine(HudRpmOwner&, const HudRpmLineData&, HudRpmArguments&);
#if defined(__i386__)
std::uintptr_t ResolveHudRpmLineLegacy(HudRpmArguments&);
#endif
} // namespace nfs::frontend
