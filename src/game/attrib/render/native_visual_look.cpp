#include "game/math/curves/colour_bezier.h"
#include "game/attrib/render/visual_look_numeric.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstring>
#include <initializer_list>

namespace nfs::attrib {
namespace {
template<class Real> struct VisualMath {
    using Wide = math::Calculation;
    static Wide R(Wide x) { return math::RoundCalculation<Real>(x); }
    static float F(Wide x) { return math::StoreCalculation32(x); }
    static const float* Field(const EnvironmentAttributes& source, const void* owner, unsigned offset) {
        return source.block(source.context, owner, offset);
    }
    static Wide Clock(int ticks) {
        constexpr float step = std::bit_cast<float>(0x3983126fu);
        return math::IntegerFloatProduct<Real>(ticks, step);
    }
    static Wide Sample(VisualLookEffect& effect, float time,
                       const VisualLookClock& clock, const EnvironmentAttributes& source) {
        const int counter = effect.worldClock ? *clock.world : *clock.wall;
        const Wide value = R(Clock(counter) - effect.accumulator);
        Field(source, effect.attributes, 0);
        if (effect.clearBeforeBound && time < *Field(source, effect.attributes, 0x4c))
            effect.accumulator = 0;
        if (effect.clearAfterSpan && value >= effect.span) effect.accumulator = 0;
        const float* shape = Field(source, effect.attributes, 0);
        if (value <= 0) return R(Wide(*Field(source, effect.attributes, 0x48)) * shape[1]);
        if (value >= effect.span) return R(Wide(*Field(source, effect.attributes, 0x48)) * shape[13]);
        const float fraction = F(R(value / effect.span));
        return R(math::ColourBezierAt<Real>(fraction, shape) * *Field(source, effect.attributes, 0x48));
    }
    static float Target(VisualLookTarget& target, const VisualLookClock& clock,
                        const EnvironmentAttributes& source) {
        if (target.accumulator != 0) {
            const float* shape = Field(source, target.attributes, 0);
            float distance = F(R(Wide(*clock.targetProgress) - target.accumulator));
            if (distance > *Field(source, target.attributes, 0x44)) {
                std::memcpy(&target.current, &target.target, 4);
                const float snapped = target.current;
                target.accumulator = 0;
                return snapped;
            }
            if (distance >= 0) {
                distance = F(R(Wide(distance) / *Field(source, target.attributes, 0x44)));
                if (target.current > target.target) distance = F(R(1 - Wide(distance)));
                target.current = F(math::ColourBezierAt<Real>(distance, shape));
            }
        }
        return target.current;
    }
    static void Record(VisualTreatment& treatment, const VisualLookClock& clock,
                        const EnvironmentAttributes& source) {
        VisualLookEffect& first = *treatment.effects[2];
        float level = *Field(source, first.attributes, 0x44);
        if (level == 0) level = *Field(source, first.attributes, 0x44);
        if (level != 0) {
            first.worldClock = first.clearBeforeBound = 1; first.clearAfterSpan = 0;
            first.accumulator = F(Clock(*clock.world)); first.span = level;
        }
        VisualLookEffect& second = *treatment.effects[1];
        level = *Field(source, second.attributes, 0x44);
        if (level != 0) {
            second.worldClock = second.clearBeforeBound = 1; second.clearAfterSpan = 0;
            second.accumulator = F(Clock(*clock.world)); second.span = level;
        }
        VisualLookEffect& third = *treatment.effects[0];
        level = *Field(source, third.attributes, 0x44);
        if (level != 0) {
            third.clearBeforeBound = 1; third.worldClock = third.clearAfterSpan = 0;
            third.accumulator = F(Clock(*clock.wall)); third.span = level;
        }
    }
    static void Pair(VisualTreatment& treatment, unsigned output, unsigned channel,
                      unsigned count, bool planar, float first, float second,
                      const EnvironmentAttributes& source) {
        float* result = treatment.channels + output/4;
        std::memset(result, 0, count * 4);
        const auto accumulate = [&](float weight, const void* attributes) {
            if (weight == 0) return;
            const float* row = Field(source, attributes, channel);
            if (planar) {
                for (unsigned i : {0u,1u,4u,5u,8u,9u,12u,13u})
                    result[i] = F(R(R(Wide(weight) * row[i]) + result[i]));
            } else {
                for (unsigned i = 0; i != count; ++i)
                    result[i] = F(R(R(Wide(weight) * row[i]) + result[i]));
            }
        };
        accumulate(first, treatment.firstAttributes); accumulate(second, treatment.secondAttributes);
    }
    static void Update(VisualTreatment& treatment, float time, unsigned char engaged,
                        const VisualLookClock& clock, const EnvironmentAttributes& source,
                        bool consoleColourCurve) {
        const int units = static_cast<int>(time);
        const float stepped = F(Wide(units));
        if (clock.cinematicActive) {
            treatment.engaged = ~0u; treatment.stepped = -1;
            treatment.effects[0]->accumulator = treatment.effects[0]->span = 0;
            treatment.effects[2]->accumulator = treatment.effects[2]->span = 0;
        }
        if ((stepped > treatment.stepped && std::bit_cast<unsigned>(treatment.stepped) != 0xbf800000u)
            || (treatment.engaged == 0 && engaged != 0)) Record(treatment, clock, source);
        treatment.engaged = engaged; treatment.stepped = stepped;
        VisualLookEffect& gate = *treatment.effects[2];
        const float pulse = gate.accumulator != 0 ? F(Sample(gate, stepped, clock, source)) : 0;
        const float rest = F(R(1 - Wide(pulse)));
        Pair(treatment,0x10,0x40,16,true,rest,pulse,source);
        Pair(treatment,0x50,consoleColourCurve?0x40:0x80,16,true,rest,pulse,source);
        Pair(treatment,0x90,0xdc,1,false,rest,pulse,source);
        Pair(treatment,0x94,0xd0,1,false,rest,pulse,source);
        Pair(treatment,0xa0,0xc0,4,false,rest,pulse,source);
        Pair(treatment,0x98,0xd4,1,false,rest,pulse,source);
        Pair(treatment,0xb0,0,16,true,rest,pulse,source);
        Pair(treatment,0x170,0xd8,1,false,rest,pulse,source);
        auto& lead = *treatment.effects[0];
        Wide head = lead.accumulator != 0 ? Sample(lead,treatment.stepped,clock,source) : 0;
        treatment.channels[0x174/4] = F(head);
        auto& trail = *treatment.effects[3];
        Wide tail = trail.accumulator != 0 ? Sample(trail,treatment.stepped,clock,source) : 0;
        treatment.channels[0x174/4] = F(R(tail + treatment.channels[0x174/4]));
        auto& spare = *treatment.effects[1];
        const float extra = spare.accumulator != 0 ? F(Sample(spare,treatment.stepped,clock,source)) : 0;
        treatment.channels[0x17c/4] = F(Target(*treatment.targets[0],clock,source));
        const float other = F(Target(*treatment.targets[1],clock,source));
        const auto clamp = [&](float value, const VisualLookTarget& target, float ceiling) {
            if (!(value > 0)) return 0.0f;
            const float* scale = source.value(source.context,target.attributes,0xd0b003f4u,4);
            const Wide wide = R(Wide(value) * *scale);
            const float product = F(wide);
            return wide > 0 ? (ceiling < product ? ceiling : product) : 0.0f;
        };
        const float low = clamp(treatment.channels[0x17c/4],*treatment.targets[0],1);
        treatment.channels[0x180/4] = 0;
        const float high = clamp(other,*treatment.targets[1],2);
        if (other > 0) treatment.channels[0x180/4] = high;
        float best = high > low ? high : low;
        if (extra > best) best = extra;
        treatment.channels[0x178/4] = best;
        if (treatment.desaturationOverride >= 0) std::memcpy(treatment.channels+0x98/4,&treatment.desaturationOverride,4);
        if (treatment.bloomOverride >= 0) std::memcpy(treatment.channels+0x94/4,&treatment.bloomOverride,4);
    }
};
} // namespace
math::Calculation SampleVisualLookEffect(VisualLookEffect& effect,float time,const VisualLookClock& clock,const EnvironmentAttributes& source) {
    return math::WithPrecision([&]<class Real> { return VisualMath<Real>::Sample(effect,time,clock,source); });
}
float UpdateVisualLookTarget(VisualLookTarget& target,const VisualLookClock& clock,const EnvironmentAttributes& source) {
    return math::WithPrecision([&]<class Real> { return VisualMath<Real>::Target(target,clock,source); });
}
void RecordVisualLookLevels(VisualTreatment& treatment,const VisualLookClock& clock,const EnvironmentAttributes& source) {
    math::WithPrecision([&]<class Real> { VisualMath<Real>::Record(treatment,clock,source); });
}
void UpdateVisualTreatment(VisualTreatment& treatment,float time,unsigned char engaged,const VisualLookClock& clock,const EnvironmentAttributes& source,bool consoleColourCurve) {
    math::WithPrecision([&]<class Real> { VisualMath<Real>::Update(treatment,time,engaged,clock,source,consoleColourCurve); });
}
} // namespace nfs::attrib
