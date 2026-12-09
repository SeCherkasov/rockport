#include "game/net/transport/network_md5_state.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
namespace {
using AliasedWord = unsigned __attribute__((may_alias));
inline volatile unsigned& Word(unsigned address) {
    return *reinterpret_cast<volatile AliasedWord*>(address);
}
inline volatile unsigned char& Byte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
inline unsigned Rotate(unsigned word, unsigned bits) {
    return (word << bits) | (word >> (32u - bits));
}
inline void Copy(unsigned destination, unsigned source, unsigned count) {
    unsigned words = count >> 2;
    unsigned tail = count & 3u;
    asm volatile("rep movsl" : "+D"(destination), "+S"(source), "+c"(words) :: "memory");
    asm volatile("rep movsb" : "+D"(destination), "+S"(source), "+c"(tail) :: "memory");
}
const unsigned kT[64] = {
    0xd76aa478u, 0xe8c7b756u, 0x242070dbu, 0xc1bdceeeu,
    0xf57c0fafu, 0x4787c62au, 0xa8304613u, 0xfd469501u,
    0x698098d8u, 0x8b44f7afu, 0xffff5bb1u, 0x895cd7beu,
    0x6b901122u, 0xfd987193u, 0xa679438eu, 0x49b40821u,
    0xf61e2562u, 0xc040b340u, 0x265e5a51u, 0xe9b6c7aau,
    0xd62f105du, 0x02441453u, 0xd8a1e681u, 0xe7d3fbc8u,
    0x21e1cde6u, 0xc33707d6u, 0xf4d50d87u, 0x455a14edu,
    0xa9e3e905u, 0xfcefa3f8u, 0x676f02d9u, 0x8d2a4c8au,
    0xfffa3942u, 0x8771f681u, 0x6d9d6122u, 0xfde5380cu,
    0xa4beea44u, 0x4bdecfa9u, 0xf6bb4b60u, 0xbebfbc70u,
    0x289b7ec6u, 0xeaa127fau, 0xd4ef3085u, 0x04881d05u,
    0xd9d4d039u, 0xe6db99e5u, 0x1fa27cf8u, 0xc4ac5665u,
    0xf4292244u, 0x432aff97u, 0xab9423a7u, 0xfc93a039u,
    0x655b59c3u, 0x8f0ccc92u, 0xffeff47du, 0x85845dd1u,
    0x6fa87e4fu, 0xfe2ce6e0u, 0xa3014314u, 0x4e0811a1u,
    0xf7537e82u, 0xbd3af235u, 0x2ad7d2bbu, 0xeb86d391u,
};

const int kShift[64] = {
    7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22,
    5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20,
    4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23,
    6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21,
};

}  // namespace

unsigned NetworkMd5State::Reset(void* context) {
    const unsigned state = reinterpret_cast<unsigned>(context);
    Word(state + 0x48u) = 0;
    Word(state + 0x4cu) = 0x67452301u;
    Word(state + 0x50u) = 0xefcdab89u;
    Word(state + 0x54u) = 0x98badcfeu;
    Word(state + 0x58u) = 0x10325476u;
    return state;
}
unsigned NetworkMd5State::CompressBorrowed(unsigned block, const volatile unsigned* cells) {
    unsigned schedule[16];
    for (int index = 15; index >= 0; --index) {
        const unsigned at = block + static_cast<unsigned>(index) * 4u;
        const unsigned fourth = Byte(at + 3u);
        const unsigned third = Byte(at + 2u);
        const unsigned second = Byte(at + 1u);
        const unsigned first = Byte(at);
        schedule[index] = (fourth << 24) | (third << 16) | (second << 8) | first;
    }
    const unsigned initial = cells[0];
    unsigned d = Word(initial + 0x58u);
    unsigned c = Word(initial + 0x54u);
    unsigned b = Word(initial + 0x50u);
    unsigned a = Word(initial + 0x4cu);
    for (unsigned index = 0; index < 63; ++index) {
        unsigned mixed;
        unsigned at;
        if (index < 16) { mixed = (b & c) | (~b & d); at = index; }
        else if (index < 32) { mixed = (b & d) | (c & ~d); at = (5u * index + 1u) & 15u; }
        else if (index < 48) { mixed = b ^ c ^ d; at = (3u * index + 5u) & 15u; }
        else { mixed = c ^ (b | ~d); at = (7u * index) & 15u; }
        const unsigned next = b + Rotate(a + mixed + schedule[at] + kT[index], kShift[index]);
        a = d; d = c; c = b; b = next;
    }
    const unsigned pending = a + (c ^ (b | ~d)) + schedule[9];
    const unsigned firstState = cells[0];
    const unsigned first = Word(firstState + 0x4cu) + d;
    const unsigned state = cells[0];
    const unsigned oldSecond = Word(state + 0x50u);
    Word(state + 0x4cu) = first;
    Word(state + 0x50u) = oldSecond + Rotate(pending + kT[63], 21) + b;
    const unsigned third = Word(state + 0x54u) + b;
    Word(state + 0x54u) = third;
    const unsigned fourth = Word(state + 0x58u) + c;
    Word(state + 0x58u) = fourth;
    return state;
}
unsigned NetworkMd5State::Compress(void* context, const void* block) {
    volatile unsigned cell = reinterpret_cast<unsigned>(context);
    return CompressBorrowed(reinterpret_cast<unsigned>(block), &cell);
}
unsigned NetworkMd5State::AppendBorrowed(const volatile unsigned* cells) {
    unsigned remaining = cells[2];
    unsigned source = cells[1];
    if (static_cast<int>(remaining) < 0) {
        unsigned char next = Byte(source);
        remaining = 0;
        while (next != 0) {
            next = Byte(source + remaining + 1u);
            ++remaining;
        }
    }
    const unsigned state = cells[0];
    const unsigned total = Word(state + 0x48u);
    const unsigned held = total & 0x3fu;
    unsigned reply = total + remaining;
    Word(state + 0x48u) = reply;
    if (held != 0) {
        const unsigned room = 0x40u - held;
        if (static_cast<int>(remaining) < static_cast<int>(room)) {
            Copy(state + held, source, remaining);
            return remaining;
        }
        Copy(state + held, source, room);
        source = cells[1] + room;
        remaining -= room;
        reply = Compress(reinterpret_cast<void*>(state), reinterpret_cast<const void*>(state));
    }
    if (static_cast<int>(remaining) >= 0x40) {
        unsigned blocks = remaining >> 6;
        remaining -= blocks << 6;
        do {
            reply = Compress(reinterpret_cast<void*>(state), reinterpret_cast<const void*>(source));
            source += 0x40u;
            --blocks;
        } while (blocks != 0);
    }
    if (static_cast<int>(remaining) > 0) {
        Copy(state, source, remaining);
        reply = remaining;
    }
    return reply;
}
unsigned NetworkMd5State::Append(void* context, const void* data, int length) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(context), reinterpret_cast<unsigned>(data),
        static_cast<unsigned>(length)};
    return AppendBorrowed(cells);
}
unsigned NetworkMd5State::FinishBorrowed(const volatile unsigned* cells) {
    const unsigned state = cells[0];
    unsigned at = Word(state + 0x48u) & 0x3fu;
    Byte(state + at) = 0x80;
    ++at;
    unsigned out = cells[1];
    if (at > 0x38u) {
        for (unsigned index = 0; index < 8; ++index) Byte(state + at + index) = 0;
        Compress(reinterpret_cast<void*>(state), reinterpret_cast<const void*>(state));
        at = 0;
    }
    Byte(state + at) = 0;
    Byte(state + at + 1u) = 0;
    Byte(state + at + 2u) = 0;
    at = (at + 3u) >> 2;
    do { Word(state + at * 4u) = 0; ++at; } while (at < 0x10u);
    const unsigned low = Byte(state + 0x48u);
    Byte(state + 0x38u) = static_cast<unsigned char>(low << 3);
    const unsigned bytes = Word(state + 0x48u);
    Byte(state + 0x39u) = static_cast<unsigned char>(bytes >> 5);
    Byte(state + 0x3bu) = static_cast<unsigned char>(bytes >> 21);
    Byte(state + 0x3au) = static_cast<unsigned char>(bytes >> 13);
    Byte(state + 0x3cu) = static_cast<unsigned char>(bytes >> 29);
    Compress(reinterpret_cast<void*>(state), reinterpret_cast<const void*>(state));
    const int width = static_cast<int>(cells[2]);
    const unsigned digits = Word(NFS_AT(data_0090D4CC));
    unsigned word = 0;
    for (int index = 0; index < 16; ++index) {
        if ((index & 3) == 0) word = Word(state + 0x4cu + static_cast<unsigned>(index >> 2) * 4u);
        if (width >= 0x21) {
            const unsigned char high = Byte(digits + ((word >> 4) & 15u));
            Byte(out) = high; ++out;
            const unsigned char lowDigit = Byte(digits + (word & 15u));
            Byte(out) = lowDigit; ++out;
        } else if (index < width) { Byte(out) = static_cast<unsigned char>(word); ++out; }
        word >>= 8;
    }
    if (width >= 0x21) Byte(out) = 0;
    return 16;
}
unsigned NetworkMd5State::Finish(void* context, void* out, int width) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(context), reinterpret_cast<unsigned>(out),
        static_cast<unsigned>(width)};
    return FinishBorrowed(cells);
}
unsigned NetworkMd5State::CompressNative() {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&NetworkMd5State::CompressBorrowed) : "memory", "cc");
}
unsigned NetworkMd5State::AppendNative([[maybe_unused]] void* context,
        [[maybe_unused]] const void* data, [[maybe_unused]] int length) {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&NetworkMd5State::AppendBorrowed) : "memory", "cc");
}
unsigned NetworkMd5State::FinishNative([[maybe_unused]] void* context,
        [[maybe_unused]] void* out, [[maybe_unused]] int width) {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&NetworkMd5State::FinishBorrowed) : "memory", "cc");
}
// One-shot digest, native0x00858BE0: cdecl3/void; output stays caller-owned.
void NetworkMd5State::Digest(const void* bytes, int count, void* into) {
    unsigned char state[0x5c];
    ::nfs::net::NetworkMd5State::Reset(state);
    ::nfs::net::NetworkMd5State::Append(state, bytes, count);
    ::nfs::net::NetworkMd5State::Finish(state, into, 0x10);
}

}  // namespace nfs::net
NFS_BIND_CODE(0x00856510, nfs::net::NetworkMd5State::CompressNative);
NFS_DIAGNOSTIC_CODE(0x00856510, nfs::net::NetworkMd5State::CompressNative);
NFS_BIND_CODE(0x00856d90, nfs::net::NetworkMd5State::Reset);
NFS_DIAGNOSTIC_CODE(0x00856d90, nfs::net::NetworkMd5State::Reset);
NFS_BIND_CODE(0x00856dc0, nfs::net::NetworkMd5State::AppendNative);
NFS_DIAGNOSTIC_CODE(0x00856dc0, nfs::net::NetworkMd5State::AppendNative);
NFS_BIND_CODE(0x00856e70, nfs::net::NetworkMd5State::FinishNative);
NFS_DIAGNOSTIC_CODE(0x00856e70, nfs::net::NetworkMd5State::FinishNative);

NFS_BIND_CODE(0x00858BE0, nfs::net::NetworkMd5State::Digest);
NFS_DIAGNOSTIC_CODE(0x00858BE0, nfs::net::NetworkMd5State::Digest);
