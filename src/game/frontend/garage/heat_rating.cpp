#include "game/frontend/garage/heat_rating.h"
#include "game/attrib/instances/default_value.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include <bit>

namespace nfs::frontend {
namespace {
float LoadHeat(const volatile float& value) {
    volatile math::Calculation loaded = value;
    return math::StoreCalculation32(loaded);
}
unsigned ScaleKey(unsigned slot) {
    switch (slot) {
    case 0x17: case 0x69: return 0xe52d0fb6u;
    case 0x2c: return 0xe5d29656u;
    case 0x3e: return 0xf8be97efu;
    case 0x3f: return 0x678a0c91u;
    case 0x42: return 0x4192719au;
    case 0x4c: return 0x072ca287u;
    case 0x4d: return 0x55b9418bu;
    case 0x4e: return 0xa27de5ffu;
    case 0x53: case 0x5b: case 0x63: case 0x64: case 0x65:
    case 0x66: case 0x67: case 0x68: case 0x6b: case 0x6c:
    case 0x6d: case 0x6e: case 0x6f: case 0x70: case 0x73: case 0x7b:
        return 0x1f71a77cu;
    case 0x83: return 0x550807a7u;
    default: return 0;
    }
}
}
void GarageHeatRating::Apply(GarageHeatPart* part, volatile float& heat) {
    if (!part || part->stock) return;
    if (!(runtime.CareerFlags() & 1u) && !runtime.AllowHeat()) return;
    const float factor = runtime.BackRoom() ? 0.75f : 1.0f;
    const unsigned key = ScaleKey(part->slot);
    if (!key) return;
    void* const handle = tuning.Acquire(0x5d417978u, 0xeec2271au);
    struct Release { GarageHeatTuning& tuning; void* handle; ~Release() { tuning.Release(handle); } } release{tuning, handle};
    const volatile float* value = tuning.Value(handle, key);
    if (!value) value = static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
    math::WithPrecision([&]<class Real>() {
        const float loaded = *value, memory = heat;
        auto product = math::RoundCalculation<Real>(math::Calculation(loaded) * math::Calculation(memory));
#if defined(__x86_64__)
        if (std::isnan(loaded) && std::isnan(memory))
            product = std::bit_cast<float>(math::SelectLoadedFloatNaN(
                std::bit_cast<unsigned>(loaded), std::bit_cast<unsigned>(memory),
                std::bit_cast<unsigned>(static_cast<float>(product))));
#endif
        heat = math::StoreCalculation32(math::RoundCalculation<Real>(product * math::Calculation(factor)));
    });
}
void GarageHeatRating::ApplyInstalled(GarageHeatPart* skip, volatile float& heat) {
    for (GarageHeatLink* node = installed.next; node != &installed; node = node->next) {
        if (skip) {
            GarageHeatPart* const part = node->part;
            if (skip->slot != part->slot && node->enabled) Apply(part, heat);
        } else if (node->enabled) Apply(node->part, heat);
    }
}
math::Calculation GarageHeatRating::Actual() {
    if (runtime.HasCar()) {
        const volatile float* const heat = runtime.CareerHeat();
        if (heat) return *heat;
    }
    return -1;
}
math::Calculation GarageHeatRating::With(GarageHeatPart* replacement) {
    if (!runtime.HasCar()) return 0;
    const volatile float* const career = runtime.CareerHeat();
    if (!career) return -1;
    volatile float heat = LoadHeat(*career);
    if (replacement && replacement->installedRecord != runtime.Installed(replacement->slot)) Apply(replacement, heat);
    ApplyInstalled(replacement, heat);
    return heat;
}
math::Calculation GarageHeatRating::Current() {
    if (runtime.Pending() && ((runtime.CareerFlags() & 1u) || runtime.AllowHeat())) {
        const volatile float* const career = runtime.CareerHeat();
        if (!career) return -1;
        volatile float heat = LoadHeat(*career);
        ApplyInstalled(nullptr, heat);
        return heat;
    }
    return Actual();
}
} // namespace nfs::frontend
