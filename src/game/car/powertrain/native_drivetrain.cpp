#if defined(__x86_64__)
#include "game/car/powertrain/engine_drivetrain.h"
#include "core/hook.h"
#include "game/attrib/instances/default_value.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/precision_arithmetic.h"
#include <cstddef>

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) InertiaRecord {
    unsigned char unk_00[0x50];
    volatile float inertia;
};
static_assert(offsetof(InertiaRecord, inertia) == 0x50);
} // namespace
math::Calculation EngineTuning::Inertia(const PowertrainCollection* collection, unsigned char driven) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const Real scale = driven != 0 ? 1.0f : 0.35f; // 89096C / 8A9348.
        const auto* record = static_cast<const InertiaRecord*>(collection->base);
        Real value = Real(record->inertia) * Real(0.025f);
        value += Real(0.25f);
        return scale * value;
    });
}
math::Calculation TransmissionRatioArray::Read(attrib::Array* held, const volatile unsigned& input) {
    const unsigned count = held->count;
    const unsigned index = input;
    if (index >= count)
        return *static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
    const auto* values = reinterpret_cast<const volatile float*>(held + 1);
    return values[index];
}
math::Calculation EngineTuning::Torque(const PowertrainCollection* holder, float at) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        struct __attribute__((may_alias)) Record {
            attrib::Array samples;
            unsigned char unk_08[0x4c];
            volatile float right;
            volatile float upper;
            volatile float lower;
        };
        const auto* record = static_cast<const Record*>(holder->base);
        const float upper = record->upper;
        const float lower = record->lower;
        const float right = record->right;
        float value = at < upper ? at : upper;
        if (lower > value)
            value = lower;
        const auto* counted = static_cast<const Record*>(holder->base);
        const unsigned count = counted->samples.count;
        if (count <= 1u)
            return Real(0);
        const unsigned last = count - 1u;
        const Real position = ((Real(value) - lower) / (Real(right) - lower)) * Real(last);
        const unsigned index = static_cast<unsigned>(math::IntegerConversion::ToInt32(position));
        volatile float fraction = position - Real(index);
        const auto sample = [&](unsigned i) -> float {
            const auto* current = static_cast<const Record*>(holder->base);
            if (i < current->samples.count)
                return reinterpret_cast<const volatile float*>(&current->samples + 1)[i];
            return *static_cast<const volatile float*>(attrib::DefaultValuePtr(4));
        };
        const float base = sample(index);
        const unsigned next = index + 1u < last ? index + 1u : last;
        const float after = sample(next);
        if (std::fpclassify(base) == FP_SUBNORMAL || std::fpclassify(after) == FP_SUBNORMAL) {
            const auto delta = math::RoundCalculation<Real>(math::Calculation(after) - base);
            const auto product = math::RoundCalculation<Real>(delta * float(fraction));
            return math::RoundCalculation<Real>(product + base);
        }
        return (Real(after) - base) * Real(fraction) + base;
    });
}
} // namespace nfs::car
NFS_BIND_CODE(0x0066bb00, nfs::car::EngineTuning::Inertia);
NFS_DIAGNOSTIC_CODE(0x0066bb00, nfs::car::EngineTuning::Inertia);
#endif
