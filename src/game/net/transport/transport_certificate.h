#pragma once

namespace nfs::net {

// Stateless operations over borrowed certificate storage and byte ranges.
// Read writes the existing 0x4C8-byte caller-owned certificate block; authority
// pointers and names remain borrowed. No allocation or lifetime is acquired.
class TransportCertificate final {
public:
    static int Read(void* connection, void* certificate,
        const unsigned char* bytes, int length)
        __attribute__((noipa, force_align_arg_pointer));
    static const unsigned char* ReadDerHeader(const unsigned char* cursor,
        const unsigned char* end, unsigned* tag, unsigned* length)
        __attribute__((noipa, force_align_arg_pointer));
    // The native boundary consumes EAX/EDI/ECX/ESI, no stack words; RET0.
    static const unsigned char* ReadHeaderNative(const unsigned char*,
        const unsigned char*, unsigned*, unsigned*) __attribute__((naked));
    // EAX=count, EDX=room, ECX=destination, original S4=source; RET0.
    // Returns the full signed count not copied. No direct caller was found.
    static int __attribute__((regparm(3))) CopyField(int count, int room,
        char* destination, const char* source)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::net
