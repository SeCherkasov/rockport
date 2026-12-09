#pragma once
#include "game/math/native_exponent.h"
#include "game/math/calculation.h"
#include <bit>
#include <cmath>
#include <cstdint>
namespace nfs::ai::potential_detail {
// Each operation has the selected significand width, retaining the exponent
// needed between the original F32 publications. NaN selection distinguishes an
// already loaded ST operand from a still signalling binary32 memory operand.
template <class Real> struct Arithmetic {
    using Value = math::Calculation;
    static Value Round(Value value) {
#if defined(__x86_64__)
        if constexpr (sizeof(Real) == sizeof(float)) {
            if (!std::isfinite(value) || value == 0)
                return value;
            if (std::fabs(value) >= 0x1p-126 && std::fabs(value) <= 0x1.fffffep127)
                return static_cast<float>(value);
            int exponent;
            const double fraction = ::nfs::math::NativeFrexp(value, &exponent);
            return ::nfs::math::NativeLdexp(double{static_cast<float>(fraction)}, exponent);
        }
#endif
        return value;
    }
    static std::uint64_t Bits(Value value) {
        return std::bit_cast<std::uint64_t>(static_cast<double>(value));
    }
    static bool Nan(std::uint64_t bits) { return (bits & 0x7fffffffffffffffull) > 0x7ff0000000000000ull; }
    static std::uint64_t MemoryBits(float value) {
        const unsigned bits = std::bit_cast<unsigned>(value);
        if ((bits & 0x7fffffffu) <= 0x7f800000u)
            return Bits(value);
        return (std::uint64_t{bits & 0x80000000u} << 32) | 0x7ff0000000000000ull |
               (std::uint64_t{bits & 0x7fffffu} << 29);
    }
    static Value Load(float value) {
        const auto bits = MemoryBits(value);
        return Nan(bits) ? std::bit_cast<double>(bits | 0x0008000000000000ull) : Value{value};
    }
    static Value Negate(Value value) { return std::bit_cast<double>(Bits(value) ^ 0x8000000000000000ull); }
    template <char Operation> static Value Binary(Value a, Value b, std::uint64_t bitsB) {
        const auto bitsA = Bits(a);
        if (Nan(bitsA) || Nan(bitsB)) {
            auto chosen = Nan(bitsA) ? bitsA : bitsB;
            if (Nan(bitsA) && Nan(bitsB)) {
                const auto first = bitsA & 0x000fffffffffffffull, second = bitsB & 0x000fffffffffffffull;
                if (second > first)
                    chosen = bitsB;
                else if (second == first)
                    chosen &= bitsB | 0x7fffffffffffffffull;
            }
            return std::bit_cast<double>(chosen | 0x0008000000000000ull);
        }
        if constexpr (Operation == '+')
            return Round(a + b);
        if constexpr (Operation == '-')
            return Round(a - b);
        if constexpr (Operation == '*')
            return Round(a * b);
        if constexpr (Operation == '/')
            return Round(a / b);
    }
    static Value Add(Value a, Value b) { return Binary<'+'>(a, b, Bits(b)); }
    static Value Subtract(Value a, Value b) { return Binary<'-'>(a, b, Bits(b)); }
    static Value Multiply(Value a, Value b) { return Binary<'*'>(a, b, Bits(b)); }
    static Value Divide(Value a, Value b) { return Binary<'/'>(a, b, Bits(b)); }
    static Value AddMemory(Value a, float b) { return Binary<'+'>(a, Value{b}, MemoryBits(b)); }
    static Value SubtractMemory(Value a, float b) { return Binary<'-'>(a, Value{b}, MemoryBits(b)); }
    static Value MultiplyMemory(Value a, float b) { return Binary<'*'>(a, Value{b}, MemoryBits(b)); }
    static Value DivideMemory(Value a, float b) { return Binary<'/'>(a, Value{b}, MemoryBits(b)); }
};
} // namespace nfs::ai::potential_detail
