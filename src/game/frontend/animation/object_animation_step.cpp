#include "game/frontend/animation/object_animation_step.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cmath>
#if defined(__i386__)
#include "core/hook.h"
#endif

namespace nfs::frontend {
namespace {
using Value=math::Calculation;
using Word=unsigned __attribute__((may_alias));
unsigned Bits(const volatile float& value) {
    return *reinterpret_cast<const volatile Word*>(&value);
}
void StoreBits(volatile float& destination,unsigned bits) {
    *reinterpret_cast<volatile Word*>(&destination)=bits;
}
Value Load(float value) {
    return static_cast<Value>(value);
}
template<class Real> struct Arithmetic {
    static std::uint64_t ValueBits(Value value) {return std::bit_cast<std::uint64_t>(static_cast<double>(value));}
    static bool Nan(std::uint64_t bits) {return (bits&0x7fffffffffffffffull)>0x7ff0000000000000ull;}
    template<char Operation> static Value Binary(Value a,Value b,std::uint64_t bitsB) {
        const auto bitsA=ValueBits(a);
        if(Nan(bitsA)||Nan(bitsB)) {
            auto selected=Nan(bitsA)?bitsA:bitsB;
            if(Nan(bitsA)&&Nan(bitsB)) {
                const auto first=bitsA&0x000fffffffffffffull;
                const auto second=bitsB&0x000fffffffffffffull;
                if(second>first) selected=bitsB;
                else if(second==first) selected&=bitsB|0x7fffffffffffffffull;
            }
            return std::bit_cast<double>(selected|0x0008000000000000ull);
        }
        if constexpr(Operation=='+') return math::RoundCalculation<Real>(a+b);
        if constexpr(Operation=='-') return math::RoundCalculation<Real>(a-b);
        if constexpr(Operation=='*') return math::RoundCalculation<Real>(a*b);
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
    static Value AddMemory(Value a,const volatile float& b) {return Memory<'+'>(a,b);}
    static Value MultiplyMemory(Value a,const volatile float& b) {return Memory<'*'>(a,b);}
};
#if defined(__i386__)
template<class T> T& Field(void* object,unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object)+offset);
}
ObjectAnimationState Borrow(void* object) {
    return {Field<unsigned>(object,0x5c),Field<float>(object,0x70),Field<float>(object,0x74),
            Field<float>(object,0x80),Field<float>(object,0x84),Field<void*>(object,0x88),
            Field<void*>(object,0x8c),Field<float>(object,0x94),Field<float>(object,0x98),
            Field<float>(object,0x9c),Field<float>(object,0xa0),Field<float>(object,0xa4),
            Field<float>(object,0xa8)};
}
#endif
} // namespace

unsigned ResetObjectAnimation(ObjectAnimationState& state) {
    StoreBits(state.across,Bits(state.targetAcross));
    StoreBits(state.down,Bits(state.targetDown));
    unsigned flags=state.flags&0xffffff9du;
    state.flags=flags;
    if(state.acrossTrack==nullptr) {
        flags&=0xfffffff7u;
        state.flags=flags;
        StoreBits(state.across,0);
    }
    if(state.downTrack==nullptr) {
        state.flags=state.flags&0xffffffefu;
        StoreBits(state.down,0);
    }
    return flags;
}
static void AdvanceObjectAnimationArgument(ObjectAnimationState& state,const volatile float& elapsed) {
    math::WithPrecision([&]<class Real>() {
        using Op=Arithmetic<Real>;
        const Value travelled=Op::AddMemory(Op::MultiplyMemory(Load(elapsed),state.pulseRate),state.pulse);
        state.pulse=math::StoreCalculation32(travelled);
        // Both comparisons use the held wide result, including after FST32.
        if(travelled<0 || travelled>1) {
            StoreBits(state.pulse,travelled<0?0u:0x3f800000u);
            const Value reversed=-Load(state.pulseRate);
            state.pulseRate=math::StoreCalculation32(reversed);
        }
        if((state.flags&2u)==0) return;
        const Value across=Load(state.directionAcross);
        const Value down=Load(state.directionDown);
        const Value projection=Op::Add(Op::MultiplyMemory(down,state.axisDown),Op::MultiplyMemory(across,state.axisAcross));
        const Value distance=Op::MultiplyMemory(std::fabs(projection),elapsed);
        const Value movedAcross=Op::AddMemory(Op::Multiply(across,distance),state.across);
        // Only the down product is spilled before adding the old coordinate.
        const float downProduct=math::StoreCalculation32(Op::Multiply(down,distance));
        state.across=math::StoreCalculation32(movedAcross);
        const Value movedDown=Op::AddMemory(Load(downProduct),state.down);
        state.down=math::StoreCalculation32(movedDown);
        const Value plane=Op::Add(Op::MultiplyMemory(down,state.targetDown),Op::MultiplyMemory(across,state.targetAcross));
        const Value movedProjection=Op::Add(Op::Multiply(movedDown,down),Op::Multiply(movedAcross,across));
        if(Op::Subtract(plane,movedProjection)<0) ResetObjectAnimation(state);
    });
}
void AdvanceObjectAnimation(ObjectAnimationState& state,float elapsed) {
    AdvanceObjectAnimationArgument(state,elapsed);
}
void AdvanceObjectAnimationTicks(ObjectAnimationState& state,const volatile int& elapsed) {
    const int held=elapsed;
    // FILD32 itself is exact even under PC24; FST32 owns the first rounding.
    const float step=math::StoreCalculation32(static_cast<Value>(held));
    AdvanceObjectAnimation(state,step);
}
#if defined(__i386__)
void AdvanceObjectAnimationTicks(void* object,const volatile int& elapsed) {
    auto state=Borrow(object);
    AdvanceObjectAnimationTicks(state,elapsed);
}
void NFS_THISCALL Advance_5b6550(void* object,float elapsed) {
    auto state=Borrow(object);
    AdvanceObjectAnimationArgument(state,elapsed);
}
unsigned NFS_THISCALL ClearFlags_5afa10(void* object) {
    auto state=Borrow(object);
    return ResetObjectAnimation(state);
}
#endif
} // namespace nfs::frontend
#if defined(__i386__)
NFS_BIND_CODE(0x005b6550,nfs::frontend::Advance_5b6550);
NFS_DIAGNOSTIC_CODE(0x005b6550,nfs::frontend::Advance_5b6550);
NFS_BIND_CODE(0x005afa10,nfs::frontend::ClearFlags_5afa10);
NFS_DIAGNOSTIC_CODE(0x005afa10,nfs::frontend::ClearFlags_5afa10);
#endif
