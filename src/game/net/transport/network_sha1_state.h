#pragma once

#include <cstddef>

namespace nfs::net {

struct __attribute__((packed, may_alias)) NetworkSha1State {
    volatile unsigned total;
    volatile unsigned held;
    volatile unsigned words[5];
    volatile unsigned char block[0x40];

    // One-shot digest of the borrowed byte range into caller storage.
    static void Digest(const void* bytes, int count, void* into)
        __attribute__((force_align_arg_pointer, noipa));

    static unsigned Reset(void* state) __attribute__((force_align_arg_pointer, noipa));
    static unsigned Compress(void* state, const void* block)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned Append(void* state, const void* bytes, unsigned length)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned Finish(void* state, void* out, unsigned count)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned Write(void* state, void* out, unsigned count)
        __attribute__((force_align_arg_pointer, noipa));

    static unsigned CompressBorrowed(unsigned block, const volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned AppendBorrowed(unsigned incoming, volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned FinishBorrowed(const volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned WriteBorrowed(unsigned count, unsigned out, const volatile unsigned* cells)
        __attribute__((force_align_arg_pointer, noipa));

    static unsigned CompressNative() __attribute__((naked));
    static unsigned AppendNative(void*, const void*, unsigned) __attribute__((naked));
    static unsigned FinishNative(void*, void*, unsigned) __attribute__((naked));
    static unsigned WriteNative() __attribute__((naked));
};
static_assert(offsetof(NetworkSha1State, total) == 0);
static_assert(offsetof(NetworkSha1State, held) == 4);
static_assert(offsetof(NetworkSha1State, words) == 8);
static_assert(offsetof(NetworkSha1State, block) == 0x1c);
static_assert(sizeof(NetworkSha1State) == 0x5c);

}  // namespace nfs::net
