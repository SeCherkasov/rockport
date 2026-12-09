#include "game/car/powertrain/engineracer.h"
#include "core/hook.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstdint>

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) RawWord { volatile unsigned bits; };
float Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
float Zero() { return Constant(NFS_AT(sharedFloatZero)); }
float One() { return Constant(NFS_AT(sharedUnitAndBaseInterface)); }
float Read(volatile unsigned& word) {
    return std::bit_cast<float>(static_cast<unsigned>(word));
}
inline void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline void Observed(bool& value) {
    asm volatile("" : "+r"(value) : : "memory");
}
inline __attribute__((always_inline))
void Publish(volatile unsigned& word, long double value) {
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
}
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
const volatile RawWord* Sample(EngineRpmLimits* held, unsigned index) {
    const unsigned count = attrib::ArrayGetCount(&held->brakingSamples);
    if (index >= count) {
        return static_cast<const RawWord*>(attrib::DefaultValuePtr(4));
    }
    const unsigned address = static_cast<unsigned>(
        reinterpret_cast<std::uintptr_t>(held)) + index * 4u + 0x44u;
    return reinterpret_cast<const volatile RawWord*>(address);
}

// Per-call interpolation state. Only incoming aliases the two original formals;
// fraction is the private native F32 word, not an additional curve rounding.
struct RacerBrakeCurve {
    EngineRacer& engine;
    RacerBrakeArguments& incoming;
    unsigned last;
    unsigned index;
    float fraction;

    long double Locate() {
        EngineRpmLimits* const record = engine.rpmLimits;
        long double lower = record->minimum;
        Ordered(lower);
        long double top = record->unlimitedMaximum;
        Ordered(top);
        long double middle = record->maximum;
        Ordered(middle);
        const unsigned lowerBits = reinterpret_cast<const volatile RawWord*>(
            &record->minimum)->bits;
        const float probe = Read(incoming.position);
        long double placed = probe < middle ?
            static_cast<long double>(Read(incoming.position)) : middle;
        if (std::bit_cast<float>(lowerBits) > placed) {
            placed = std::bit_cast<float>(lowerBits);
        }
        long double distance = placed - lower;
        Ordered(distance);
        const long double span = top - lower;
        long double ratio = distance / span;
        Ordered(ratio);
        incoming.position = last;
        long double product = ratio * static_cast<long double>(
            static_cast<unsigned>(incoming.position));
        Ordered(product);
        // Same numerical owner as the native _ftol entry: preserve the CW and
        // its F32 remainder correction, then retain the low reply DWORD.
        index = static_cast<unsigned>(math::IntegerConversion::ToInt64(product));
        incoming.position = index;
        long double integral = static_cast<long double>(
            static_cast<unsigned>(incoming.position));
        Ordered(integral);
        EngineRpmLimits* held = engine.rpmLimits;
        asm volatile("" : "+r"(held) : : "memory");
        fraction = Narrow(product - integral);
        return ReadFirst(held);
    }

    long double ReadFirst(EngineRpmLimits* held) {
        const unsigned first = Sample(held, index)->bits;
        incoming.position = first;
        const unsigned next = index + 1u;
        const unsigned neighbour = next < last ? next : last;
        EngineRpmLimits* const current = engine.rpmLimits;
        const unsigned secondBits = Sample(current, neighbour)->bits;
        long double blended = std::bit_cast<float>(secondBits);
        Ordered(blended);
        // Array/default callbacks may overwrite the original first-sample word.
        blended -= Read(incoming.position);
        Ordered(blended);
        blended *= fraction;
        Ordered(blended);
        blended += Read(incoming.position);
        Publish(incoming.position, blended);
        return blended;
    }

    long double Scale(long double blended) {
        bool belowOne = blended < One();
        Observed(belowOne);
        long double selected;
        if (!belowOne) {
            selected = One();
        } else {
            const float rounded = Read(incoming.position);
            selected = Zero() > Read(incoming.position) ? Zero() : rounded;
        }
        long double answer = selected * Read(incoming.scale);
        Ordered(answer);
        return -answer;
    }
};
}  // namespace

long double EngineRacer::BrakingTorque(RacerBrakeArguments& incoming) {
    EngineRpmLimits* const initial = rpmLimits;
    const unsigned count = attrib::ArrayGetCount(&initial->brakingSamples);
    if (count <= 1u) {
        EngineRpmLimits* const current = rpmLimits;
        const volatile RawWord* const sample = Sample(current, 0);
        long double scale = Read(incoming.scale);
        Ordered(scale);
        long double answer = scale * std::bit_cast<float>(
            static_cast<unsigned>(sample->bits));
        Ordered(answer);
        return -answer;
    }
    RacerBrakeCurve curve{*this, incoming, count - 1u, 0u, 0.0f};
    const long double blended = curve.Locate();
    return curve.Scale(blended);
}

namespace {
__attribute__((noinline, noipa, force_align_arg_pointer))
long double BorrowBraking(EngineRacer* engine, RacerBrakeArguments* incoming) {
    return engine->BrakingTorque(*incoming);
}
}  // namespace

__attribute__((naked, noipa))
long double NFS_THISCALL EngineRacer::BrakingTorqueEntry(
        EngineRacer*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $8" : : "i"(&BorrowBraking) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a0910, nfs::car::EngineRacer::BrakingTorqueEntry);
NFS_DIAGNOSTIC_CODE(0x006a0910, nfs::car::EngineRacer::BrakingTorqueEntry);
