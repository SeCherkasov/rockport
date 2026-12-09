#pragma once
#include <cstddef>

namespace nfs::net {

// Integer slots at owner+0x11C/0x260/... have stride 0x144 (0x00734D80).
// The byte flag at 0x140 differs from the floating descriptor's 0x148.
struct __attribute__((may_alias)) IntQuantizerDescriptor144 {
    unsigned char unk_000[0x12c];
    volatile unsigned bit_count_12c;
    volatile unsigned low_130;
    volatile unsigned high_134;
    volatile unsigned above_138;
    volatile unsigned below_13c;
    volatile unsigned char described_140;
    unsigned char unk_141[3];

    void Initialize();
    unsigned Describe(const char* name, int low, int high)
        __attribute__((force_align_arg_pointer, noipa));
    int Encode(int value) const __attribute__((force_align_arg_pointer, noipa));
    int Decode(unsigned offset) const __attribute__((force_align_arg_pointer, noipa));

    static unsigned DescribeBorrowed(IntQuantizerDescriptor144* self,
        const volatile unsigned* incoming)
        __attribute__((force_align_arg_pointer, noipa));
    static int EncodeBorrowed(const IntQuantizerDescriptor144* self,
        const volatile unsigned* incoming)
        __attribute__((force_align_arg_pointer, noipa));
    static int DecodeBorrowed(const IntQuantizerDescriptor144* self,
        const volatile unsigned* incoming)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned DescribeNative(IntQuantizerDescriptor144*, const char*, int, int)
        __attribute__((thiscall, naked, noipa));
    static int EncodeNative(const IntQuantizerDescriptor144*, int)
        __attribute__((thiscall, naked, noipa));
    static int DecodeNative(const IntQuantizerDescriptor144*, unsigned)
        __attribute__((thiscall, naked, noipa));
};
static_assert(offsetof(IntQuantizerDescriptor144, bit_count_12c) == 0x12c);
static_assert(offsetof(IntQuantizerDescriptor144, low_130) == 0x130);
static_assert(offsetof(IntQuantizerDescriptor144, high_134) == 0x134);
static_assert(offsetof(IntQuantizerDescriptor144, above_138) == 0x138);
static_assert(offsetof(IntQuantizerDescriptor144, below_13c) == 0x13c);
static_assert(offsetof(IntQuantizerDescriptor144, described_140) == 0x140);
static_assert(sizeof(IntQuantizerDescriptor144) == 0x144);

}  // namespace nfs::net
