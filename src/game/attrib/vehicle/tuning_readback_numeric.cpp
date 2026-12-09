#include "game/attrib/vehicle/tuning_readback_numeric.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cfenv>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <initializer_list>
namespace nfs::attrib {
namespace {
using Number = math::Calculation;
using Word = unsigned __attribute__((may_alias));
Number Load(const volatile float& value) { volatile Number loaded = value; return loaded; }
void Clear(volatile float& value) { *reinterpret_cast<volatile Word*>(&value) = 0; }
#if defined(__x86_64__)
bool Nan(std::uint64_t bits) { return (bits & 0x7fffffffffffffffULL) > 0x7ff0000000000000ULL; }
Number SelectNaN(Number a, std::uint64_t b, Number result) {
    const auto first = std::bit_cast<std::uint64_t>(a);
    if (!Nan(first) && !Nan(b)) return result;
    auto selected = Nan(first) ? first : b;
    if (Nan(first) && Nan(b) && (b & 0x8000000000000ULL)) {
        const auto x = first & 0x7fffffffffffffffULL, y = b & 0x7fffffffffffffffULL;
        if (y > x) selected = b;
        else if (y == x) selected &= b | 0x7fffffffffffffffULL;
    }
    return std::bit_cast<double>(selected | 0x8000000000000ULL);
}
#endif
template<class Real, char Operation> Number Binary(Number a, Number b) {
    Number result;
    if constexpr (Operation == '+') result = a + b;
    if constexpr (Operation == '-') result = a - b;
    if constexpr (Operation == '*') result = a * b;
    if constexpr (Operation == '/') result = a / b;
    volatile Number evaluated = math::RoundCalculation<Real>(result);
#if defined(__x86_64__)
    return SelectNaN(a, std::bit_cast<std::uint64_t>(b), evaluated);
#else
    return evaluated;
#endif
}
template<class Real, char Operation> Number Memory(Number a, const volatile float& memory) {
    const unsigned bits = *reinterpret_cast<const volatile Word*>(&memory);
    const float word = std::bit_cast<float>(bits);
    const Number b = Load(word);
    const Number result = Binary<Real, Operation>(a, b);
#if defined(__x86_64__)
    const auto raw = (bits & 0x7fffffff) > 0x7f800000
        ? (std::uint64_t(bits & 0x80000000) << 32) | 0x7ff0000000000000ULL |
          (std::uint64_t(bits & 0x7fffff) << 29)
        : std::bit_cast<std::uint64_t>(b);
    return SelectNaN(a, raw, result);
#else
    return result;
#endif
}
template<class Real> Number Ratio(int level, int top) {
#if defined(__x86_64__)
    if constexpr (std::is_same_v<Real, float>) {
        // FILD does not first round either signed DWORD to binary32.
        // Form the 24-bit quotient directly, avoiding a binary64 halfway tie.
        volatile double evaluated = double(level) / double(top);
        if (level == 0) return evaluated;
        const bool negative = (level < 0) != (top < 0);
        const std::uint64_t n = level < 0 ? -std::int64_t(level) : level;
        const std::uint64_t d = top < 0 ? -std::int64_t(top) : top;
        int exponent = int(std::bit_width(n)) - int(std::bit_width(d));
        if (exponent >= 0 ? n < (d << exponent) : (n << -exponent) < d) --exponent;
        const int shift = 23 - exponent;
        const std::uint64_t numerator = shift >= 0 ? n << shift : n;
        const std::uint64_t denominator = shift >= 0 ? d : d << -shift;
        std::uint64_t quotient = numerator / denominator;
        const std::uint64_t remainder = numerator % denominator;
        if (remainder != 0) {
            std::feraiseexcept(FE_INEXACT);
            const int mode = std::fegetround();
            if ((mode == FE_TONEAREST && (2 * remainder > denominator ||
                (2 * remainder == denominator && (quotient & 1)))) ||
                (mode == FE_UPWARD && !negative) || (mode == FE_DOWNWARD && negative)) ++quotient;
        }
        const double result = math::NativeLdexp(double(quotient), exponent - 23);
        return negative ? -result : result;
    }
#endif
    return Binary<Real, '/'>(Number(level), Number(top));
}
template<class Real> Number Fraction(TuningReadbackSource& source, void* handle,
                                    int slot, const TuningReadbackData& data) {
    const int maximum = source.MaximumLevel(handle, slot);
    if (maximum == 0) return Load(data.zero);
    const int level = std::bit_cast<int>(source.Level(handle, unsigned(slot)));
    if (level == maximum) return Load(data.one);
    return Ratio<Real>(level, maximum);
}
template<class Real> bool Blend(TuningReadbackSource& source, void* handle,
                               volatile float* output, const TuningReadbackData& data) {
    struct Triple { float values[3]; } low{}, high{};
    unsigned lowWords[3]{}, highWords[3]{};
    if (!source.Bounds(handle, false, lowWords)) return false;
    if (!source.Bounds(handle, true, highWords)) return false;
    std::memcpy(low.values, lowWords, sizeof lowWords);
    std::memcpy(high.values, highWords, sizeof highWords);
    Clear(output[2]); Clear(output[1]); Clear(output[0]);
    volatile float columns[3]{}, installed[3]{}, running[3]{};
    for (unsigned slot = 0; slot != 7; ++slot) {
        volatile float share = math::StoreCalculation32(Fraction<Real>(source, handle, int(slot), data));
        for (unsigned i : {1u, 2u, 0u}) running[i] = math::StoreCalculation32(Memory<Real, '+'>(Load(running[i]), data.weights[slot][i]));
        const unsigned flags = source.InstalledFlags(handle);
        if ((flags & (1u << slot)) != 0)
            for (unsigned i : {1u, 2u, 0u}) installed[i] = math::StoreCalculation32(Memory<Real, '+'>(Load(installed[i]), data.weights[slot][i]));
        for (unsigned i : {1u, 2u, 0u}) {
            columns[i] = math::StoreCalculation32(Memory<Real, '+'>(Load(columns[i]), data.weights[slot][i]));
            const Number product = Memory<Real, '*'>(Load(share), data.weights[slot][i]);
            output[i] = math::StoreCalculation32(Memory<Real, '+'>(product, output[i]));
        }
    }
    for (unsigned i : {1u, 2u, 0u})
        if (Load(columns[i]) > Load(data.epsilon)) output[i] = math::StoreCalculation32(Memory<Real, '/'>(Load(output[i]), columns[i]));
    for (unsigned i : {1u, 2u, 0u}) {
        if (!(Load(running[i]) > Load(data.epsilon))) continue;
        const Number ratio = Memory<Real, '/'>(Load(installed[i]), running[i]);
        Number value = Memory<Real, '-'>(Load(data.one), high.values[i]);
        value = Binary<Real, '*'>(value, ratio);
        value = Memory<Real, '+'>(value, high.values[i]);
        high.values[i] = math::StoreCalculation32(value);
        Number changedLow = Memory<Real, '-'>(value, low.values[i]);
        changedLow = Binary<Real, '*'>(changedLow, ratio);
        changedLow = Memory<Real, '*'>(changedLow, data.correction);
        changedLow = Memory<Real, '+'>(changedLow, low.values[i]);
        low.values[i] = math::StoreCalculation32(changedLow);
        value = Memory<Real, '*'>(ratio, data.correction);
        value = Memory<Real, '+'>(value, data.one);
        value = Memory<Real, '*'>(value, output[i]);
        const bool below = value < Load(data.one);
        output[i] = math::StoreCalculation32(value);
        if (!below) value = Load(data.one);
        output[i] = math::StoreCalculation32(value);
    }
    for (unsigned i : {1u, 2u, 0u}) {
        Number value = Memory<Real, '-'>(Load(high.values[i]), low.values[i]);
        value = Memory<Real, '*'>(value, output[i]);
        value = Memory<Real, '+'>(value, low.values[i]);
        output[i] = math::StoreCalculation32(value);
    }
    return true;
}
}
math::Calculation ReadUpgradeFraction(TuningReadbackSource& source, void* handle, int slot,
                                      const TuningReadbackData& data) {
    return math::WithPrecision([&]<class Real>() { return Fraction<Real>(source, handle, slot, data); });
}
bool BlendTuningReadback(TuningReadbackSource& source, void* handle, volatile float* output,
                        const TuningReadbackData& data) {
    return math::WithPrecision([&]<class Real>() { return Blend<Real>(source, handle, output, data); });
}
} // namespace nfs::attrib
