#include "game/ai/controllers/pid_decisions.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cmath>

namespace nfs::ai {
namespace {
using Float = float __attribute__((may_alias));
using Word = unsigned __attribute__((may_alias));
float Value(const volatile unsigned& word) { return std::bit_cast<float>(unsigned(word)); }
unsigned Bits(float value) { return std::bit_cast<unsigned>(value); }
unsigned Capture(const volatile float& value) { return *reinterpret_cast<const volatile Word*>(&value); }
template <class Real> struct PidKernel {
    static Real Wide(float value) { return value; }
    static float Round(Real value) {
        volatile float cell = static_cast<float>(value);
        return cell;
    }
    static void Store(volatile unsigned& cell, Real value) { cell = Bits(Round(value)); }
    static Real Clamp(Real value, float low, float high) {
        if (!(value > Wide(low)))
            value = low;
        if (Wide(high) < value)
            value = high;
        return value;
    }
    static Real Sign(float value) { return value == 0.0f ? Real(0) : value > 0.0f ? Real(1) : Real(-1); }
    static void Record(volatile unsigned& current, volatile unsigned& previous, unsigned sample,
                       unsigned step, bool noDerivative, bool noIntegral, unsigned& integral,
                       unsigned& derivative) {
        const Real incoming = Value(sample);
        previous = current;
        const Real difference = incoming - Value(previous);
        current = sample;
        integral = noIntegral ? 0u : Bits(Round((Real(0.5) * difference + Value(previous)) * Value(step)));
        derivative = noDerivative ? 0u : Bits(Round(difference / Value(step)));
    }
    static Real Integral(int count, const volatile float& sum, const volatile unsigned& scale,
                         const volatile float& steps) {
        if (count == 0)
            return Real(0);
        const Real numerator = Real(count) * sum;
        const Real denominator = Wide(Value(scale)) * steps;
        return numerator / denominator;
    }
    static math::Calculation Output(const AdaptivePidView& view) {
        const unsigned firstGain = Capture(view.gains[0]);
        const unsigned firstMaximum = Capture(view.bounds[0].maximum);
        const unsigned firstMinimum = Capture(view.bounds[0].minimum);
        const Real firstTerm = static_cast<Real>(view.term(view.context, 0));
        const float first = Round(Clamp(firstTerm, Value(firstMinimum), Value(firstMaximum)));
        const unsigned secondGain = Capture(view.gains[1]);
        const unsigned secondMinimum = Capture(view.bounds[1].minimum);
        const unsigned secondMaximum = Capture(view.bounds[1].maximum);
        const Real secondTerm = static_cast<Real>(view.term(view.context, 1));
        const float second = Round(Clamp(secondTerm, Value(secondMinimum), Value(secondMaximum)));
        const unsigned thirdGain = Capture(view.gains[2]);
        const unsigned thirdMaximum = Capture(view.bounds[2].maximum);
        const unsigned thirdMinimum = Capture(view.bounds[2].minimum);
        const Real thirdTerm = static_cast<Real>(view.term(view.context, 2));
        const Real third = Clamp(thirdTerm, Value(thirdMinimum), Value(thirdMaximum));
        return (third * Value(thirdGain) + Wide(second) * Value(secondGain)) + Wide(first) * Value(firstGain);
    }
    static float Ratio(const volatile float& response, float divisor) {
        const unsigned word = Capture(response);
        const float value = Value(word);
        const float divisorThreshold = std::bit_cast<float>(0x3089705fu); // 1e-9, 0x00890DE8.
        if (!(std::fabs(Wide(divisor)) <= Wide(divisorThreshold))) {
            const Real quotient = Wide(value) / divisor;
            const float rounded = Round(quotient);
            if (!(quotient > Real(-1000)))
                return -1000.0f;
            return 1000.0f < rounded ? 1000.0f : rounded;
        }
        const float valueThreshold = std::bit_cast<float>(0x3a83126fu); // 0.001.
        if (std::fabs(Wide(value)) <= Wide(valueThreshold))
            return 0.0f;
        return value > 0.0f ? 1.0f : -1.0f;
    }
    static Real Response(const AdaptivePidView& view, volatile unsigned* actual, volatile unsigned& weight) {
        const unsigned index = actual[0];
        const Real wideWeight = Value(view.weights[index]);
        math::AverageWindow* const channel = view.channels[index];
        const unsigned divisor = Capture(channel->samples.mean);
        Store(weight, wideWeight);
        Store(actual[0], Wide(Ratio(view.response.samples.mean, Value(divisor))));
        const unsigned kind = view.kind(view.context);
        switch (kind) {
        case 0:
            return -((Wide(Value(actual[0])) * Value(weight)) * Value(actual[1]));
        case 1: {
            const Real numerator = -((Wide(Value(actual[0])) * Value(weight)) * Value(actual[1]));
            const Real denominator = Wide(Value(actual[0])) * Value(actual[0]) + Value(view.denominator);
            return numerator / denominator;
        }
        case 2:
            return -((Sign(Value(actual[1])) * Value(actual[0])) * Value(weight));
        case 3:
            return -((Sign(Value(actual[0])) * Value(weight)) * Value(actual[1]));
        case 4:
            Store(actual[0], Sign(Value(actual[0])));
            return -((Sign(Value(actual[1])) * Value(actual[0])) * Value(weight));
        case 5:
            return -((Wide(Value(weight)) * Value(actual[1])) * Value(actual[2]));
        default:
            return Real(0);
        }
    }
    static int SelectTerm(const AdaptivePidView& view) {
        const int clock = view.clock(view.context);
        const Real divided = static_cast<Real>(math::Calculation(clock) / Value(view.period));
        const Real position = divided * Wide(std::bit_cast<float>(0x3983126fu));
        return math::IntegerConversion::ToInt32(position) % 3;
    }
    static void Gain(const AdaptivePidView& view, int term, volatile unsigned* actual,
                     PidAdaptScratch& scratch) {
        // The third borrowed argument is overwritten before the other loads.
        Store(actual[2], Wide(Value(view.limits[term].unk_04)));
        const Real minimum = Value(view.limits[term].unk_00);
        const Real advanced = Wide(Value(scratch.rate)) * Value(actual[1]) + view.gains[term];
        Store(scratch.roundedGain, advanced);
        Real selected = advanced > minimum ? Wide(Value(scratch.roundedGain)) : minimum;
        const Real maximum = Value(actual[2]);
        if (maximum < selected)
            selected = maximum;
        view.gains[term] = Round(selected);
    }
    static void RecordAdaptation(const AdaptivePidView& view, int term, volatile unsigned* actual,
                                 PidAdaptScratch& scratch) {
        const int clock = view.clock(view.context);
        const math::Calculation wideClock = clock;
        const unsigned rate = scratch.rate;
        math::AverageWindow* const selected = view.channels[term];
        Store(actual[2], static_cast<Real>(wideClock * std::bit_cast<float>(0x3983126fu)));
        selected->Record(rate, actual[2]);
        for (int index = 0; index < 3; ++index)
            if (index != term) {
                const unsigned stamp = actual[2];
                math::AverageWindow* const channel = view.channels[index];
                channel->Record(0, stamp);
            }
        const float threshold = std::bit_cast<float>(0x3a83126fu);
        const Real step = Wide(Value(actual[1])) > threshold ? Wide(Value(actual[1])) : Wide(threshold);
        const Real first = Value(actual[0]);
        const unsigned stamp = actual[2];
        const Real derivative = (first - Value(view.previous)) / step;
        const unsigned word = Bits(Round(derivative));
        view.response.Record(word, stamp);
    }
    static unsigned Adapt(const AdaptivePidView& view, volatile unsigned* actual, PidAdaptScratch& scratch) {
        const int term = SelectTerm(view);
        const auto observed = view.term(view.context, term);
        scratch.rate = 0;
        if (std::fabs(observed) >= Wide(Value(view.thresholds[term]))) {
            const unsigned third = actual[2];
            const unsigned first = actual[0];
            volatile unsigned packet[3]{unsigned(term), first, third};
            volatile unsigned weight;
            Store(scratch.rate, Response(view, packet, weight));
            Gain(view, term, actual, scratch);
        }
        RecordAdaptation(view, term, actual, scratch);
        const unsigned first = actual[0];
        view.previous = first;
        return first;
    }
};
} // namespace
void RecordPidErrorSample(volatile unsigned& current, volatile unsigned& previous, unsigned sample,
                          unsigned step, bool noDerivative, bool noIntegral, unsigned& integral,
                          unsigned& derivative) {
    math::WithPrecision([&]<class Real> {
        PidKernel<Real>::Record(current, previous, sample, step, noDerivative, noIntegral, integral,
                                derivative);
    });
}
math::Calculation IntegratePidError(int count, const volatile float& integral, const volatile unsigned& scale,
                                    const volatile float& steps) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        return PidKernel<Real>::Integral(count, integral, scale, steps);
    });
}
math::Calculation CalculatePidOutput(const AdaptivePidView& view) {
    return math::WithPrecision(
        [&]<class Real>() -> math::Calculation { return PidKernel<Real>::Output(view); });
}
float CalculatePidRatio(const volatile float& response, float divisor) {
    return math::WithPrecision([&]<class Real> { return PidKernel<Real>::Ratio(response, divisor); });
}
math::Calculation CalculatePidResponse(const AdaptivePidView& view, volatile unsigned* actual,
                                       volatile unsigned& weight) {
    return math::WithPrecision(
        [&]<class Real>() -> math::Calculation { return PidKernel<Real>::Response(view, actual, weight); });
}
unsigned AdaptPid(const AdaptivePidView& view, volatile unsigned* actual, PidAdaptScratch& scratch) {
    return math::WithPrecision([&]<class Real> { return PidKernel<Real>::Adapt(view, actual, scratch); });
}
unsigned AdaptPidSpan(const AdaptivePidView& view, const volatile unsigned* actual) {
    const unsigned third = actual[3], second = actual[2];
    const unsigned delta = math::WithPrecision([&]<class Real> {
        return std::bit_cast<unsigned>(static_cast<float>(Real(Value(actual[1])) - Value(actual[0])));
    });
    volatile unsigned packet[3]{delta, second, third};
    PidAdaptScratch scratch;
    return AdaptPid(view, packet, scratch);
}
} // namespace nfs::ai

#include "game/ai/controllers/pid_error.h"
namespace nfs::ai {
unsigned TrackPid(const AdaptivePidView& view, PidError& error, volatile unsigned* actual,
                  volatile unsigned& errorWord) {
    const unsigned mode = actual[4];
    errorWord = math::WithPrecision([&]<class Real> {
        volatile float rounded = static_cast<float>(Real(Value(actual[1])) - Value(actual[0]));
        return std::bit_cast<unsigned>(float(rounded));
    });
    *reinterpret_cast<volatile unsigned char*>(&actual[1]) = mode == 2 || mode == 3;
    *reinterpret_cast<volatile unsigned char*>(&actual[4]) = mode == 1 || mode == 3;
    const unsigned noIntegral = actual[1], noDerivative = actual[4];
    const unsigned step = actual[3], difference = errorWord;
    error.Record(difference, step, noDerivative, noIntegral);
    const unsigned wanted = actual[0];
    const unsigned offset = math::WithPrecision([&]<class Real> {
        volatile float rounded = static_cast<float>(Real(error.derivativeHistory.mean) - Value(actual[2]));
        return std::bit_cast<unsigned>(float(rounded));
    });
    volatile unsigned packet[3]{offset, step, wanted};
    PidAdaptScratch scratch;
    return AdaptPid(view, packet, scratch);
}
} // namespace nfs::ai
