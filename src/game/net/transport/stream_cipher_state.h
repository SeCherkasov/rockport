#pragma once

#include <cstddef>

namespace nfs::net {

struct __attribute__((packed, may_alias)) StreamCipherState {
    volatile unsigned char permutation[0x100];
    volatile unsigned char first;
    volatile unsigned char second;

    // Native entropy pool update, cdecl3/void. The existing stack-word sampling
    // and cipher-native call packets are intentionally kept in the raw body.
    static void StirEntropy(void* buffer, int length, void* key) __attribute__((naked));

    static unsigned Schedule(void* state, const void* key, int length, int rounds)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned Transform(void* state, void* data, int length)
        __attribute__((force_align_arg_pointer, noipa));

    static unsigned ScheduleBorrowed(volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned TransformBorrowed(volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned ScheduleNative(void*, const void*, int, int) __attribute__((naked));
    static unsigned TransformNative(void*, void*, int) __attribute__((naked));
};
static_assert(offsetof(StreamCipherState, first) == 0x100);
static_assert(offsetof(StreamCipherState, second) == 0x101);
static_assert(sizeof(StreamCipherState) == 0x102);

}  // namespace nfs::net
