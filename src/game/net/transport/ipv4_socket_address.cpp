#include "game/net/transport/ipv4_socket_address.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::net {
int IPv4SocketAddress::ComparePayload(const void* first, const void* second, int count) {
    const auto* left = static_cast<const volatile unsigned char*>(first);
    const auto* right = static_cast<const volatile unsigned char*>(second);
    if (count < 0) {
        unsigned char current = *left;
        while (current != 0) {
            if (current != *right) {
                const unsigned b = *right;
                const unsigned a = *left;
                return static_cast<int>(a) - static_cast<int>(b);
            }
            ++left;
            ++right;
            current = *left;
        }
        return 0;
    }
    while (count > 0) {
        const unsigned b = *right;
        const unsigned a = *left;
        const int difference = static_cast<int>(a) - static_cast<int>(b);
        if (difference != 0) return difference;
        ++left;
        ++right;
        --count;
    }
    return 0;
}

int IPv4SocketAddress::Compare(const void* first, const void* second) {
    const unsigned short a = *static_cast<const volatile unsigned short*>(first);
    const unsigned short b = *static_cast<const volatile unsigned short*>(second);
    if (a != b) return static_cast<int>(a) - static_cast<int>(b);
    return ComparePayload(static_cast<const unsigned char*>(first) + 2,
        static_cast<const unsigned char*>(second) + 2, a == 2u ? 6 : 14);
}

struct __attribute__((packed, may_alias)) AddressFieldsArguments {
    void* volatile address;
    void* volatile first;
    void* volatile second;
    const char* volatile text;
};
struct __attribute__((packed, may_alias)) AddressFillArguments {
    void* volatile out;
    const char* volatile text;
};
namespace {
struct __attribute__((packed, may_alias)) Word { volatile unsigned value; };
struct __attribute__((packed, may_alias)) Half { volatile unsigned short value; };
struct alignas(4) ParseScratch {
    unsigned char address[16];
    volatile unsigned cookie;
};
static_assert(sizeof(ParseScratch) == 20 && offsetof(ParseScratch, cookie) == 16);
struct alignas(4) LocalRouteScratch {
    IPv4SocketAddress destination;
    IPv4SocketAddress source;
    volatile unsigned cookie;
};
static_assert(offsetof(LocalRouteScratch, source) == 0x10);
static_assert(offsetof(LocalRouteScratch, cookie) == 0x20);
static_assert(sizeof(LocalRouteScratch) == 0x24);
volatile unsigned char* Bytes(void* p) { return static_cast<volatile unsigned char*>(p); }
const volatile signed char* Text(const char* p) { return reinterpret_cast<const volatile signed char*>(p); }
bool Digit(signed char c) { return c >= '0' && c <= '9'; }
volatile char* WriteOctet(volatile char* out, unsigned value) {
    if (value > 99u) {
        *out++ = static_cast<char>('0' + value / 100u);
        value %= 100u;
        *out++ = static_cast<char>('0' + value / 10u);
        value %= 10u;
    } else if (value > 9u) {
        *out++ = static_cast<char>('0' + value / 10u);
        value %= 10u;
    }
    *out++ = static_cast<char>('0' + value);
    return out;
}
unsigned Decimal(const volatile signed char*& here) {
    unsigned value = 0;
    signed char c = *here;
    while (Digit(c)) {
        value = value * 10u + static_cast<unsigned>(c & 15);
        ++here;
        c = *here;
    }
    return value;
}
}
// 84BB00/863160: probe the route, then compose the selected interface's host.
unsigned IPv4SocketAddress::LocalInterfaceHost() {
    LocalRouteScratch frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    ::nfs::FillBytes(&frame.destination, 0, sizeof frame.destination);
    ::nfs::FillBytes(&frame.source, 0, sizeof frame.source);
    frame.destination.family = 2;
    frame.destination.port[0] = 0;
    frame.destination.port[1] = 0x4f;
    frame.destination.host[0] = 0xc0;
    frame.destination.host[1] = 0xa8;
    frame.destination.host[2] = 1;
    frame.destination.host[3] = 1;
    ResolveLocalRoute(&frame.source, sizeof frame.source,
                      &frame.destination, sizeof frame.destination);
    // Native reads a DWORD first, then fresh bytes 6 and 7 of the answer.
    const unsigned first = reinterpret_cast<const Word*>(frame.source.host)->value;
    const auto* const host = static_cast<const volatile unsigned char*>(frame.source.host);
    const unsigned third = host[2];
    unsigned value = ((first & 0xffu) << 8) | ((first >> 8) & 0xffu);
    const unsigned fourth = host[3];
    value = ((value << 8) | third) << 8 | fourth;
    unsigned cookie = frame.cookie;
    // Keep the full host word in physical EAX across the accepted guard.
    asm volatile("call %P[guard]"
        : "+a"(value), "+c"(cookie)
        : [guard] "i" (&::nfs::runtime::StackCookie::CheckNative)
        : "edx", "memory", "cc");
    return value;
}
// 83F890: each digit reloads the output byte; failure clears 5,4,7,6.
int IPv4SocketAddress::ParseQuad(void* out, const char* text) {
    auto* const bytes = Bytes(out);
    auto* here = Text(text);
    for (unsigned index = 0; index != 4; ++index) {
        bytes[4 + index] = 0;
        signed char c = *here;
        while (Digit(c)) {
            const unsigned char old = bytes[4 + index];
            const unsigned char next = static_cast<unsigned char>(old * 10u + (c & 15));
            ++here;
            bytes[4 + index] = next;
            c = *here;
        }
        const signed char terminator = *here;
        if (terminator != (index == 3 ? 0 : '.')) {
            bytes[5] = 0;
            bytes[4] = 0;
            bytes[7] = 0;
            bytes[6] = 0;
            return -1;
        }
        ++here;
    }
    return 0;
}
// 83F910: read each source octet only after preceding output stores.
char* IPv4SocketAddress::Format(const void* source, char* buffer, int room) {
    if (room <= 0) return nullptr;
    if (room < 16) { *static_cast<volatile char*>(buffer) = 0; return nullptr; }
    const auto* bytes = static_cast<const volatile unsigned char*>(source);
    volatile char* out = buffer;
    out = WriteOctet(out, bytes[4]);
    *out++ = '.';
    out = WriteOctet(out, bytes[5]);
    *out++ = '.';
    out = WriteOctet(out, bytes[6]);
    *out++ = '.';
    out = WriteOctet(out, bytes[7]);
    *out = 0;
    return buffer;
}
// 83FAF0: only the four host octets are consumed by Format.
char* IPv4SocketAddress::FormatHostWord(unsigned address) {
    IPv4SocketAddress socket;
    socket.host[3] = static_cast<unsigned char>(address);
    socket.host[2] = static_cast<unsigned char>(address >> 8);
    socket.host[1] = static_cast<unsigned char>(address >> 16);
    socket.host[0] = static_cast<unsigned char>(address >> 24);
    char* const text = reinterpret_cast<char*>(NFS_AT(bss_009C3628, 4));
    Format(&socket, text, 0x14);
    return text;
}
// 83FB40: sixteen raw address bytes followed by the late-read saved cookie.
unsigned IPv4SocketAddress::ParseWord(const char* text) {
    ParseScratch frame;
    frame.cookie = ::nfs::runtime::ReadSecurityCookie();
    unsigned value = 0;
    if (ParseQuad(frame.address, text) == 0) {
        auto* const bytes = Bytes(frame.address);
        value = static_cast<unsigned>(bytes[4]) << 24;
        value |= static_cast<unsigned>(bytes[5]) << 16;
        value |= static_cast<unsigned>(bytes[6]) << 8;
        value |= bytes[7];
    }
    unsigned cookie = frame.cookie;
    // Native83FB8D/9D carries the result through Guard in physical EAX.
    asm volatile("call %P[guard]"
        : "+a"(value), "+c"(cookie)
        : [guard] "i" (&::nfs::runtime::StackCookie::CheckNative)
        : "edx", "memory", "cc");
    return value;
}
int IPv4SocketAddress::ParseFields(void*, void*, void*, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ParseFieldsBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}
// 83FBB0: argument pointers remain in their original, potentially aliased cells.
int IPv4SocketAddress::ParseFieldsBorrowed(AddressFieldsArguments* arguments) {
    auto* here = Text(arguments->text);
    signed char c = *here;
    while (c > 0 && c <= 0x20) { ++here; c = *here; }
    unsigned address = 0;
    for (;;) {
        c = *here;
        if (Digit(c)) {
            address += 9u * (address & 255u) + static_cast<unsigned>(c & 15);
            ++here;
        } else if (c == '.') { address <<= 8; ++here; }
        else break;
    }
    static_cast<Word*>(arguments->address)->value = address;
    int answer = address != 0 ? 1 : 0;
    c = *here;
    while (c != ':' && c != 0) { ++here; c = *here; }
    c = *here;
    unsigned first = 0;
    if (c == ':') { ++here; first = Decimal(here); answer |= 2; }
    void* const second = arguments->second;
    void* const firstOut = arguments->first;
    static_cast<Word*>(firstOut)->value = first;
    if (second == nullptr) return answer;
    unsigned last = 0;
    c = *here;
    if (c == ':') { ++here; last = Decimal(here); answer |= 4; }
    static_cast<Word*>(second)->value = last;
    return answer;
}
int IPv4SocketAddress::Fill(void*, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&FillBorrowed) : "eax", "ecx", "edx", "memory", "cc");
}
// 83FC90: the parsed address overwrites the caller's actual first word.
int IPv4SocketAddress::FillBorrowed(AddressFillArguments* arguments) {
    const char* const text = arguments->text;
    void* const out = arguments->out;
    auto* const bytes = Bytes(out);
    volatile unsigned port;
    reinterpret_cast<Half*>(static_cast<unsigned char*>(out) + 2)->value = 0;
    reinterpret_cast<Word*>(static_cast<unsigned char*>(out) + 4)->value = 0;
    reinterpret_cast<Word*>(static_cast<unsigned char*>(out) + 8)->value = 0;
    reinterpret_cast<Word*>(static_cast<unsigned char*>(out) + 12)->value = 0;
    reinterpret_cast<Half*>(static_cast<unsigned char*>(out))->value = 2;
    const int answer = ParseFields(arguments, const_cast<unsigned*>(&port), nullptr, text);
    const unsigned address = reinterpret_cast<Word*>(arguments)->value;
    bytes[7] = static_cast<unsigned char>(address);
    bytes[6] = static_cast<unsigned char>(address >> 8);
    bytes[5] = static_cast<unsigned char>(address >> 16);
    bytes[4] = static_cast<unsigned char>(address >> 24);
    const unsigned heldPort = port;
    bytes[2] = static_cast<unsigned char>(heldPort >> 8);
    bytes[3] = static_cast<unsigned char>(heldPort);
    return answer;
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0083f890, nfs::net::IPv4SocketAddress::ParseQuad);
NFS_DIAGNOSTIC_CODE(0x0083f890, nfs::net::IPv4SocketAddress::ParseQuad);
NFS_BIND_CODE(0x0083f910, nfs::net::IPv4SocketAddress::Format);
NFS_DIAGNOSTIC_CODE(0x0083f910, nfs::net::IPv4SocketAddress::Format);
NFS_BIND_CODE(0x0083faf0, nfs::net::IPv4SocketAddress::FormatHostWord);
NFS_DIAGNOSTIC_CODE(0x0083faf0, nfs::net::IPv4SocketAddress::FormatHostWord);
NFS_BIND_CODE(0x0083fb40, nfs::net::IPv4SocketAddress::ParseWord);
NFS_DIAGNOSTIC_CODE(0x0083fb40, nfs::net::IPv4SocketAddress::ParseWord);
NFS_BIND_CODE(0x0083fbb0, nfs::net::IPv4SocketAddress::ParseFields);
NFS_DIAGNOSTIC_CODE(0x0083fbb0, nfs::net::IPv4SocketAddress::ParseFields);
NFS_BIND_CODE(0x0083fc90, nfs::net::IPv4SocketAddress::Fill);
NFS_DIAGNOSTIC_CODE(0x0083fc90, nfs::net::IPv4SocketAddress::Fill);
NFS_BIND_CODE(0x00863160, nfs::net::IPv4SocketAddress::LocalInterfaceHost);
NFS_DIAGNOSTIC_CODE(0x00863160, nfs::net::IPv4SocketAddress::LocalInterfaceHost);
NFS_BIND_CODE(0x0084bb00, nfs::net::IPv4SocketAddress::LocalInterfaceHost);
NFS_DIAGNOSTIC_CODE(0x0084bb00, nfs::net::IPv4SocketAddress::LocalInterfaceHost);
NFS_BIND_CODE(0x0083f840, nfs::net::IPv4SocketAddress::Compare);
NFS_DIAGNOSTIC_CODE(0x0083f840, nfs::net::IPv4SocketAddress::Compare);
NFS_BIND_CODE(0x0084bba0, nfs::net::IPv4SocketAddress::ComparePayload);
NFS_DIAGNOSTIC_CODE(0x0084bba0, nfs::net::IPv4SocketAddress::ComparePayload);
