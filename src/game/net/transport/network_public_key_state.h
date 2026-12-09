#pragma once
#include <cstddef>

namespace nfs::net {
struct __attribute__((packed, may_alias)) NetworkPublicKeyState {
    volatile unsigned char block[0x400];
    volatile unsigned modulus_length;
    volatile unsigned char modulus[0x84];
    volatile unsigned exponent_length;
    volatile unsigned char exponent[4];

    // Native858C80: EAX unused, EDX=signature bytes, ECX=digest size;
    // authority/signature/output are three caller-cleaned stack words.
    // All storage is borrowed; output receives the existing suffix only.
    static void __attribute__((regparm(3))) OpenSignature(unsigned unused,
        unsigned length, unsigned size, unsigned char* authority,
        const unsigned char* signature, unsigned char* output)
        __attribute__((noipa, force_align_arg_pointer));

    static unsigned SetKey(void*, const void*, unsigned, const void*, unsigned)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned Pad(void*, const void*, int) __attribute__((force_align_arg_pointer, noipa));
    static unsigned Run(void*) __attribute__((force_align_arg_pointer, noipa));
    static unsigned Power(unsigned, void*, const void*, const void*, int, const void*)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned SetKeyBorrowed(const volatile unsigned*)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned PadBorrowed(const volatile unsigned*)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned PowerBorrowed(unsigned, const volatile unsigned*)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned SetKeyNative(void*, const void*, unsigned, const void*, unsigned)
        __attribute__((naked));
    static unsigned PadNative(void*, const void*, int) __attribute__((naked));
    static unsigned PowerNative() __attribute__((naked));
};
static_assert(offsetof(NetworkPublicKeyState, modulus_length) == 0x400);
static_assert(offsetof(NetworkPublicKeyState, modulus) == 0x404);
static_assert(offsetof(NetworkPublicKeyState, exponent_length) == 0x488);
static_assert(offsetof(NetworkPublicKeyState, exponent) == 0x48c);
static_assert(sizeof(NetworkPublicKeyState) == 0x490);
}  // namespace nfs::net
