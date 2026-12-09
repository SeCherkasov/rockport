#include "game/net/transport/network_sha1_state.h"
#include "core/hook.h"
#include "core/original.h"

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
inline void Zero(unsigned destination, unsigned count) {
    unsigned words = count >> 2;
    unsigned tail = count & 3u;
    asm volatile("rep stosl" : "+D"(destination), "+c"(words) : "a"(0u) : "memory");
    asm volatile("rep stosb" : "+D"(destination), "+c"(tail) : "a"(0u) : "memory");
}
}  // namespace

unsigned NetworkSha1State::Reset(void* state) {
    const unsigned address = reinterpret_cast<unsigned>(state);
    Word(address) = 0;
    Word(address + 4u) = 0;
    Word(address + 8u) = 0x67452301u;
    Word(address + 0xcu) = 0xefcdab89u;
    Word(address + 0x10u) = 0x98badcfeu;
    Word(address + 0x14u) = 0x10325476u;
    Word(address + 0x18u) = 0xc3d2e1f0u;
    return address;
}
unsigned NetworkSha1State::CompressBorrowed(unsigned block, const volatile unsigned* cells) {
    const unsigned initial = cells[0];
    unsigned schedule[80];
    for (unsigned index = 0; index < 16; ++index) {
        const unsigned at = block + index * 4u;
        const unsigned third = Byte(at + 2u);
        const unsigned first = Byte(at);
        const unsigned second = Byte(at + 1u);
        const unsigned fourth = Byte(at + 3u);
        schedule[index] = (first << 24) | (second << 16) | (third << 8) | fourth;
    }
    for (unsigned index = 16; index < 80; ++index)
        schedule[index] = Rotate(schedule[index - 3] ^ schedule[index - 8] ^
            schedule[index - 16] ^ schedule[index - 14], 1);
    unsigned a = Word(initial + 8u);
    unsigned b = Word(initial + 0xcu);
    unsigned c = Word(initial + 0x10u);
    unsigned d = Word(initial + 0x14u);
    unsigned e = Word(initial + 0x18u);
    for (unsigned index = 0; index < 80; ++index) {
        unsigned mixed;
        unsigned constant;
        if (index < 20) {
            mixed = (b & c) | (~b & d);
            constant = 0x5a827999u;
        } else if (index < 40) {
            mixed = b ^ c ^ d;
            constant = 0x6ed9eba1u;
        } else if (index < 60) {
            mixed = (b & c) | ((b | c) & d);
            constant = 0x8f1bbcdcu;
        } else {
            mixed = b ^ c ^ d;
            constant = 0xca62c1d6u;
        }
        const unsigned stepped = Rotate(a, 5) + mixed + schedule[index] + e + constant;
        e = d;
        d = c;
        c = Rotate(b, 30);
        b = a;
        a = stepped;
    }
    const unsigned state = cells[0];
    const unsigned first = Word(state + 8u) + a;
    const unsigned second = Word(state + 0xcu) + b;
    const unsigned third = Word(state + 0x10u) + c;
    Word(state + 0x10u) = third;
    const unsigned fourth = Word(state + 0x14u) + d;
    Word(state + 0x14u) = fourth;
    const unsigned fifth = Word(state + 0x18u) + e;
    Word(state + 8u) = first;
    Word(state + 0xcu) = second;
    Word(state + 0x18u) = fifth;
    return fifth;
}
unsigned NetworkSha1State::Compress(void* state, const void* block) {
    volatile unsigned cell = reinterpret_cast<unsigned>(state);
    return CompressBorrowed(reinterpret_cast<unsigned>(block), &cell);
}
unsigned NetworkSha1State::AppendBorrowed(unsigned incoming, volatile unsigned* cells) {
    const unsigned state = cells[0];
    const unsigned held = Word(state + 4u);
    unsigned remaining = cells[2];
    unsigned reply = incoming;
    unsigned source;
    if (held != 0) {
        const unsigned room = 0x40u - held;
        cells[0] = room;
        const unsigned taken = room > remaining ? remaining : room;
        source = cells[1];
        Copy(state + held + 0x1cu, source, taken);
        source = cells[1];
        const unsigned freshRoom = cells[0];
        source += taken;
        remaining -= taken;
        reply = taken;
        if (taken == freshRoom) {
            Compress(reinterpret_cast<void*>(state), reinterpret_cast<const void*>(state + 0x1cu));
            reply = Word(state) + 0x40u;
            Word(state) = reply;
            Word(state + 4u) = 0;
        } else {
            const unsigned freshHeld = Word(state + 4u);
            Word(state + 4u) = freshHeld + taken;
        }
    } else {
        source = cells[1];
    }
    if (remaining >= 0x40u) {
        unsigned blocks = remaining >> 6;
        do {
            Compress(reinterpret_cast<void*>(state), reinterpret_cast<const void*>(source));
            reply = Word(state) + 0x40u;
            remaining -= 0x40u;
            source += 0x40u;
            --blocks;
            Word(state) = reply;
        } while (blocks != 0);
    }
    if (remaining != 0) {
        reply = Word(state + 4u);
        Copy(state + reply + 0x1cu, source, remaining);
        const unsigned freshHeld = Word(state + 4u);
        Word(state + 4u) = freshHeld + remaining;
    }
    return reply;
}
unsigned NetworkSha1State::Append(void* state, const void* bytes, unsigned length) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(state), reinterpret_cast<unsigned>(bytes), length};
    // The one-shot consumer discards EAX; the raw entry carries its incoming-EAX zero-work case.
    return AppendBorrowed(0, cells);
}
unsigned NetworkSha1State::WriteBorrowed(unsigned count, unsigned out, const volatile unsigned* cells) {
    const unsigned state = cells[0];
    const unsigned limit = count > 20u ? 20u : count;
    for (unsigned index = 0; index < limit; ++index) {
        const unsigned shift = (3u - (index & 3u)) * 8u;
        const unsigned word = Word(state + 8u + (index >> 2) * 4u);
        Byte(out + index) = static_cast<unsigned char>(word >> shift);
    }
    return limit;
}
unsigned NetworkSha1State::Write(void* state, void* out, unsigned count) {
    volatile unsigned cell = reinterpret_cast<unsigned>(state);
    return WriteBorrowed(count, reinterpret_cast<unsigned>(out), &cell);
}
unsigned NetworkSha1State::FinishBorrowed(const volatile unsigned* cells) {
    const unsigned state = cells[0];
    const unsigned held = Word(state + 4u);
    const unsigned total = Word(state);
    Word(state) = total + held;
    unsigned char mark = 0x80;
    if (0x40u - held < 9u) {
        Byte(state + held + 0x1cu) = mark;
        const unsigned next = Word(state + 4u) + 1u;
        if (next < 0x40u) Zero(state + next + 0x1cu, 0x40u - next);
        Compress(reinterpret_cast<void*>(state), reinterpret_cast<const void*>(state + 0x1cu));
        mark = 0;
        Word(state + 4u) = 0;
    }
    const unsigned freshHeld = Word(state + 4u);
    Byte(state + freshHeld + 0x1cu) = mark;
    const unsigned next = Word(state + 4u) + 1u;
    if (next < 0x38u) Zero(state + next + 0x1cu, 0x38u - next);
    const unsigned bytes = Word(state);
    Byte(state + 0x57u) = static_cast<unsigned char>(bytes >> 29);
    Byte(state + 0x58u) = static_cast<unsigned char>(bytes >> 21);
    const unsigned char low = Byte(state);
    Byte(state + 0x5au) = static_cast<unsigned char>(bytes >> 5);
    Byte(state + 0x54u) = 0;
    Byte(state + 0x55u) = 0;
    Byte(state + 0x56u) = 0;
    Byte(state + 0x59u) = static_cast<unsigned char>(bytes >> 13);
    Byte(state + 0x5bu) = static_cast<unsigned char>(low << 3);
    Compress(reinterpret_cast<void*>(state), reinterpret_cast<const void*>(state + 0x1cu));
    const unsigned count = cells[2];
    const unsigned out = cells[1];
    return Write(reinterpret_cast<void*>(state), reinterpret_cast<void*>(out), count);
}
unsigned NetworkSha1State::Finish(void* state, void* out, unsigned count) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(state), reinterpret_cast<unsigned>(out), count};
    return FinishBorrowed(cells);
}
unsigned NetworkSha1State::CompressNative() {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&NetworkSha1State::CompressBorrowed) : "memory", "cc");
}
unsigned NetworkSha1State::AppendNative([[maybe_unused]] void* state,
        [[maybe_unused]] const void* bytes, [[maybe_unused]] unsigned length) {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&NetworkSha1State::AppendBorrowed) : "memory", "cc");
}
unsigned NetworkSha1State::FinishNative([[maybe_unused]] void* state,
        [[maybe_unused]] void* out, [[maybe_unused]] unsigned count) {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&NetworkSha1State::FinishBorrowed) : "memory", "cc");
}
unsigned NetworkSha1State::WriteNative() {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [body] "i" (&NetworkSha1State::WriteBorrowed) : "memory", "cc");
}
// One-shot digest, native0x00858C30: cdecl3/void; output stays caller-owned.
void NetworkSha1State::Digest(const void* bytes, int count, void* into) {
    unsigned char state[0x5c];
    ::nfs::net::NetworkSha1State::Reset(state);
    ::nfs::net::NetworkSha1State::Append(state, bytes, static_cast<unsigned>(count));
    ::nfs::net::NetworkSha1State::Finish(state, into, 0x14);
}

}  // namespace nfs::net
NFS_BIND_CODE(0x0085af60, nfs::net::NetworkSha1State::WriteNative);
NFS_DIAGNOSTIC_CODE(0x0085af60, nfs::net::NetworkSha1State::WriteNative);
NFS_BIND_CODE(0x0085afb0, nfs::net::NetworkSha1State::CompressNative);
NFS_DIAGNOSTIC_CODE(0x0085afb0, nfs::net::NetworkSha1State::CompressNative);
NFS_BIND_CODE(0x0085b190, nfs::net::NetworkSha1State::Reset);
NFS_DIAGNOSTIC_CODE(0x0085b190, nfs::net::NetworkSha1State::Reset);
NFS_BIND_CODE(0x0085b1d0, nfs::net::NetworkSha1State::AppendNative);
NFS_DIAGNOSTIC_CODE(0x0085b1d0, nfs::net::NetworkSha1State::AppendNative);
NFS_BIND_CODE(0x0085b290, nfs::net::NetworkSha1State::FinishNative);
NFS_DIAGNOSTIC_CODE(0x0085b290, nfs::net::NetworkSha1State::FinishNative);

NFS_BIND_CODE(0x00858C30, nfs::net::NetworkSha1State::Digest);
NFS_DIAGNOSTIC_CODE(0x00858C30, nfs::net::NetworkSha1State::Digest);
