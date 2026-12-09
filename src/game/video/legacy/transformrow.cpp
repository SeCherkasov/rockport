#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/video/original_data/objects.h"

// The row half of the video decoder's eight-point inverse transform, run
// eight times by TransformBlock_7fb5b7 (video/transformblock.cpp) through
// NFS_PASS_ESI_CDECL_R. Belongs next to video/transformcolumn.cpp (the
// column half, 0x007FB350), whose body from 0x007FB377 on is this one with
// the answers nine words apart instead of one; a template over the stride
// could serve both.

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
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where),
                     sizeof value);
    return value;
}

template <class T>
inline void WriteAt(unsigned address, T value) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    __builtin_memcpy(reinterpret_cast<void*>(where), &value, sizeof value);
}

// The signed one-operand `imul` against the word at 0x00909E98 with the
// high half doubled (`shl edx,1`).
inline unsigned ScaleRoot(int value) {
    const long long product =
        static_cast<long long>(value) *
        static_cast<long long>(ReadAt<int>(NFS_AT(data_00909E98)));
    return static_cast<unsigned>(static_cast<int>(product >> 32)) * 2u;
}

// 0x007FB4AD, 266 bytes. The eight words of a row arrive in esi. No flat
// shortcut. The odd half goes through the scratch at 0x00909E88: the two
// outer differences stored and loaded with `fild`, combined with the
// floats at 0x00909E9C, 0x00909EA0 and 0x00909EA4, the bias 0x00909EA8
// added and both stored as doubles (0x00909E90 first) whose low words are
// the rounded integers; 0x00909E8C, 0x00909E90 and 0x00909E94 then take
// the sums the even half reads back. The even half is integer, scaled by
// the root at 0x00909E98. The eight answers go to the words at the pointer
// in 0x00909E84 in the order 2, 5, 3, 4, 0, 1, 6, 7. Every sum wraps.
// cdecl, no stack words, bare `ret`; ebx, edi and ebp are spent by the
// original and the only caller keeps nothing in them.
void TransformRowBody_7fb4ad(const void* input) {
    const unsigned c0 = Read<unsigned>(input, 0x00);
    const unsigned c1 = Read<unsigned>(input, 0x04);
    const unsigned c2 = Read<unsigned>(input, 0x08);
    const unsigned c3 = Read<unsigned>(input, 0x0c);
    const unsigned c4 = Read<unsigned>(input, 0x10);
    const unsigned c5 = Read<unsigned>(input, 0x14);
    const unsigned c6 = Read<unsigned>(input, 0x18);
    const unsigned c7 = Read<unsigned>(input, 0x1c);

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

    Write<unsigned>(out, 0x08, fall + carried);
    const unsigned shifted = ReadAt<unsigned>(NFS_AT(data_00909E90));
    Write<unsigned>(out, 0x14, fall - carried);

    const unsigned plain = ReadAt<unsigned>(NFS_AT(data_00909E88));
    Write<unsigned>(out, 0x0c, tail + plain);
    Write<unsigned>(out, 0x10, tail - plain);

    const unsigned lifted = ReadAt<unsigned>(NFS_AT(data_00909E90, 0x4));
    Write<unsigned>(out, 0x00, head + lifted);
    Write<unsigned>(out, 0x04, shifted + rise);
    Write<unsigned>(out, 0x18, rise - shifted);
    Write<unsigned>(out, 0x1c, head - lifted);
}

}  // namespace

// 0x007FB4AD itself: esi goes down as the one word and comes off again.
NFS_TAKE_ESI_CDECL_R(0, void, TransformRow_7fb4ad,
                     ([[maybe_unused]] const void* input),
                     TransformRowBody_7fb4ad)

}  // namespace nfs::video

NFS_BIND_CODE(0x007FB4AD, nfs::video::TransformRow_7fb4ad);
NFS_DIAGNOSTIC_CODE(0x007FB4AD, nfs::video::TransformRow_7fb4ad);
