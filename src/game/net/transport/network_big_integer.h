#pragma once

namespace nfs::net {

// Borrowed, most-significant-first 16-bit limb ranges. No storage ownership.
// Native register forms stay explicit because their public bindings use them.
class NetworkBigInteger final {
public:
    // EAX=count, EDX=left, ECX=right, S4=out; full carry EAX, RET0.
    static int __attribute__((regparm(3))) Add(int count,
        const unsigned short* left, const unsigned short* right, unsigned short* out)
        __attribute__((noipa, force_align_arg_pointer));
    // EAX=subtrahend, EDX=minuend, ECX=count, S4=out; full borrow EAX, RET0.
    static int __attribute__((regparm(3))) Subtract(const unsigned short* right,
        const unsigned short* left, int count, unsigned short* out)
        __attribute__((noipa, force_align_arg_pointer));
    // Five cdecl words, RET0/void. Writes the original modular product/remainder.
    static void MultiplyModulo(void* out, int words, const unsigned short* bits,
        const void* addend, const void* divisor)
        __attribute__((noipa, force_align_arg_pointer));
    // EAX=bytes, EDX=out, ECX=room, S4=input; full required-limb count, RET0.
    static int __attribute__((regparm(3))) PackBytes(int count,
        unsigned short* out, int room, const unsigned char* bytes)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::net
