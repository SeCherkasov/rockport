#include "game/frontend/resources/hud_rpm_numeric.h"
#include "game/math/scalar/integer_conversion.h"
#include "platform/runtime_cleanup.h"
#include <cstdio>
#include <bit>

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::frontend {
namespace {
using Word = unsigned __attribute__((may_alias));
math::Calculation Load(const volatile float& value) { return static_cast<math::Calculation>(value); }
struct Resolution {
    HudRpmOwner& owner;
    const HudRpmLineData& data;
    HudRpmArguments& incoming;
    volatile int stage = -1;
    std::uintptr_t reply;
};
void Release(void* payload) {
    auto& work = *static_cast<Resolution*>(payload);
    const int stage = work.stage;
    work.stage = stage - 1;
    if (stage == 1) work.owner.ReleaseRecord();
    else if (stage == 0) work.owner.ReleaseLines();
}
void Unwind(void* payload) {
    auto& work = *static_cast<Resolution*>(payload);
    while (work.stage >= 0) platform::RunWithRuntimeCleanup(Release, Unwind, payload);
}
float Step(unsigned bits, const HudRpmLineData& data) {
    const auto value = static_cast<math::Calculation>(std::bit_cast<float>(bits));
    for (unsigned i = 0; i != 3; ++i)
        if (value < Load(*data.steps[i])) return *data.steps[i];
    return *data.steps[3];
}
float Position(unsigned upperBits, unsigned lowerBits, bool split,
               bool firstBand, const HudRpmLineData& data) {
    const auto upper = static_cast<math::Calculation>(std::bit_cast<float>(upperBits));
    const auto lower = static_cast<math::Calculation>(std::bit_cast<float>(lowerBits));
    unsigned band = 0;
    if (!firstBand) {
        band = 1;
        while (band != 3 && !(upper < Load(*data.steps[band]))) ++band;
    }
    const auto& selected = data.bands[band];
    for (unsigned i = 0; i != selected.count; ++i) {
        const auto& rung = selected.rungs[i];
        if (lower >= Load(*rung.threshold)) {
            const auto value = Load(*(split ? rung.line.split : rung.line.normal));
            volatile float result = static_cast<float>(value);
            return result;
        }
    }
    const auto value = Load(*(split ? selected.fallback.split : selected.fallback.normal));
    volatile float result = static_cast<float>(value);
    return result;
}
void Resolve(void* payload) {
    auto& work = *static_cast<Resolution*>(payload);
    work.owner.BindLines(work.owner.CollectionKey());
    work.stage = 0;
    const HudRpmRecord record = work.owner.BindRecord();
    const unsigned upper = *reinterpret_cast<const volatile Word*>(record.upper);
    const unsigned lower = *reinterpret_cast<const volatile Word*>(record.lower);
    const bool split = work.incoming.layout == 2;
    work.stage = 1;
    char name[0x20];
    const float stepped = Step(upper, work.data);
    if (split) {
        const int rpm = math::IntegerConversion::ToInt32FromFloat(stepped);
        std::sprintf(name, work.data.splitFormat, rpm);
    } else {
        const int suffix = static_cast<int>(work.owner.CustomizationIndex());
        const int rpm = math::IntegerConversion::ToInt32FromFloat(stepped);
        std::sprintf(name, work.data.normalFormat, rpm, suffix);
    }
    const unsigned hash = str::Hash(name);
    const bool firstBand = static_cast<math::Calculation>(std::bit_cast<float>(upper)) < Load(*work.data.steps[0]);
    // The texture publication precedes position selection; both destinations
    // are borrowed live fields and can alias this argument block.
    *work.incoming.texture = hash;
    const float position = Position(upper, lower, split, firstBand, work.data);
    *static_cast<volatile float*>(work.incoming.position) = position;
    work.stage = 0;
    work.owner.ReleaseRecord();
    work.stage = -1;
    work.reply = work.owner.ReleaseLines();
}
} // namespace
std::uintptr_t ResolveHudRpmLine(HudRpmOwner& owner, const HudRpmLineData& data,
                                HudRpmArguments& incoming) {
    Resolution work{owner, data, incoming, -1, 0};
    platform::RunWithRuntimeCleanup(Resolve, Unwind, &work);
    return work.reply;
}
} // namespace nfs::frontend
