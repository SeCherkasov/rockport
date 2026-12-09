#pragma once
#include <cstddef>

namespace nfs::net {
struct __attribute__((packed, may_alias)) NetworkMd5State {
    volatile unsigned char block[0x40];
    unsigned char unk_40[8];
    volatile unsigned total;
    volatile unsigned words[4];

    // One-shot digest of the borrowed byte range into caller storage.
    static void Digest(const void* bytes, int count, void* into)
        __attribute__((force_align_arg_pointer, noipa));

    static unsigned Reset(void*) __attribute__((force_align_arg_pointer, noipa));
    static unsigned Compress(void*, const void*) __attribute__((force_align_arg_pointer, noipa));
    static unsigned Append(void*, const void*, int) __attribute__((force_align_arg_pointer, noipa));
    static unsigned Finish(void*, void*, int) __attribute__((force_align_arg_pointer, noipa));
    static unsigned CompressBorrowed(unsigned, const volatile unsigned*)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned AppendBorrowed(const volatile unsigned*)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned FinishBorrowed(const volatile unsigned*)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned CompressNative() __attribute__((naked));
    static unsigned AppendNative(void*, const void*, int) __attribute__((naked));
    static unsigned FinishNative(void*, void*, int) __attribute__((naked));
};
static_assert(offsetof(NetworkMd5State, total) == 0x48);
static_assert(offsetof(NetworkMd5State, words) == 0x4c);
static_assert(sizeof(NetworkMd5State) == 0x5c);
}  // namespace nfs::net
