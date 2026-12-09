#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include <cstddef>

namespace nfs::sim {
struct SimulationRandom;
namespace detail {
math::Calculation RandomFloatRange(SimulationRandom*, const float*, unsigned*);
int RandomIntegerRange(SimulationRandom*, const int*);
math::Calculation RandomUnit(SimulationRandom*, unsigned*);
}
// The four-word state shared by simulation, pursuit and speech selection.
// Initialization sets only the multiplier; reset explicitly seeds the stream.
struct __attribute__((may_alias)) SimulationRandom {
    unsigned state;
    unsigned product;
    unsigned multiplier;
    unsigned draws;

    static SimulationRandom* Initialize(void* storage);
    static SimulationRandom& Shared();
    // Shared-stream point in the XZ unit disc; original output word stays late.
    static float* DrawDiscPoint(float*) __attribute__((noipa));
#if defined(__i386__)
    static float* DrawDiscPointEntry(float*) __attribute__((naked, noipa));
#endif
    void Reset();
    unsigned Next();
    math::Calculation Unit();
    math::Calculation FloatRange(float range);
    int IntegerRange(int range);

private:
    static float* DrawDiscPointIncoming(volatile unsigned*, float* const volatile*)
        __attribute__((noipa, force_align_arg_pointer));
    math::Calculation UnitResult(unsigned& drawn);
    math::Calculation FloatRangeArgument(const float& range, unsigned* drawn = nullptr);
    int IntegerRangeArgument(const int& range);
    friend math::Calculation detail::RandomFloatRange(SimulationRandom*, const float*, unsigned*);
    friend math::Calculation detail::RandomUnit(SimulationRandom*, unsigned*);
    friend int detail::RandomIntegerRange(SimulationRandom*, const int*);
};
static_assert(sizeof(SimulationRandom) == 0x10);
static_assert(offsetof(SimulationRandom, product) == 4);
static_assert(offsetof(SimulationRandom, multiplier) == 8);
static_assert(offsetof(SimulationRandom, draws) == 0xc);
}  // namespace nfs::sim
