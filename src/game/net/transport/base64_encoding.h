#pragma once

namespace nfs::net {
struct Base64Encoding {
    static unsigned Encode(const void* source, unsigned length, void* destination,
                           unsigned capacity, unsigned char terminate)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned EncodeBorrowed(const volatile unsigned* cells, unsigned scratch)
        __attribute__((force_align_arg_pointer, noipa));
    static unsigned EncodeNative(const void*, unsigned, void*, unsigned, unsigned char)
        __attribute__((naked));
};
}  // namespace nfs::net
