#pragma once
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cstdint>
namespace nfs::render::lighting_detail {
using Value=math::Calculation;
using Word=unsigned __attribute__((may_alias));
inline unsigned Bits(const volatile float& value) {return *reinterpret_cast<const volatile Word*>(&value);}
inline Value Load(float value) {
    volatile Value loaded=static_cast<Value>(value);
    return loaded;
}
template<class Real> struct Arithmetic {
    static std::uint64_t ValueBits(Value value) {return std::bit_cast<std::uint64_t>(static_cast<double>(value));}
    static bool Nan(std::uint64_t bits) {return (bits&0x7fffffffffffffffull)>0x7ff0000000000000ull;}
    template<char Operation> static Value Binary(Value a,Value b,std::uint64_t bitsB) {
        const auto bitsA=ValueBits(a);
        if(Nan(bitsA)||Nan(bitsB)) {
            auto selected=Nan(bitsA)?bitsA:bitsB;
            if(Nan(bitsA)&&Nan(bitsB)) {
                const auto first=bitsA&0x000fffffffffffffull,second=bitsB&0x000fffffffffffffull;
                if(second>first) selected=bitsB;
                else if(second==first) selected&=bitsB|0x7fffffffffffffffull;
            }
            return std::bit_cast<double>(selected|0x0008000000000000ull);
        }
        if constexpr(Operation=='+') return math::RoundCalculation<Real>(a+b);
        if constexpr(Operation=='-') return math::RoundCalculation<Real>(a-b);
        if constexpr(Operation=='*') return math::RoundCalculation<Real>(a*b);
        if constexpr(Operation=='/') return math::RoundCalculation<Real>(a/b);
    }
    template<char Operation> static Value Memory(Value a,const volatile float& b) {
        const unsigned bits=Bits(b);
        const float scalar=std::bit_cast<float>(bits);
        const std::uint64_t bitsB=(bits&0x7fffffffu)>0x7f800000u?
            (std::uint64_t{bits&0x80000000u}<<32)|0x7ff0000000000000ull|
            (std::uint64_t{bits&0x7fffffu}<<29):ValueBits(Load(scalar));
        return Binary<Operation>(a,Load(scalar),bitsB);
    }
    static Value Add(Value a,Value b) {return Binary<'+'>(a,b,ValueBits(b));}
    static Value Subtract(Value a,Value b) {return Binary<'-'>(a,b,ValueBits(b));}
    static Value Multiply(Value a,Value b) {return Binary<'*'>(a,b,ValueBits(b));}
    static Value Divide(Value a,Value b) {return Binary<'/'>(a,b,ValueBits(b));}
    static Value AddMemory(Value a,const volatile float& b) {return Memory<'+'>(a,b);}
    static Value MultiplyMemory(Value a,const volatile float& b) {return Memory<'*'>(a,b);}
    static Value SubtractMemory(Value a,const volatile float& b) {return Memory<'-'>(a,b);}
};
} // namespace nfs::render::lighting_detail
