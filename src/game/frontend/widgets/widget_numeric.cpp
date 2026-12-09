#include "game/frontend/widgets/widget_numeric.h"
#if defined(__x86_64__)
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstdint>

namespace nfs::frontend {
namespace {
using Number = math::Calculation;
using AliasedWord = unsigned __attribute__((may_alias));
float Float(unsigned value) { return std::bit_cast<float>(value); }
unsigned Word(float value) { return std::bit_cast<unsigned>(value); }
Number Load(float value) { return static_cast<Number>(value); }
Number Wide(unsigned value) { return Load(Float(value)); }
float Store(Number value) { return math::StoreCalculation32(value); }

// FLD32 quiets its operand, whereas a later arithmetic memory operand still
// carries its original signaling bit. Preserve that distinction for NaN choice.
template<class Precision> struct Arithmetic {
    static std::uint64_t Bits(Number value) { return std::bit_cast<std::uint64_t>(value); }
    static bool Nan(std::uint64_t bits) {
        return (bits & 0x7fffffffffffffffull) > 0x7ff0000000000000ull;
    }
    template<char Operation>
    static Number Binary(Number a, Number b, std::uint64_t bitsB) {
        const auto bitsA = Bits(a);
        if (Nan(bitsA) || Nan(bitsB)) {
            auto selected = Nan(bitsA) ? bitsA : bitsB;
            if (Nan(bitsA) && Nan(bitsB)) {
                const auto first = bitsA & 0x000fffffffffffffull;
                const auto second = bitsB & 0x000fffffffffffffull;
                if (second > first) selected = bitsB;
                else if (second == first) selected &= bitsB | 0x7fffffffffffffffull;
            }
            return std::bit_cast<double>(selected | 0x0008000000000000ull);
        }
        if constexpr (Operation == '+') return math::RoundCalculation<Precision>(a + b);
        if constexpr (Operation == '-') return math::RoundCalculation<Precision>(a - b);
        if constexpr (Operation == '*') return math::RoundCalculation<Precision>(a * b);
        if constexpr (Operation == '/') return math::RoundCalculation<Precision>(a / b);
    }
    template<char Operation>
    static Number Memory(Number a, const volatile float& b) {
        const unsigned bits = *reinterpret_cast<const volatile AliasedWord*>(&b);
        const Number loaded = Load(Float(bits));
        const auto bitsB = (bits & 0x7fffffffu) > 0x7f800000u
            ? (std::uint64_t{bits & 0x80000000u} << 32) | 0x7ff0000000000000ull |
                (std::uint64_t{bits & 0x7fffffu} << 29)
            : Bits(loaded);
        return Binary<Operation>(a, loaded, bitsB);
    }
    static Number Add(Number a, Number b) { return Binary<'+'>(a, b, Bits(b)); }
    static Number Sub(Number a, Number b) { return Binary<'-'>(a, b, Bits(b)); }
    static Number Mul(Number a, Number b) { return Binary<'*'>(a, b, Bits(b)); }
    static Number Div(Number a, Number b) { return Binary<'/'>(a, b, Bits(b)); }
};
} // namespace

const SliderControl::Table& SliderControl::NumericOperations() {
    static const Table operations{
        [](SliderControl* control) { control->UpdateGeometry(); },
        [](SliderControl* control, unsigned lo, unsigned hi, unsigned step,
           unsigned value, unsigned width) {
            control->Configure(lo, hi, step, value, width);
        }};
    return operations;
}

const SliderControl::Table& TwoStageSlider::NumericOperations() {
    // The embedded control is the original first subobject, so its virtual
    // geometry publication reaches the containing two-stage consumer.
    static_assert(__builtin_offsetof(TwoStageSlider, control) == 0);
    static const SliderControl::Table operations{
        [](SliderControl* control) {
            reinterpret_cast<TwoStageSlider*>(control)->UpdateGeometry();
        },
        [](SliderControl* control, unsigned lo, unsigned hi, unsigned step,
           unsigned value, unsigned width) {
            control->Configure(lo, hi, step, value, width);
        }};
    return operations;
}

math::Calculation SliderControl::Value() const { return Load(value); }

bool SliderControl::Step(unsigned message) {
    const bool changed = math::WithPrecision([&]<class Precision>() {
        using Op = Arithmetic<Precision>;
        if (message != 0xb5971bf1u && message != 0x9120409eu) return false;
        const Number input = message == 0xb5971bf1u ? Load(increment) : Load(value);
        const unsigned old = valueWord;
        Number selected = message == 0xb5971bf1u
            ? Op::template Memory<'+'>(input, value)
            : Op::template Memory<'-'>(input, increment);
        previousWord = old;
        const Number bound = message == 0xb5971bf1u ? Load(upper) : Load(lower);
        if (message == 0xb5971bf1u ? bound < selected : bound > selected) selected = bound;
        value = Store(selected);
        if (selected != (message == 0xb5971bf1u ? Load(upper) : Load(lower))) return true;
        const Number repeated = message == 0xb5971bf1u ? Load(upper) : Load(lower);
        return Load(previous) != repeated;
    });
    table->geometry(this);
    return changed;
}

void SliderControl::Configure(unsigned lo, unsigned hi, unsigned inc,
                              unsigned start, unsigned width) {
    const Number incoming = Wide(start);
    const unsigned high = hi;
    const bool above = incoming > Wide(lo);
    const unsigned low = lo;
    upperWord = high;
    lowerWord = low;
    Number selected = above ? Wide(start) : Wide(lo);
    if (!(selected < Wide(hi))) selected = Wide(hi);
    const unsigned incrementWord = inc;
    value = Store(selected);
    const unsigned scaleBits = width;
    initial = Store(selected);
    stepWord = incrementWord;
    scaleWord = scaleBits;
}

void SliderControl::SetValue(unsigned bits) {
    const Number low = Load(lower);
    const unsigned old = valueWord;
    const Number incoming = Wide(bits);
    previousWord = old;
    const Number selected = incoming > low ? incoming : low;
    const unsigned high = upperWord;
    if (selected < Wide(high)) value = Store(selected);
    else valueWord = high;
}

void SliderControl::UpdateGeometry() {
    math::WithPrecision([&]<class Precision>() {
        using Op = Arithmetic<Precision>;
        Number divisor = Op::template Memory<'-'>(Load(upper), lower);
        if (divisor == 0) { upperWord = 0x3f800000; divisor = 1; lowerWord = 0; }
        const Number current = Load(value);
        void* const extentBar = bar;
        const Number numerator = Op::template Memory<'-'>(current, lower);
        const float length = Store(Op::template Memory<'*'>(Op::Div(numerator, divisor), scale));
        float across, down, spare;
        publication->Extent(extentBar, &down, &across);
        publication->SetExtent(extentBar, Word(length), Word(across));
        publication->Origin(frame, &across, &down);
        publication->Origin(frame, &spare, &down);
        const Number baseline = Op::Sub(Load(down), 12);
        void* const placed = bar;
        down = Store(baseline);
        const unsigned baselineWord = Word(down);
        const float barX = Store(Op::Add(Load(across), 2));
        publication->Place(placed, Word(barX), baselineWord);
        void* const scaled = bar;
        publication->ReadScale(scaled, &spare, &down);
        publication->WriteScale(scaled, Word(length), Word(down));
        const Number firstValue = Op::Sub(Load(across), 1.5);
        void* const first = firstMarker;
        const float firstX = Store(firstValue);
        publication->Place(first, Word(firstX), baselineWord);
        const Number secondValue = Op::template Memory<'+'>(Load(across), length);
        void* const second = secondMarker;
        const float secondX = Store(Op::Sub(secondValue, 7));
        publication->Place(second, Word(secondX), baselineWord);
        void* const output = label;
        if (output) publication->Integer(output, math::IntegerConversion::ToInt32(Load(value)));
    });
}

void TwoStageSlider::SetSecondaryValue(unsigned bits) {
    const Number low = Load(control.lower);
    const Number incoming = Wide(bits);
    const Number selected = incoming > low ? incoming : low;
    const unsigned high = control.upperWord;
    if (selected < Wide(high)) secondaryValue = Store(selected);
    else secondaryWord = high;
}

void TwoStageSlider::Configure(unsigned lo, unsigned hi, unsigned inc,
                               unsigned start, unsigned secondary, unsigned width) {
    control.Configure(lo, hi, inc, start, width);
    const Number low = Wide(lo), incoming = Wide(secondary);
    const Number selected = low > incoming ? low : incoming;
    if (selected < Wide(hi)) secondaryValue = Store(selected);
    else secondaryWord = hi;
}

void TwoStageSlider::UpdateGeometry() {
    auto& c = control;
    auto& out = *c.publication;
    math::WithPrecision([&]<class Precision>() {
        using Op = Arithmetic<Precision>;
        Number span = Op::template Memory<'-'>(Load(c.upper), c.lower);
        if (span == 0) { c.upperWord = 0x3f800000; span = 1; c.lowerWord = 0; }
        const Number inverse = Op::Div(1, span);
        void* const bar = c.bar;
        const float reciprocal = Store(inverse);
        const Number numerator = Op::Sub(Load(c.value), Load(c.lower));
        const float fraction = Store(Op::template Memory<'*'>(Op::Mul(numerator, Load(reciprocal)), c.scale));
        float extentAcross = 0, extentDown = 0;
        out.Extent(bar, &extentAcross, &extentDown);
        out.SetExtent(bar, Word(fraction), Word(extentDown));
        float originAcross = extentDown, originDown = extentAcross;
        out.Origin(c.frame, &originAcross, &originDown);
        float secondAcross = originDown, secondDown = fraction;
        out.Origin(c.frame, &secondAcross, &secondDown);
        const unsigned baseline = Word(secondDown);
        out.Place(c.bar, Word(originAcross), baseline);
        void* const scaled = c.bar;
        float scaledAcross = secondAcross, scaledDown = secondDown;
        out.ReadScale(scaled, &scaledAcross, &scaledDown);
        out.WriteScale(scaled, Word(fraction), Word(scaledDown));
        const Number secondary = Op::Sub(Load(secondaryValue), Load(c.lower));
        void* const marker = c.unkC;
        const float secondaryFraction = Store(Op::Mul(secondary, Load(reciprocal)));
        const Number markerDistance = Op::Mul(Load(secondaryFraction), Load(c.scale));
        const float markerX = Store(Op::Add(markerDistance, Load(originAcross)));
        out.Place(marker, Word(markerX), baseline);
        void* const caption = c.label;
        if (caption) out.Integer(caption, math::IntegerConversion::ToInt32(Load(c.value)));
        void* const additional = secondBar;
        if (!additional) return;
        const float length = Store(Op::template Memory<'*'>(Load(secondaryFraction), c.scale));
        float secondExtentAcross = scaledAcross, secondExtentDown = secondaryFraction;
        out.Extent(additional, &secondExtentAcross, &secondExtentDown);
        out.SetExtent(additional, Word(length), Word(secondExtentDown));
        void* const scaledSecond = secondBar;
        float secondScaledAcross = secondExtentAcross, secondScaledDown = secondExtentDown;
        out.ReadScale(scaledSecond, &secondScaledAcross, &secondScaledDown);
        out.WriteScale(scaledSecond, Word(length), Word(secondScaledDown));
        out.Place(secondBar, Word(originAcross), baseline);
    });
}

void TuningSlider::Act(unsigned, unsigned action) {
    if (!enabled) return;
    math::WithPrecision([&]<class Precision>() {
        using Op = Arithmetic<Precision>;
        if (action == 0xb5971bf1u) value = Store(Op::template Memory<'+'>(Load(step), value));
        else if (action == 0x9120409eu) value = Store(Op::template Memory<'-'>(Load(value), step));
        const Number low = Load(minimum);
        Number selected = Load(value);
        if (!(selected > low)) selected = low;
        const unsigned highWord = maximumWord;
        if (!(selected < Wide(highWord))) selected = Wide(highWord);
        value = Store(selected);
        const unsigned leftLow = left.lowerWord;
        const Number high = Load(maximum);
        const unsigned oldLeft = left.valueWord;
        const Number sum = Op::template Memory<'+'>(high, minimum);
        const Number centre = Op::template Memory<'+'>(Op::Mul(sum, 0.5), minimum);
        left.previousWord = oldLeft;
        Number leftValue = Op::Sub(centre, selected);
        if (!(leftValue > Wide(leftLow))) leftValue = Wide(leftLow);
        const unsigned leftHigh = left.upperWord;
        if (!(leftValue < Wide(leftHigh))) leftValue = Wide(leftHigh);
        left.value = Store(leftValue);
        const unsigned rightLow = right.lowerWord;
        Number rightValue = Load(value);
        const unsigned oldRight = right.valueWord;
        const bool above = rightValue > Wide(rightLow);
        right.previousWord = oldRight;
        if (!above) rightValue = Wide(rightLow);
        const unsigned rightHigh = right.upperWord;
        if (!(rightValue < Wide(rightHigh))) rightValue = Wide(rightHigh);
        right.value = Store(rightValue);
    });
    const auto* const dispatch = table;
    accepted = 1;
    dispatch->notify(this, action);
    table->refresh(this);
}

void TuningSlider::SetRange(unsigned lo, unsigned hi, unsigned inc, unsigned current) {
    math::WithPrecision([&]<class Precision>() {
        using Op = Arithmetic<Precision>;
        const Number low = Wide(lo);
        const unsigned lowWord = lo;
        const Number sum = Op::Add(low, Wide(hi));
        const unsigned increment = inc, highWord = hi;
        const Number midpoint = Op::Mul(sum, 0.5);
        minimumWord = lowWord;
        const unsigned currentWord = current;
        const float rounded = Store(midpoint);
        const Number middle = Load(rounded);
        maximumWord = highWord;
        const Number leftSum = Op::Add(middle, Wide(lo));
        valueWord = currentWord;
        const Number reach = Op::Sub(leftSum, Wide(current));
        const unsigned middleWord = Word(rounded);
        stepWord = increment;
        const auto* const operations = left.table;
        const float roundedReach = Store(reach);
        operations->configure(&left, lo, middleWord, 0, Word(roundedReach), 0xc2a40000);
        const Number freshHigh = Load(maximum);
        const unsigned freshValue = valueWord;
        const Number rightSum = Op::template Memory<'+'>(freshHigh, minimum);
        const auto* const rightOperations = right.table;
        const unsigned freshHighWord = maximumWord;
        const float centre = Store(Op::Mul(rightSum, 0.5));
        rightOperations->configure(&right, Word(centre), freshHighWord, 0, freshValue, 0x42a40000);
    });
}

void TuningSlider::Refresh() {
    const unsigned key = captionKey;
    void* const caption = label;
    publication->Caption(caption, key);
    math::WithPrecision([&]<class Precision>() {
        using Op = Arithmetic<Precision>;
        const Number current = Load(value);
        const Number numerator = Op::template Memory<'-'>(current, minimum);
        void* const output = valueText;
        const Number high = Load(maximum);
        const Number denominator = Op::template Memory<'-'>(high, minimum);
        const double displayed = Op::Mul(Op::Div(numerator, denominator), 10);
        publication->Number(output, displayed);
    });
    if (enabled) {
        publication->Script(label, 0x7ab5521a);
        publication->Script(group, 0x1744b3);
    } else {
        publication->Script(label, 0x163c76);
        publication->Script(group, 0x163c76);
    }
    left.table->geometry(&left);
    right.table->geometry(&right);
}
} // namespace nfs::frontend
#endif
