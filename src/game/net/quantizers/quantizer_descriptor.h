#pragma once
#include <cstddef>
#include "game/math/calculation.h"

namespace nfs::net {

// 0x0078A550 initializes eleven records at owner+0x8B4 with stride 0x14C (0x00740FF0).
struct __attribute__((may_alias)) QuantizerDescriptor14C {
    unsigned char unk_000[0x12c];
    unsigned field_12c;
    unsigned field_130;
    unsigned field_134;
    unsigned field_138;
    unsigned field_13c;
    unsigned field_140;
    unsigned field_144;
    unsigned char field_148;
    unsigned char unk_149[3];

    void Initialize();

    unsigned DescribeByStep(const char* name, float low, float high, float step)
        __attribute__((force_align_arg_pointer, noipa));
    unsigned DescribeByBits(const char* name, float low, float high, unsigned bits)
        __attribute__((force_align_arg_pointer, noipa));
#if defined(__i386__)
    unsigned DescribeByStepBorrowed(volatile unsigned* incoming)
        __attribute__((force_align_arg_pointer, noipa));
    unsigned DescribeByBitsBorrowed(volatile unsigned* incoming)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned DescribeByStepNative(QuantizerDescriptor14C*, const char*,
        float, float, float) __attribute__((thiscall, naked, noipa));
    static unsigned DescribeByBitsNative(QuantizerDescriptor14C*, const char*,
        float, float, unsigned) __attribute__((thiscall, naked, noipa));
#else
    // Borrowed homes are low/high/step-or-bits. The name remains a native
    // pointer; numerical homes may overlap the descriptor, as on i686.
    unsigned DescribeByStepBorrowed(const char* name, volatile unsigned* homes);
    unsigned DescribeByBitsBorrowed(const char* name, volatile unsigned* homes);
    int Encode(float value) const;
    math::Calculation Decode(unsigned offset) const;
    math::Calculation Quantize(float value) const;
#endif
};
static_assert(offsetof(QuantizerDescriptor14C, field_12c) == 0x12c);
static_assert(offsetof(QuantizerDescriptor14C, field_130) == 0x130);
static_assert(offsetof(QuantizerDescriptor14C, field_134) == 0x134);
static_assert(offsetof(QuantizerDescriptor14C, field_138) == 0x138);
static_assert(offsetof(QuantizerDescriptor14C, field_13c) == 0x13c);
static_assert(offsetof(QuantizerDescriptor14C, field_140) == 0x140);
static_assert(offsetof(QuantizerDescriptor14C, field_144) == 0x144);
static_assert(offsetof(QuantizerDescriptor14C, field_148) == 0x148);
static_assert(offsetof(QuantizerDescriptor14C, unk_149) == 0x149);
static_assert(sizeof(QuantizerDescriptor14C) == 0x14c);
static_assert(alignof(QuantizerDescriptor14C) == 4);

}  // namespace nfs::net
