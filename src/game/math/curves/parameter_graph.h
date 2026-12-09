#include "game/math/calculation.h"
#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::math {
struct __attribute__((may_alias)) ParameterGraphPoint {
    float place;
    float value;
};
struct __attribute__((may_alias)) GraphArguments {
    float* volatile result;
    volatile unsigned placeBits;
};

// Borrowed place/value records; the signed count is not a capacity check.
struct __attribute__((may_alias)) ParameterGraph {
    const ParameterGraphPoint* volatile points;
    volatile int count;

    void Evaluate(GraphArguments& incoming) const;

private:
    static const float* Word(const ParameterGraphPoint* points,
                             unsigned index, unsigned offset);
    static unsigned Compare(const volatile unsigned& placeBits,
                            const float* bound);
    static float BlendFraction(const volatile unsigned& placeBits,
                               const float* first, const float* next);
    static void CopyValue(GraphArguments& incoming, const float* value);
};
static_assert(sizeof(ParameterGraphPoint) == 8);
#if !defined(__x86_64__)
static_assert(sizeof(ParameterGraphPoint) == 8);
static_assert(sizeof(ParameterGraph) == 8);
static_assert(offsetof(ParameterGraph, count) == 4);
static_assert(sizeof(GraphArguments) == 8);
#else
static_assert(sizeof(ParameterGraph) == 0x10);
static_assert(offsetof(ParameterGraph, count) == 0x08);
static_assert(sizeof(GraphArguments) == 0x10);
#endif

__attribute__((noipa)) void NFS_THISCALL EvaluateParameterGraph(
    const ParameterGraph*, float* result, float place);
__attribute__((noipa)) ::nfs::math::Calculation NFS_THISCALL SampleParameterGraph(
    const ParameterGraph*, unsigned placeBits);
} // namespace nfs::math
