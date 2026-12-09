#include "game/attrib/render/environment_numeric.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/vectors/vector_operations.h"
#include <cstring>

namespace nfs::attrib {
namespace {
template<class Real> float Blend(float from, float to, float amount) {
    auto round = [](math::Calculation x) { return math::RoundCalculation<Real>(x); };
    return math::StoreCalculation32(round(round(round(math::Calculation(to) - from) * amount) + from));
}
template<class Real> void BlendState(void* result, float amount,
                                    const void* from, const void* to,
                                    const EnvironmentAttributes& attributes) {
    auto store = [result](unsigned offset, float value) {
        std::memcpy(static_cast<std::byte*>(result) + offset, &value, 4);
    };
    const auto group = [&](unsigned output, unsigned input, unsigned count) {
        const float* a = attributes.block(attributes.context, from, input);
        const float* b = attributes.block(attributes.context, to, input);
        for (unsigned i = 0; i != count; ++i)
            store(output + 4*i, Blend<Real>(a[i], b[i], amount));
    };
    const auto scalar = [&](unsigned output, unsigned input) {
        const float a = *attributes.block(attributes.context, from, input);
        const float b = *attributes.block(attributes.context, to, input);
        store(output, Blend<Real>(a, b, amount));
    };
    const auto attribute = [&](unsigned output, unsigned key, unsigned size, unsigned count) {
        const float* b = attributes.value(attributes.context, to, key, size);
        const float* a = attributes.value(attributes.context, from, key, size);
        for (unsigned i = 0; i != count; ++i)
            store(output + 4*i, Blend<Real>(a[i], b[i], amount));
    };
    group(0, 0x10, 3); group(0x10, 0x20, 3); group(0x20, 0, 3);
    scalar(0x40, 0x60); scalar(0x44, 0x5c);
    attribute(0x50, 0x1d76ea96u, 0x10, 3);
    group(0x60, 0x30, 3); scalar(0x70, 0x58); scalar(0x74, 0x54);
    attribute(0x78, 0x00756239u, 4, 1);
    attribute(0x7c, 0x2ef8a8bfu, 4, 1);
    scalar(0x80, 0x50); group(0x90, 0x40, 3);
}
} // namespace
void BlendSkyStates(void* result, float amount, const void* from, const void* to,
                    const EnvironmentAttributes& attributes) {
    math::WithPrecision([&]<class Real> { BlendState<Real>(result, amount, from, to, attributes); });
}
void PublishBlendedSkyState(BlendedSkyState& state, float key,
                           const volatile float& overrideKey, bool visualTreatment,
                           const EnvironmentAttributes& attributes) {
    math::WithPrecision([&]<class Real> {
        math::Calculation weight = 0.25f;
        if (state.held > 0.25f) weight = 0.5f < state.held ? 0.5f : state.held;
        const auto round = [](math::Calculation x) { return math::RoundCalculation<Real>(x); };
        state.key = key;
        // Keep the final subtraction at runtime. A folded 1-1 would lose
        // the negative zero produced by the original under round-down.
        volatile math::Calculation spread = round(round(weight - 0.25f) * 4);
        state.weight = math::StoreCalculation32(round(1 - spread));
        if (overrideKey >= 0) state.key = overrideKey;
        const float chosen = state.key;
        alignas(16) float target[40], origin[40];
        const unsigned offset = visualTreatment ? 0 : 4;
        BlendSkyStates(target, chosen, state.sources[offset+1], state.sources[offset+3], attributes);
        BlendSkyStates(origin, state.key, state.sources[offset], state.sources[offset+2], attributes);
        math::LerpSelectedFields(state.result, state.weight, origin, target);
        state.result[7] = 4;
    });
}
} // namespace nfs::attrib
