#include "game/net/transport/network_big_integer.h"
#include "game/net/transport/network_public_key_state.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::time { unsigned TickCount(); }
namespace nfs::net {
namespace {
using AliasedWord = unsigned __attribute__((may_alias));
inline volatile unsigned& Word(unsigned address) {
    return *reinterpret_cast<volatile AliasedWord*>(address);
}
inline unsigned ReadByte(unsigned address) {
    unsigned value;
    asm volatile("movzbl (%1),%0" : "=r"(value) : "r"(address) : "memory");
    return value;
}
inline void WriteByte(unsigned address, unsigned value) {
    *reinterpret_cast<volatile unsigned char*>(address) = static_cast<unsigned char>(value);
}
inline void WriteHalf(unsigned address, unsigned value) {
    asm volatile("movw %w1,(%0)" :: "r"(address), "r"(value) : "memory");
}
inline void Copy(unsigned destination, unsigned source, unsigned count) {
    unsigned words = count >> 2;
    unsigned tail = count & 3u;
    asm volatile("rep movsl" : "+D"(destination), "+S"(source), "+c"(words) :: "memory");
    asm volatile("rep movsb" : "+D"(destination), "+S"(source), "+c"(tail) :: "memory");
}
struct alignas(8) PowerScratch {
    unsigned char prefix[0x10];
    unsigned char result[0x200];
    unsigned char divisor[0x200];
    unsigned char base[0x200];
    unsigned char unk_610[4];
    volatile unsigned cookie;
};
static_assert(offsetof(PowerScratch, result) == 0x10);
static_assert(offsetof(PowerScratch, divisor) == 0x210);
static_assert(offsetof(PowerScratch, base) == 0x410);
static_assert(offsetof(PowerScratch, cookie) == 0x614);
void Product(unsigned out, int words, unsigned bits, unsigned addend, unsigned divisor) {
    NetworkBigInteger::MultiplyModulo(reinterpret_cast<void*>(out), words,
        reinterpret_cast<const unsigned short*>(bits), reinterpret_cast<const void*>(addend),
        reinterpret_cast<const void*>(divisor));
}
}  // namespace

unsigned NetworkPublicKeyState::SetKeyBorrowed(const volatile unsigned* cells) {
    const unsigned state = cells[0];
    const unsigned modulusLength = cells[2];
    const unsigned exponentLength = cells[4];
    Word(state + 0x400u) = modulusLength;
    const unsigned modulus = cells[1];
    Word(state + 0x488u) = exponentLength;
    Copy(state + 0x404u, modulus, modulusLength);
    const unsigned exponent = cells[3];
    Copy(state + 0x48cu, exponent, exponentLength);
    return exponentLength;
}
unsigned NetworkPublicKeyState::SetKey(void* state, const void* modulus, unsigned modulusLength,
                                       const void* exponent, unsigned exponentLength) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(state), reinterpret_cast<unsigned>(modulus),
        modulusLength, reinterpret_cast<unsigned>(exponent), exponentLength};
    return SetKeyBorrowed(cells);
}
unsigned NetworkPublicKeyState::PadBorrowed(const volatile unsigned* cells) {
    unsigned seed = ::nfs::time::TickCount();
    const unsigned state = cells[0];
    unsigned count = Word(state + 0x400u);
    unsigned index = 0;
    if (static_cast<int>(count) > 0) {
        do {
            WriteByte(state + index, (seed & (1u << (index & 31u))) != 0 ? 1u : 0u);
            count = Word(state + 0x400u);
            ++index;
        } while (static_cast<int>(index) < static_cast<int>(count));
    }
    count = Word(state + 0x400u);
    index = 0;
    if (static_cast<int>(count) > 0) {
        do {
            unsigned value = ReadByte(state + index);
            do {
                seed = (seed + 1u) * 0x10dcdu;
                value = (value ^ seed) & 0xffu;
            } while (value == 0);
            WriteByte(state + index, value);
            count = Word(state + 0x400u);
            ++index;
        } while (static_cast<int>(index) < static_cast<int>(count));
    }
    const unsigned total = Word(state + 0x400u);
    const unsigned length = cells[2];
    const unsigned source = cells[1];
    const unsigned start = total - length;
    WriteByte(state, 0);
    WriteByte(state + 1u, 2);
    WriteByte(state + start - 1u, 0);
    Copy(state + start, source, length);
    return start;
}
unsigned NetworkPublicKeyState::Pad(void* state, const void* data, int length) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(state), reinterpret_cast<unsigned>(data),
        static_cast<unsigned>(length)};
    return PadBorrowed(cells);
}
unsigned NetworkPublicKeyState::PowerBorrowed(unsigned exponentBytes, const volatile unsigned* cells) {
    PowerScratch scratch;
    scratch.cookie = runtime::StackCookie::Capture();
    const unsigned length = cells[3];
    const unsigned modulus = cells[2];
    const unsigned result = reinterpret_cast<unsigned>(scratch.result);
    const unsigned divisor = reinterpret_cast<unsigned>(scratch.divisor);
    const unsigned base = reinterpret_cast<unsigned>(scratch.base);
    const int words = NetworkBigInteger::PackBytes(static_cast<int>(length), reinterpret_cast<unsigned short*>(divisor), -1,
        reinterpret_cast<const unsigned char*>(modulus));
    const unsigned data = cells[1];
    NetworkBigInteger::PackBytes(static_cast<int>(length), reinterpret_cast<unsigned short*>(base), -1,
        reinterpret_cast<const unsigned char*>(data));
    unsigned exponent = 0;
    if (static_cast<int>(exponentBytes) > 0) {
        unsigned index = 0;
        do {
            const unsigned from = cells[4];
            const unsigned next = ReadByte(from + index);
            exponent = (exponent << 8) | next;
            ++index;
        } while (static_cast<int>(index) < static_cast<int>(exponentBytes));
    }
    if (exponent == 3u) {
        Product(result, words, base, base, divisor);
        Product(result, words, result, base, divisor);
    } else if (exponent == 0x11u || exponent == 0x10001u) {
        Product(result, words, base, base, divisor);
        const unsigned repeats = exponent == 0x11u ? 3u : 15u;
        for (unsigned index = 0; index < repeats; ++index)
            Product(result, words, result, result, divisor);
        Product(result, words, result, base, divisor);
    } else {
        unsigned destination = result;
        unsigned count = 0x80;
        asm volatile("rep stosl" : "+D"(destination), "+c"(count) : "a"(0u) : "memory");
        WriteHalf(result + static_cast<unsigned>(words) * 2u - 2u, 1);
        while (exponent != 0) {
            if ((exponent & 1u) != 0) Product(result, words, result, base, divisor);
            Product(base, words, base, base, divisor);
            exponent >>= 1;
        }
    }
    const unsigned freshLength = cells[3];
    unsigned out = cells[0];
    int remaining = static_cast<int>(freshLength) / 2;
    unsigned from = result + (static_cast<unsigned>(words) - static_cast<unsigned>(remaining)) * 2u;
    unsigned reply = static_cast<unsigned>(remaining);
    if (remaining > 0) {
        do {
            const unsigned high = ReadByte(from + 1u);
            WriteByte(out, high);
            const unsigned low = ReadByte(from);
            ++out;
            WriteByte(out, low);
            ++out;
            from += 2u;
            --remaining;
        } while (remaining != 0);
        reply = 0;
    }
    const unsigned cookie = scratch.cookie;
    return runtime::StackCookie::PreserveReply(cookie, reply);
}
unsigned NetworkPublicKeyState::Power(unsigned exponentBytes, void* out, const void* data,
                                      const void* modulus, int length, const void* exponent) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(out), reinterpret_cast<unsigned>(data),
        reinterpret_cast<unsigned>(modulus), static_cast<unsigned>(length),
        reinterpret_cast<unsigned>(exponent)};
    return PowerBorrowed(exponentBytes, cells);
}
unsigned NetworkPublicKeyState::Run(void* context) {
    const unsigned state = reinterpret_cast<unsigned>(context);
    const unsigned length = Word(state + 0x400u);
    const unsigned exponentLength = Word(state + 0x488u);
    return Power(exponentLength, context, context, reinterpret_cast<const void*>(state + 0x404u),
        static_cast<int>(length), reinterpret_cast<const void*>(state + 0x48cu));
}
unsigned NetworkPublicKeyState::SetKeyNative([[maybe_unused]] void* context,
        [[maybe_unused]] const void* modulus, [[maybe_unused]] unsigned modulusLength,
        [[maybe_unused]] const void* exponent, [[maybe_unused]] unsigned exponentLength) {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&NetworkPublicKeyState::SetKeyBorrowed) : "memory", "cc");
}
unsigned NetworkPublicKeyState::PadNative([[maybe_unused]] void* context,
        [[maybe_unused]] const void* data, [[maybe_unused]] int length) {
    asm volatile("lea 4(%%esp),%%ecx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&NetworkPublicKeyState::PadBorrowed) : "memory", "cc");
}
unsigned NetworkPublicKeyState::PowerNative() {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&NetworkPublicKeyState::PowerBorrowed) : "memory", "cc");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0085ba60, nfs::net::NetworkPublicKeyState::SetKeyNative);
NFS_DIAGNOSTIC_CODE(0x0085ba60, nfs::net::NetworkPublicKeyState::SetKeyNative);
NFS_BIND_CODE(0x0085bac0, nfs::net::NetworkPublicKeyState::PadNative);
NFS_DIAGNOSTIC_CODE(0x0085bac0, nfs::net::NetworkPublicKeyState::PadNative);
NFS_BIND_CODE(0x0085b690, nfs::net::NetworkPublicKeyState::PowerNative);
NFS_DIAGNOSTIC_CODE(0x0085b690, nfs::net::NetworkPublicKeyState::PowerNative);
NFS_BIND_CODE(0x0085bb80, nfs::net::NetworkPublicKeyState::Run);
NFS_DIAGNOSTIC_CODE(0x0085bb80, nfs::net::NetworkPublicKeyState::Run);
