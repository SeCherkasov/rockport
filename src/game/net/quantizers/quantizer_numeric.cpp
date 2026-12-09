#if defined(__x86_64__)
#include "game/net/quantizers/quantizer_descriptor.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/string/string.h"
#include <bit>
#include <cstdint>

namespace nfs::net {
namespace {
using Number = math::Calculation;
Number Load(unsigned bits) {
    volatile float value = std::bit_cast<float>(bits);
    volatile Number wide = value;
    return wide;
}
bool Nan(std::uint64_t bits) {
    return (bits & 0x7fffffffffffffffULL) > 0x7ff0000000000000ULL;
}
Number SelectNaN(Number a, std::uint64_t b, Number result) {
    const auto first = std::bit_cast<std::uint64_t>(a);
    if (!Nan(first) && !Nan(b)) return result;
    auto selected = Nan(first) ? first : b;
    if (Nan(first) && Nan(b) && (b & 0x8000000000000ULL)) {
        const auto x = first & 0x7fffffffffffffffULL;
        const auto y = b & 0x7fffffffffffffffULL;
        if (y > x) selected = b;
        else if (y == x) selected &= b | 0x7fffffffffffffffULL;
    }
    return std::bit_cast<double>(selected | 0x8000000000000ULL);
}
template<class Real, char Op> Number Binary(Number a, Number b) {
    Number value;
    if constexpr (Op == '+') value = a + b;
    if constexpr (Op == '-') value = a - b;
    if constexpr (Op == '*') value = a * b;
    if constexpr (Op == '/') value = a / b;
    volatile Number result = math::RoundCalculation<Real>(value);
    return SelectNaN(a, std::bit_cast<std::uint64_t>(b), result);
}
template<class Real, char Op> Number Memory(Number a, unsigned bits) {
    const Number b = Load(bits);
    const Number result = Binary<Real, Op>(a, b);
    const auto raw = (bits & 0x7fffffff) > 0x7f800000
        ? (std::uint64_t(bits & 0x80000000) << 32) | 0x7ff0000000000000ULL |
          (std::uint64_t(bits & 0x7fffff) << 29)
        : std::bit_cast<std::uint64_t>(b);
    return SelectNaN(a, raw, result);
}
void Store(volatile unsigned& cell, Number value) {
    cell = std::bit_cast<unsigned>(math::StoreCalculation32(value));
}
template<class Real> Number UnsignedValue(unsigned word) {
    const Number signedValue = std::bit_cast<int>(word); // FILD is exact.
    return (word & 0x80000000u)
        ? Binary<Real, '+'>(signedValue, 4294967296.0) : signedValue;
}
unsigned Count(Number value) {
    return static_cast<unsigned>(math::IntegerConversion::ToInt32(value));
}
template<class Real> Number Clamp(const volatile QuantizerDescriptor14C& d,
    Number value) {
    // FCOM/test AH,5/JP leaves unordered alone, just like the upper gate.
    if (value < Load(d.field_130)) value = Load(d.field_130);
    if (value > Load(d.field_134)) value = Load(d.field_134);
    return value;
}
template<class Real> unsigned EncodeValue(const volatile QuantizerDescriptor14C& d,
    Number value) {
    value = Clamp<Real>(d, value);
    value = Memory<Real, '-'>(value, d.field_130);
    value = Memory<Real, '/'>(value, d.field_13c);
    return Count(Binary<Real, '+'>(value, 0.5));
}
template<class Real> Number DecodeValue(const volatile QuantizerDescriptor14C& d,
    unsigned offset) {
    Number value = UnsignedValue<Real>(offset);
    value = Memory<Real, '*'>(value, d.field_13c);
    value = Memory<Real, '+'>(value, d.field_130);
    return Clamp<Real>(d, value);
}
}
unsigned QuantizerDescriptor14C::DescribeByStep(const char* name, float low,
    float high, float step) {
    volatile unsigned homes[] = {std::bit_cast<unsigned>(low),
        std::bit_cast<unsigned>(high), std::bit_cast<unsigned>(step)};
    return DescribeByStepBorrowed(name, homes);
}
unsigned QuantizerDescriptor14C::DescribeByBits(const char* name, float low,
    float high, unsigned bits) {
    volatile unsigned homes[] = {std::bit_cast<unsigned>(low),
        std::bit_cast<unsigned>(high), bits};
    return DescribeByBitsBorrowed(name, homes);
}
unsigned QuantizerDescriptor14C::DescribeByStepBorrowed(const char* name,
    volatile unsigned* homes) {
    str::Copy(reinterpret_cast<char*>(this), name);
    return math::WithPrecision([&]<class Real> {
        auto& d = *static_cast<volatile QuantizerDescriptor14C*>(this);
        const Number step = Load(homes[2]);
        const unsigned stepWord = homes[2];
        const Number doubled = Binary<Real, '+'>(step, step);
        const unsigned lowWord = homes[0], highWord = homes[1];
        Store(d.field_13c, doubled);
        const Number high = Load(homes[1]);
        d.field_130 = lowWord;
        const Number span = Memory<Real, '-'>(high, homes[0]);
        d.field_134 = highWord;
        d.field_138 = stepWord;
        Store(homes[2], span);
        const unsigned count = Count(Binary<Real, '+'>(
            Binary<Real, '/'>(span, doubled), 0.5)) + 1u;
        unsigned bits = 0, reach = 0;
        d.field_12c = 0;
        // The original masked shift loops for counts above 0x80000000.
        // Keep its domain and minimum one-bit representation unchanged.
        if (count != 0) {
            do { ++bits; reach = 1u << (bits & 31u); } while (reach < count);
            d.field_12c = bits;
        }
        const unsigned mask = reach - 1u;
        homes[1] = mask;
        const Number divisor = UnsignedValue<Real>(homes[1]);
        const Number unit = Binary<Real, '/'>(Load(homes[2]), divisor);
        d.field_140 = 0x7f7fffff;
        d.field_144 = 0xff7fffff;
        d.field_148 = 1;
        Store(d.field_13c, unit);
        Store(d.field_138, Binary<Real, '*'>(unit, 0.5));
        return count;
    });
}
unsigned QuantizerDescriptor14C::DescribeByBitsBorrowed(const char* name,
    volatile unsigned* homes) {
    str::Copy(reinterpret_cast<char*>(this), name);
    return math::WithPrecision([&]<class Real> {
        auto& d = *static_cast<volatile QuantizerDescriptor14C*>(this);
        const Number high = Load(homes[1]);
        const unsigned lowWord = homes[0];
        const Number span = Memory<Real, '-'>(high, homes[0]);
        const unsigned highWord = homes[1];
        d.field_130 = lowWord;
        const unsigned bits = homes[2];
        const unsigned mask = (1u << (bits & 31u)) - 1u;
        d.field_134 = highWord;
        d.field_12c = bits;
        homes[1] = mask;
        const Number divisor = UnsignedValue<Real>(homes[1]);
        const Number unit = Binary<Real, '/'>(span, divisor);
        d.field_140 = 0x7f7fffff;
        d.field_144 = 0xff7fffff;
        d.field_148 = 1;
        Store(d.field_13c, unit);
        Store(d.field_138, Binary<Real, '*'>(unit, 0.5));
        return mask;
    });
}
int QuantizerDescriptor14C::Encode(float value) const {
    return math::WithPrecision([&]<class Real> {
        return std::bit_cast<int>(EncodeValue<Real>(*this,
            Load(std::bit_cast<unsigned>(value))));
    });
}
math::Calculation QuantizerDescriptor14C::Decode(unsigned offset) const {
    return math::WithPrecision([&]<class Real> {
        return DecodeValue<Real>(*this, offset);
    });
}
math::Calculation QuantizerDescriptor14C::Quantize(float value) const {
    return math::WithPrecision([&]<class Real> {
        return DecodeValue<Real>(*this, EncodeValue<Real>(*this,
            Load(std::bit_cast<unsigned>(value))));
    });
}
} // namespace nfs::net
#endif
