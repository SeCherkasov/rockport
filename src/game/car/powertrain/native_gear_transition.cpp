#if defined(__x86_64__)
#include "game/car/powertrain/enginespline.h"
#include "game/car/powertrain/enginetraffic.h"
#include "game/attrib/instances/default_value.h"
#include "core/hook.h"
#include <bit>
#include <cstddef>
namespace nfs::car {
namespace {
struct __attribute__((may_alias)) ShiftTiming {
    attrib::Array entries;
    unsigned char unk_08[0x74];
    volatile float scale;
};
static_assert(offsetof(ShiftTiming, scale) == 0x7c);
template <class Engine>
unsigned Change(Engine& engine, const ShiftTiming* held, const volatile unsigned& originalIndex,
                bool traffic) {
    const unsigned count = held->entries.count;
    const unsigned index = originalIndex;
    if (index >= count)
        return 0;
    const int previous = engine.selectedGear;
    const int requested = std::bit_cast<int>(index);
    if (requested == previous || requested < 0)
        return 0;
    return math::WithPrecision([&]<class Real>() -> unsigned {
        // Traffic samples scale before its fallback; Spline samples it after.
        const unsigned durationCount = held->entries.count;
        // The duration provider receives a copied outgoing index word.
        const unsigned durationIndex = index;
        Real factor = traffic ? Real(held->scale) : Real(0);
        const volatile float* sample =
            durationIndex < durationCount
                ? reinterpret_cast<const volatile float*>(reinterpret_cast<const unsigned char*>(held) + 8u +
                                                          durationIndex * 4u)
                : static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
        if (!traffic)
            factor = held->scale;
        Real delay = factor * *sample;
        if (requested < previous) {
            delay *= Real(0.25f);
            engine.selectedGear = requested;
            engine.shiftHold = delay;
        } else {
            engine.shiftHold = delay;
            engine.selectedGear = requested;
        }
        return 1;
    });
}
} // namespace
unsigned EngineSpline::SelectGear(const volatile unsigned& index) {
    return Change(*this, reinterpret_cast<const ShiftTiming*>(differentialState), index, false);
}
unsigned EngineTraffic::SelectGear(const volatile unsigned& index) {
    return Change(*this, reinterpret_cast<const ShiftTiming*>(transmissionRecord), index, true);
}
unsigned EngineSpline::SelectGearEntry(void* self, unsigned index) {
    auto* engine = reinterpret_cast<EngineSpline*>(static_cast<unsigned char*>(self) -
                                                   offsetof(EngineSpline, transmission));
    return engine->SelectGear(index);
}
unsigned EngineTraffic::SelectGearEntry(void* self, unsigned index) {
    auto* engine = reinterpret_cast<EngineTraffic*>(static_cast<unsigned char*>(self) -
                                                    offsetof(EngineTraffic, transmission));
    return engine->SelectGear(index);
}
} // namespace nfs::car
NFS_BIND_CODE(0x006a18f0, nfs::car::EngineSpline::SelectGearEntry);
NFS_BIND_CODE(0x006a32e0, nfs::car::EngineTraffic::SelectGearEntry);
#endif
