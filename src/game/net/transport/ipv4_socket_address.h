#pragma once
#include <cstddef>
#include <cstdint>
namespace nfs::net {
struct AddressFieldsArguments;
struct AddressFillArguments;
// AF_INET's sixteen-byte address and its native text conversion rules.
struct __attribute__((may_alias)) IPv4SocketAddress {
    unsigned short family;
    unsigned char port[2];
    unsigned char host[4];
    unsigned char spare[8];
    // Compare family first, then six IPv4 bytes or fourteen other-family bytes.
    __attribute__((noipa, force_align_arg_pointer))
    static int Compare(const void* first, const void* second);
    // Native helper also accepts a negative count: compare the first string's
    // nonzero prefix, ignoring any suffix on the second string.
    __attribute__((noipa, force_align_arg_pointer))
    static int ComparePayload(const void* first, const void* second, int count);
    // The original socket boundary accepts raw addresses and distinct lengths.
    __attribute__((noipa, force_align_arg_pointer))
    static int ResolveLocalRoute(void* source, unsigned sourceSize,
                                 const void* destination, unsigned destinationSize);
    // Big-endian host word for the interface selected by the native route probe.
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    static unsigned LocalInterfaceHost();
    __attribute__((noipa, force_align_arg_pointer)) static int ParseQuad(void* out, const char* text);
    __attribute__((noipa, force_align_arg_pointer)) static char* Format(const void* source, char* buffer, int room);
    // Formats a big-endian host word into the shared native text buffer.
    __attribute__((noipa, force_align_arg_pointer)) static char* FormatHostWord(unsigned address);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned ParseWord(const char* text);
    __attribute__((naked)) static int ParseFields(void* address, void* first, void* second, const char* text);
    __attribute__((naked)) static int Fill(void* out, const char* text);
private:
    __attribute__((noipa, force_align_arg_pointer)) static int ParseFieldsBorrowed(AddressFieldsArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer)) static int FillBorrowed(AddressFillArguments* arguments);
};
static_assert(sizeof(IPv4SocketAddress) == 16 && offsetof(IPv4SocketAddress, host) == 4);
}  // namespace nfs::net
