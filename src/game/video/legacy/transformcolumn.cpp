#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/video/original_data/objects.h"

// The column half of the inverse transform the video decoder runs on every
// block of eight by eight.

namespace nfs::video {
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

template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where), sizeof value);
    return value;
}

template <class T>
inline void WriteAt(unsigned address, T value) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    __builtin_memcpy(reinterpret_cast<void*>(where), &value, sizeof value);
}

// The original scales by a root of two without touching the stack: a signed
// one-operand `imul` against the word at 0x00909E98 leaves the high half in
// edx, and doubling that half is the whole multiplication. The word is
// 0x5A82799A, which is the root of a half in thirty-one bits.
inline unsigned ScaleRoot(int value) {
    const long long product =
        static_cast<long long>(value) *
        static_cast<long long>(ReadAt<int>(NFS_AT(data_00909E98)));
    return static_cast<unsigned>(static_cast<int>(product >> 32)) * 2u;
}

}  // namespace

// The body of 0x007FB350. The column arrives in esi -- eight words, one after
// another -- and nothing comes off the stack, so the replacement below is a
// naked thunk that pushes esi in front of an ordinary call. That is the same
// shape `NFS_PASS_ESI_CDECL_R` in `transformblock.cpp` uses to *reach* this address,
// and it is the only caller the image has.
//
// Every one of the eight answers is written through the pointer at 0x00909E84,
// nine words apart, which is the destination row stride the row half sets up.
//
// A column whose seven upper words are all zero is flat: the first word goes to
// all eight rows and nothing else happens.
//
// The rest is the odd-even split of an eight-point inverse cosine transform.
// The even half is integer throughout -- sums, differences and the root scale
// above. The odd half is the only place the original leaves integers: the two
// outer differences are loaded onto the stack of the coprocessor with `fild`,
// combined with the three constants at 0x00909E9C, 0x00909EA0 and 0x00909EA4 --
// 0.5411961, 1.3065630 and 0.3826834, the eighth-turn cosines -- and turned
// back into integers by the oldest trick there is: 0x00909EA8 holds
// 6755399441055744.0, which is one and a half times two to the fifty-second,
// and adding it to a double leaves the rounded integer sitting in the low half
// of the double's own bits. The original reads that low half straight back out
// of memory, so this does too.
//
// Everything therefore goes through the five words at 0x00909E88, which the
// original uses as scratch and reads back as three different shapes: as the
// integer it just wrote, as the source of `fild`, and as the low half of a
// double it stored on top. Each of those crossings is a write of one type read
// as another, so all of them go through `memcpy` here and none through a cast.
//
// The arithmetic wraps on purpose: the original adds and subtracts thirty-two
// bit words without a care for overflow, so the whole butterfly is unsigned
// here and only the two places that need a sign -- the `fild` and the `imul` --
// take one.
void TransformColumnBody_7fb350(const void* input) {
    const unsigned c0 = Read<unsigned>(input, 0x00);
    const unsigned c1 = Read<unsigned>(input, 0x04);
    const unsigned c2 = Read<unsigned>(input, 0x08);
    const unsigned c3 = Read<unsigned>(input, 0x0c);
    const unsigned c4 = Read<unsigned>(input, 0x10);
    const unsigned c5 = Read<unsigned>(input, 0x14);
    const unsigned c6 = Read<unsigned>(input, 0x18);
    const unsigned c7 = Read<unsigned>(input, 0x1c);

    if ((c2 | c5 | c6 | c3 | c4 | c1 | c7) == 0u) {
        void* const flat = ReadAt<void*>(NFS_AT(data_00909E84));
        Write<unsigned>(flat, 0x00, c0);
        Write<unsigned>(flat, 0x24, c0);
        Write<unsigned>(flat, 0x48, c0);
        Write<unsigned>(flat, 0x6c, c0);
        Write<unsigned>(flat, 0x90, c0);
        Write<unsigned>(flat, 0xb4, c0);
        Write<unsigned>(flat, 0xd8, c0);
        Write<unsigned>(flat, 0xfc, c0);
        return;
    }

    const unsigned inner_sum = c3 + c5;
    const unsigned outer_sum = c7 + c1;
    WriteAt<unsigned>(NFS_AT(data_00909E88), c5 - c3);
    WriteAt<unsigned>(NFS_AT(data_00909E88, 0x4), c1 - c7);
    const unsigned odd_sum = inner_sum + outer_sum;
    const unsigned odd_difference = outer_sum - inner_sum;

    const long double lower =
        static_cast<long double>(ReadAt<int>(NFS_AT(data_00909E88)));
    const long double upper =
        static_cast<long double>(ReadAt<int>(NFS_AT(data_00909E88, 0x4)));

    const long double turn =
        (upper + lower) * static_cast<long double>(ReadAt<float>(NFS_AT(data_00909EA4)));
    const long double bias =
        static_cast<long double>(ReadAt<float>(NFS_AT(data_00909EA8)));

    const long double first =
        lower * static_cast<long double>(ReadAt<float>(NFS_AT(data_00909E9C))) + turn +
        bias;
    const long double second =
        upper * static_cast<long double>(ReadAt<float>(NFS_AT(data_00909EA0))) - turn +
        bias;

    const unsigned odd_scaled = ScaleRoot(static_cast<int>(odd_difference));

    WriteAt<double>(NFS_AT(data_00909E90), static_cast<double>(second));
    WriteAt<double>(NFS_AT(data_00909E88), static_cast<double>(first));

    const unsigned rounded_first = ReadAt<unsigned>(NFS_AT(data_00909E88));
    const unsigned rounded_second = ReadAt<unsigned>(NFS_AT(data_00909E90));

    WriteAt<unsigned>(NFS_AT(data_00909E88, 0x4), rounded_first + odd_scaled);
    WriteAt<unsigned>(NFS_AT(data_00909E90), odd_scaled + rounded_second);
    WriteAt<unsigned>(NFS_AT(data_00909E90, 0x4), rounded_second + odd_sum);

    const unsigned even_difference = c2 - c6;
    const unsigned flat_sum = c4 + c0;
    const unsigned flat_difference = c0 - c4;
    const unsigned even_scaled = ScaleRoot(static_cast<int>(even_difference));
    const unsigned even_sum = c6 + c2 + even_scaled;

    void* const out = ReadAt<void*>(NFS_AT(data_00909E84));

    const unsigned carried = ReadAt<unsigned>(NFS_AT(data_00909E88, 0x4));
    const unsigned rise = even_scaled + flat_difference;
    const unsigned fall = flat_difference - even_scaled;
    const unsigned head = even_sum + flat_sum;
    const unsigned tail = flat_sum - even_sum;

    Write<unsigned>(out, 0x48, fall + carried);
    const unsigned shifted = ReadAt<unsigned>(NFS_AT(data_00909E90));
    Write<unsigned>(out, 0xb4, fall - carried);

    const unsigned plain = ReadAt<unsigned>(NFS_AT(data_00909E88));
    Write<unsigned>(out, 0x6c, tail + plain);
    Write<unsigned>(out, 0x90, tail - plain);

    const unsigned lifted = ReadAt<unsigned>(NFS_AT(data_00909E90, 0x4));
    Write<unsigned>(out, 0x00, head + lifted);
    Write<unsigned>(out, 0x24, shifted + rise);
    Write<unsigned>(out, 0xd8, rise - shifted);
    Write<unsigned>(out, 0xfc, head - lifted);
}

// 0x007FB350 itself: the one argument goes down and four bytes come off, the
// caller keeping its own. The head says where the argument really came from so
// `make livein` can read it.
NFS_TAKES_ESI_CDECL __attribute__((naked))
void TransformColumn_7fb350() {
    __asm__ volatile("push %%esi\n\t"
                     "mov %0, %%eax\n\t"
                     "call *%%eax\n\t"
                     "add $4, %%esp\n\t"
                     "ret"
                     :: "i"(&TransformColumnBody_7fb350));
    __builtin_unreachable();
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fb350, nfs::video::TransformColumn_7fb350);
NFS_DIAGNOSTIC_CODE(0x007fb350, nfs::video::TransformColumn_7fb350);
