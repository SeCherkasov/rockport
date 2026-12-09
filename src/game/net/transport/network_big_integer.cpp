#include "game/net/transport/network_big_integer.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Long division of one big number by another, a bit at a time.

namespace nfs::net {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline void Write(void* base, int offset, T value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

// 0x0085B360 adds two runs of sixteen-bit words, most significant first, and
// answers the carry out. It takes the length in eax, the two runs in ecx and
// edx, and only the place to put the sum on the stack.

// 0x0085B3B0 is the same for a difference and answers the borrow out. It takes
// what is taken away in eax, the length in ecx, and what it is taken from in
// edx.

}  // namespace

// 0x0085B440. cdecl with five stack arguments and a bare `ret`; it answers
// nothing.
//
// It divides by repeated doubling. The working number is a run of sixteen-bit
// words held most significant first, as long as the second argument says, and
// it starts at zero. For each of its bits from the top down the working number
// is doubled, and where that doubling ends up past the divisor -- the fifth
// argument -- the divisor is taken off again. When the bit at that place of the
// third argument is set, the fourth argument is added in first and the divisor
// tried once more.
//
// A subtraction is kept when it did not borrow, and also when the doubling or
// the addition before it carried out of the top word -- the number is then
// wider than the run and the borrow means nothing. Keeping it is a swap of the
// two halves of the scratch, not a copy.
//
// What is left when every bit has been walked is the remainder, and it is
// copied to the first argument.
//
// The original's frame carries a /GS cookie above the scratch and hands it back
// to 0x007D6CB0 before returning. That check is reproduced, and it can only
// pass: the value handed over is the one read out of 0x00906980 on the way in.
// It guards the original's frame, and our frame is not laid out the same way.
void NetworkBigInteger::MultiplyModulo(void* out, int words, const unsigned short* bits,
                         const void* addend, const void* divisor) {
    const unsigned cookie = runtime::StackCookie::Capture();

    unsigned char scratch[0x400];
    unsigned char* left = scratch;
    unsigned char* right = scratch + 0x200;

    const unsigned span = static_cast<unsigned>(words) * 2u;
    {
        void* to = scratch;
        unsigned count = span >> 2;
        __asm__ volatile("rep stosl"
                         : "+D"(to), "+c"(count)
                         : "a"(0)
                         : "memory");
        unsigned tail = span & 3u;
        __asm__ volatile("rep stosb"
                         : "+D"(to), "+c"(tail)
                         : "a"(0)
                         : "memory");
    }

    int bit = words * 16 - 1;

    if (bit >= 0) {
        int place = 0;

        do {
            unsigned carry = 0;
            if (words > 0) {
                unsigned char* cursor = left + span;
                int left_words = words;
                do {
                    const unsigned taken = Read<unsigned short>(cursor, -2);
                    const unsigned again = Read<unsigned short>(cursor, -2);
                    cursor -= 2;
                    carry = again + (taken + carry);
                    Write<unsigned short>(cursor, 0,
                                          static_cast<unsigned short>(carry));
                    carry >>= 16;
                    --left_words;
                } while (left_words != 0);
            }

            if (NetworkBigInteger::Subtract(static_cast<const unsigned short*>(divisor),
                    reinterpret_cast<const unsigned short*>(left), words,
                    reinterpret_cast<unsigned short*>(right)) == 0 || carry != 0) {
                unsigned char* const held = left;
                left = right;
                right = held;
            }

            int shift = bit & static_cast<int>(0x8000000fu);
            if (shift < 0) {
                shift = static_cast<int>(
                    ((static_cast<unsigned>(shift) - 1u) | 0xfffffff0u) + 1u);
            }
            const unsigned mask = 1u << shift;
            const int index = (place + ((place >> 31) & 0xf)) >> 4;

            if ((bits[index] & static_cast<unsigned short>(mask)) != 0) {
                const int carried = NetworkBigInteger::Add(words,
                    static_cast<const unsigned short*>(addend),
                    reinterpret_cast<const unsigned short*>(left),
                    reinterpret_cast<unsigned short*>(left));
                if (NetworkBigInteger::Subtract(static_cast<const unsigned short*>(divisor),
                    reinterpret_cast<const unsigned short*>(left), words,
                    reinterpret_cast<unsigned short*>(right)) == 0 ||
                    carried != 0) {
                    unsigned char* const held = left;
                    left = right;
                    right = held;
                }
            }

            --bit;
            ++place;
        } while (bit >= 0);
    }

    {
        const void* from = left;
        void* to = out;
        unsigned count = span >> 2;
        __asm__ volatile("rep movsl"
                         : "+S"(from), "+D"(to), "+c"(count)
                         :
                         : "memory");
        unsigned tail = span & 3u;
        __asm__ volatile("rep movsb"
                         : "+S"(from), "+D"(to), "+c"(tail)
                         :
                         : "memory");
    }

    runtime::StackCookie::Check(cookie);
}

int NFS_REGPARM3 NetworkBigInteger::Add(int count, const unsigned short* left,
                                 const unsigned short* right,
                                 unsigned short* out) {
    const unsigned short* first = left + count;
    const unsigned short* second = right + count;
    unsigned short* answer = out + count;
    unsigned carry = 0;
    for (int index = count; index > 0; --index) {
        --first;
        --second;
        --answer;
        const unsigned sum =
            static_cast<unsigned>(*second) +
            (static_cast<unsigned>(*first) + carry);
        *answer = static_cast<unsigned short>(sum);
        carry = sum >> 16;
    }
    return static_cast<int>(carry);
}

int NFS_REGPARM3 NetworkBigInteger::Subtract(const unsigned short* right,
                                 const unsigned short* left, int count,
                                 unsigned short* out) {
    const unsigned short* first = left + count;
    const unsigned short* second = right + count;
    unsigned short* answer = out + count;
    unsigned borrow = 0;
    for (int index = count; index > 0; --index) {
        --first;
        --second;
        --answer;
        const unsigned difference =
            static_cast<unsigned>(*first) - static_cast<unsigned>(*second) -
            borrow;
        *answer = static_cast<unsigned short>(difference);
        borrow = (difference >> 16) & 1u;
    }
    return static_cast<int>(borrow);
}

int NFS_REGPARM3 NetworkBigInteger::PackBytes(int count, unsigned short* out, int room,
                             const unsigned char* bytes) {
    const int half = count / 2;
    const int wanted = (count + 1) / 2;

    if (room < 0) {
        room = wanted;
    } else if (room > wanted) {
        const int spare = room - wanted;
        // Native85B60C..85B614: spare is a count of 16-bit limbs.
        void* cursor = out;
        unsigned dwords = static_cast<unsigned>(spare) >> 1;
        asm volatile("rep stosl" : "+D"(cursor), "+c"(dwords) : "a"(0u) : "memory");
        unsigned half = static_cast<unsigned>(spare) & 1u;
        asm volatile("rep stosw" : "+D"(cursor), "+c"(half) : "a"(0u) : "memory");
        room -= spare;
        out += spare;
    }

    if (half != wanted) {
        *out = static_cast<unsigned short>(*bytes);
        ++out;
        ++bytes;
        --room;
    }
    while (room > 0) {
        *out = static_cast<unsigned short>(
            (static_cast<unsigned>(bytes[0]) << 8) |
            static_cast<unsigned>(bytes[1]));
        ++out;
        bytes += 2;
        --room;
    }
    return wanted;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0085b440, nfs::net::NetworkBigInteger::MultiplyModulo);
NFS_DIAGNOSTIC_CODE(0x0085b440, nfs::net::NetworkBigInteger::MultiplyModulo);

NFS_BIND_CODE(0x0085b360, nfs::net::NetworkBigInteger::Add);
NFS_DIAGNOSTIC_CODE(0x0085b360, nfs::net::NetworkBigInteger::Add);

NFS_BIND_CODE(0x0085b3b0, nfs::net::NetworkBigInteger::Subtract);
NFS_DIAGNOSTIC_CODE(0x0085b3b0, nfs::net::NetworkBigInteger::Subtract);

NFS_BIND_CODE(0x0085b5d0, nfs::net::NetworkBigInteger::PackBytes);
NFS_DIAGNOSTIC_CODE(0x0085b5d0, nfs::net::NetworkBigInteger::PackBytes);
