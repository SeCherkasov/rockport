#include "game/attrib/render/environment_numeric.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstring>

namespace nfs::attrib {
void PublishFogConstants(FogConstants& output, const FogOverride* overrideValues,
                         float minimum, float maximum, const float* fixedBlock,
                         const FogConstantServices& services) {
    math::WithPrecision([&]<class Real> {
        const auto round = [](math::Calculation x) { return math::RoundCalculation<Real>(x); };
        const auto narrow = [](math::Calculation x) { return math::StoreCalculation32(x); };
        void* const context = services.attributes.context;
        void* const fog = services.open(context, 0xce3b435bu);
        // This is a binary64 spill in the original even in PC24.
        const double span = round(math::Calculation(maximum) - minimum);
        const auto value = [&](unsigned key, unsigned size) {
            return services.attributes.value(context, fog, key, size);
        };
        float low[4], high[4], lowScale, highScale, phaseParameter;
        unsigned phaseTail, byValue = 0x3f800000u;
        constexpr float percent = std::bit_cast<float>(0x3c23d70au);
        if (overrideValues) {
            std::memcpy(low, overrideValues->low, sizeof low);
            std::memcpy(high, overrideValues->high, sizeof high);
            lowScale = narrow(round(math::Calculation(overrideValues->lowScale) * percent));
            highScale = narrow(round(math::Calculation(overrideValues->highScale) * percent));
            phaseTail = overrideValues->phaseTail;
            phaseParameter = overrideValues->phase;
            byValue = overrideValues->byValue;
        } else {
            highScale = narrow(round(math::Calculation(*value(0xc8baf5d6u, 4)) * percent));
            lowScale = narrow(round(math::Calculation(*value(0x555fd699u, 4)) * percent));
            std::memcpy(high, value(0x2cf0b378u, 16), sizeof high);
            std::memcpy(low, value(0xa450f56cu, 16), sizeof low);
            phaseParameter = *value(0xdba22a95u, 4);
            std::memcpy(&phaseTail, value(0x2f70d78au, 4), 4);
        }
        const math::Calculation highIntensity = highScale > 0
            ? round(round(math::Calculation(highScale) * span) + minimum) : 0;
        const math::Calculation lowIntensity = round(round(math::Calculation(lowScale) * span) + minimum);
        for (unsigned i = 0; i != 4; ++i) {
            output.high[i] = narrow(round(highIntensity * high[i]));
            output.low[i] = narrow(round(lowIntensity * low[i]));
        }
        output.enabled = *reinterpret_cast<const unsigned char*>(value(0x110882d5u, 1));
        if (output.enabled) {
            constexpr float lowFactor = 0.059683103f, highFactor = 0.07957747f;
            for (unsigned i = 0; i != 3; ++i) {
                output.sums[i] = narrow(round(math::Calculation(output.low[i]) + output.high[i]));
                output.reciprocals[i] = narrow(round(1 / math::Calculation(output.sums[i])));
                output.scaledLow[i] = narrow(round(math::Calculation(output.low[i]) * lowFactor));
                output.scaledHigh[i] = narrow(round(math::Calculation(output.high[i]) * highFactor));
            }
        } else {
            output.sums[0] = output.sums[1] = output.sums[2] = 0;
        }
        const math::Calculation headroom = round(1 - math::Calculation(phaseParameter));
        output.phase[0] = narrow(round(headroom * headroom));
        output.phase[1] = narrow(round(round(math::Calculation(phaseParameter) * phaseParameter) + 1));
        output.phase[2] = narrow(round(math::Calculation(phaseParameter) * -2));
        const unsigned tail = output.enabled ? phaseTail : 0;
        std::memcpy(output.phase + 3, &tail, 4);
        services.publishBlock(context, 0x63c, output.sums);
        services.publishBlock(context, 0x664, output.reciprocals);
        services.publishBlock(context, 0x68c, output.scaledLow);
        services.publishBlock(context, 0x6b4, output.scaledHigh);
        services.publishBlock(context, 0x6dc, output.phase);
        services.publishBlock(context, 0xeac, fixedBlock);
        services.publishWord(context, 0x704, byValue);
        services.release(context, fog);
    });
}
} // namespace nfs::attrib
