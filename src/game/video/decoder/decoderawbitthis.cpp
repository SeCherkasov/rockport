#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"

namespace nfs::sweep44 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline void FillWords(void* destination, unsigned value, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(value)
                     : "memory", "cc");
}

}  // namespace

// 0x00800177. The same step again, but the object arrives in ecx and there is
// nothing on the stack -- `push ebp; mov ebp,esp; push ecx` opens the frame
// and the body never touches [ebp+8]. The bit is decided with `sbb eax,eax;
// inc eax` and left in eax on the way out, so it is returned.
int NFS_THISCALL DecodeRawBitThis_800177(void* self) {
    int count = At<int>(self, 0xc);
    unsigned code = At<unsigned>(self, 0x8);
    unsigned range = At<unsigned>(self, 0x4);

    const unsigned half = (range + 1u) >> 1;
    const unsigned bound = half << 24;
    const int bit = code >= bound ? 1 : 0;

    range = bit != 0 ? range - half : half;
    if (bit != 0) {
        code -= bound;
    }
    code += code;
    range += range;

    --count;
    if (count == 0) {
        const int position = At<int>(self, 0x10);
        code |= At<unsigned char*>(self, 0x14)[position];
        At<int>(self, 0x10) = position + 1;
        count = 8;
    }

    At<unsigned>(self, 0x4) = range;
    At<unsigned>(self, 0x8) = code;
    At<int>(self, 0xc) = count;
    return bit;
}

// ---------------------------------------------------------------------------
// The plain bit reader beside the coder: the buffer at +0, a thirty-two bit
// window at +4, the count of live bits in it at +8 and the byte offset at
// +0xC.

// 0x0080135F. The window primed with the first four bytes, big end first.
void InitBitReader_80135f(void* self, const unsigned char* buffer) {
    At<const unsigned char*>(self, 0x0) = buffer;
    At<unsigned>(self, 0x4) = (static_cast<unsigned>(buffer[0]) << 24) |
                              (static_cast<unsigned>(buffer[1]) << 16) |
                              (static_cast<unsigned>(buffer[2]) << 8) |
                              buffer[3];
    At<unsigned>(self, 0x8) = 0x20;
    At<int>(self, 0xc) = 4;
}

// 0x0080139D. Up to thirty-two bits out of the window, refilling it from four
// more bytes when it runs short. The two shifts by (32 - n) are written with
// the mask x86 applies to cl, so that a zero-width request behaves the way the
// hardware does rather than the way the language leaves undefined.
unsigned ReadBits_80139d(void* self, unsigned count) {
    int position = At<int>(self, 0xc);
    const unsigned char* const cursor =
        At<const unsigned char*>(self, 0x0) + position;
    unsigned window = At<unsigned>(self, 0x4);
    unsigned available = At<unsigned>(self, 0x8);
    unsigned high = 0;
    unsigned wanted = count;

    if (available < wanted) {
        wanted -= available;
        high = window >> ((32u - available) & 31u);
        high <<= (wanted & 31u);
        window = (static_cast<unsigned>(cursor[0]) << 24) |
                 (static_cast<unsigned>(cursor[1]) << 16) |
                 (static_cast<unsigned>(cursor[2]) << 8) | cursor[3];
        position += 4;
        available = 32u;
    }

    available -= wanted;
    const unsigned result = (window >> ((32u - wanted) & 31u)) | high;

    At<int>(self, 0xc) = position;
    At<unsigned>(self, 0x8) = available;
    At<unsigned>(self, 0x4) = window << (wanted & 31u);
    return result;
}

// 0x0080023D. Eleven probabilities expanded into twelve weights down a binary
// tree. Every step is `p * parent >> 8` on one side and `(255 - p) * parent`
// on the other; the shifts are all unsigned.
void ExpandTree11_80023d(const unsigned char* probability, int* weight) {
    const unsigned p0 = probability[0];
    const unsigned p1 = probability[1];

    weight[11] = static_cast<int>((p0 * p1) >> 8);
    weight[0] = static_cast<int>(((255u - p1) * p0) >> 8);

    const unsigned rest = 255u - p0;
    weight[1] = static_cast<int>((probability[2] * rest) >> 8);

    const unsigned deep = ((255u - probability[2]) * rest) >> 8;

    const unsigned left = (probability[3] * deep) >> 8;
    weight[2] = static_cast<int>((probability[4] * left) >> 8);
    const unsigned left_low = ((255u - probability[4]) * left) >> 8;
    weight[3] = static_cast<int>((probability[5] * left_low) >> 8);
    weight[4] = static_cast<int>(((255u - probability[5]) * left_low) >> 8);

    const unsigned right = ((255u - probability[3]) * deep) >> 8;

    const unsigned right_high = (probability[6] * right) >> 8;
    weight[5] = static_cast<int>((probability[7] * right_high) >> 8);
    weight[6] = static_cast<int>(((255u - probability[7]) * right_high) >> 8);

    const unsigned right_low = ((255u - probability[6]) * right) >> 8;

    const unsigned tail = (probability[8] * right_low) >> 8;
    weight[7] = static_cast<int>((probability[9] * tail) >> 8);
    weight[8] = static_cast<int>(((255u - probability[9]) * tail) >> 8);

    const unsigned tail_low = ((255u - probability[8]) * right_low) >> 8;
    weight[9] = static_cast<int>((probability[10] * tail_low) >> 8);
    weight[10] = static_cast<int>(((255u - probability[10]) * tail_low) >> 8);
}

// 0x0080037D. The same idea over a shallower tree: nine weights out of eight
// probabilities. Note that the product of probability[0] and probability[4]
// is computed twice, once for each of the two branches below it -- the
// original recomputes it rather than keeping it, and so do we.
void ExpandTree9_80037d(const unsigned char* probability, int* weight) {
    const unsigned p0 = probability[0];
    const unsigned p1 = probability[1];
    const unsigned p2 = probability[2];

    const unsigned first = (p0 * p1) >> 8;
    weight[0] = static_cast<int>((p2 * first) >> 8);
    weight[1] = static_cast<int>(((255u - p2) * first) >> 8);

    const unsigned second = ((255u - p1) * p0) >> 8;
    weight[2] = static_cast<int>((probability[3] * second) >> 8);
    weight[3] = static_cast<int>(((255u - probability[3]) * second) >> 8);

    const unsigned p4 = probability[4];
    const unsigned p5 = probability[5];

    const unsigned third = ((255u - p0) * p4) >> 8;
    const unsigned upper = (third * p5) >> 8;
    weight[4] = static_cast<int>((probability[6] * upper) >> 8);
    weight[5] = static_cast<int>(((255u - probability[6]) * upper) >> 8);

    const unsigned again = ((255u - p0) * p4) >> 8;
    const unsigned lower = (again * (255u - p5)) >> 8;
    weight[6] = static_cast<int>((probability[7] * lower) >> 8);
    weight[7] = static_cast<int>(((255u - probability[7]) * lower) >> 8);

    weight[8] = static_cast<int>(((255u - p0) * (255u - p4)) >> 8);
}

// 0x00800825. Four sixteen-byte records cleared, then their second word set to
// -1 and their fifth to four. The original writes each block with four
// `stosd`; sixteen plain assignments here would be folded back into a call to
// memset, so the instruction itself is what stands.
void ResetRecords_800825(void* self) {
    FillWords(&At<unsigned char>(self, 0xcc), 0u, 4);
    FillWords(&At<unsigned char>(self, 0xdc), 0u, 4);
    FillWords(&At<unsigned char>(self, 0xec), 0u, 4);
    FillWords(&At<unsigned char>(self, 0xfc), 0u, 4);

    At<int>(self, 0xd0) = -1;
    At<int>(self, 0xe0) = -1;
    At<int>(self, 0xf0) = -1;
    At<int>(self, 0x100) = -1;

    At<short>(self, 0xd4) = 4;
    At<short>(self, 0xe4) = 4;
    At<short>(self, 0xf4) = 4;
    At<short>(self, 0x104) = 4;
}

// 0x00800899. The per-frame reset of the three block-record arrays hanging off
// +0x10C, +0x110 and +0x114. Every field is written through a fresh load of
// the array pointer, which is what the original does and what is kept here.
//
// The trip counts are recomputed inside the loop from +0x1F8 each time round,
// and the entry test is on the sum being zero rather than on the count being
// positive: with +0x1F8 equal to -8 the loop does not run at all.
void ResetBlockRecords_800899(void* self) {
    unsigned count = At<unsigned>(self, 0x1f8) + 8u;
    if (count != 0) {
        unsigned index = 0;
        unsigned offset = 0;
        do {
            At<unsigned>(At<void*>(self, 0x10c), offset + 0x4) = 0xffffffffu;
            At<short>(At<void*>(self, 0x10c), offset + 0x8) = 4;
            At<short>(At<void*>(self, 0x10c), offset + 0xa) = 0;
            At<unsigned char>(At<void*>(self, 0x10c), offset) = 0;
            count = At<unsigned>(self, 0x1f8) + 8u;
            ++index;
            offset += 0x10u;
        } while (index < count);
    }

    count = (At<unsigned>(self, 0x1f8) >> 1) + 8u;
    if (count != 0) {
        unsigned index = 0;
        unsigned offset = 0;
        do {
            At<unsigned>(At<void*>(self, 0x110), offset + 0x4) = 0xffffffffu;
            At<short>(At<void*>(self, 0x110), offset + 0x8) = 4;
            At<unsigned char>(At<void*>(self, 0x110), offset) = 0;
            At<short>(At<void*>(self, 0x110), offset + 0xa) = 0;
            At<unsigned>(At<void*>(self, 0x114), offset + 0x4) = 0xffffffffu;
            At<short>(At<void*>(self, 0x114), offset + 0x8) = 4;
            At<unsigned char>(At<void*>(self, 0x114), offset) = 0;
            At<short>(At<void*>(self, 0x114), offset + 0xa) = 0;
            count = (At<unsigned>(self, 0x1f8) >> 1) + 8u;
            ++index;
            offset += 0x10u;
        } while (index < count);
    }

    if (At<unsigned char>(self, 0x19c) < 6) {
        At<int>(At<void*>(self, 0x110), 0x14) = 0;
        At<short>(At<void*>(self, 0x110), 0x18) = 0;
        At<int>(At<void*>(self, 0x114), 0x14) = 0;
        At<short>(At<void*>(self, 0x114), 0x18) = 0;
    }

    At<short>(self, 0x124) = 0;
    At<short>(self, 0x12c) = static_cast<short>(0x80);
    At<short>(self, 0x134) = static_cast<short>(0x80);

    for (unsigned step = 0; step < 2u; ++step) {
        const unsigned base = 0x12eu + step * 2u;
        At<short>(self, base - 8) = 0;
        At<short>(self, base) = 0;
        At<short>(self, base + 8) = 0;
    }
}

// 0x00808A53. Thirty rows of ten counts turned into nine probabilities each,
// plus one more byte per row from a second pair of counts.
//
// Every probability is `part * 255 / (whole + 1)` incremented by one and
// truncated to a byte -- the original divides unsigned and keeps only al. The
// odd one out is the byte written through the third cursor, which is signed
// division (`cdq; idiv`) and comes out as 255 minus the quotient; `or dl,0xff`
// there discards the remainder rather than using it.
//
// The counts are read from a moving window: row base plus the outer step,
// which runs from -10 down to -19, and the entry whose index equals the outer
// counter is taken as zero rather than read.
//
// The nine outputs of a group are written at `group[-1] .. group[7]`, not at
// `group[0] .. group[8]`: the original parks its cursor one byte past the
// start of the block (`mov ecx,[ebp-0x10]` with [ebp-0x10] = self+0x7A9) and
// writes the first of them with `mov BYTE PTR [ecx-0x1],al` at 0x00808AFC.
// The last three go out after the cursor has already advanced, at [ecx-0x55],
// [ecx-0x54] and [ecx-0x53] with ecx one 0x5A step further on -- that is
// +5, +6 and +7. So the block itself begins at self+0x7A8, and the indices
// below are written the way the displacements read, so that the two can be
// compared side by side.
void NormaliseCounts_808a53(void* self) {
    unsigned char* row_base = &At<unsigned char>(self, 0x73a);
    unsigned char* group_base = &At<unsigned char>(self, 0x7a9);

    int step = -10;
    for (int outer = 0; outer < 10; ++outer) {
        unsigned char* extra = row_base + 0x46;
        unsigned char* row = row_base;
        unsigned char* group = group_base;

        for (int middle = 0; middle < 3; ++middle) {
            unsigned counts[10];
            unsigned total = 0;
            for (int index = 0; index < 10; ++index) {
                if (outer == index) {
                    counts[index] = 0;
                } else {
                    counts[index] =
                        static_cast<unsigned>(row[step + index]) * 100u;
                }
                total += counts[index];
            }

            {
                const int high = row[0];
                const int low = row[-0xa];
                const int quotient = (high * 255) / (low + high + 1);
                *extra = static_cast<unsigned char>(
                    0xff - static_cast<unsigned char>(quotient));
            }

            const unsigned outer_sum =
                counts[0] + counts[2] + counts[3] + counts[4];
            const unsigned first_pair = counts[0] + counts[2];
            const unsigned second_pair = counts[1] + counts[7];
            const unsigned rest =
                counts[5] + counts[6] + counts[8] + counts[9];

            group[-1] = static_cast<unsigned char>(
                (outer_sum * 255u) / (total + 1u) + 1u);
            group[0] = static_cast<unsigned char>(
                (first_pair * 255u) / (outer_sum + 1u) + 1u);
            group[1] = static_cast<unsigned char>(
                (second_pair * 255u) /
                    (rest + counts[7] + counts[1] + 1u) + 1u);
            group[2] = static_cast<unsigned char>(
                (counts[0] * 255u) / (first_pair + 1u) + 1u);
            group[3] = static_cast<unsigned char>(
                (counts[3] * 255u) / (counts[3] + counts[4] + 1u) + 1u);
            group[4] = static_cast<unsigned char>(
                (counts[1] * 255u) / (second_pair + 1u) + 1u);
            group[5] = static_cast<unsigned char>(
                ((counts[5] + counts[6]) * 255u) / (rest + 1u) + 1u);
            group[6] = static_cast<unsigned char>(
                (counts[5] * 255u) / (counts[5] + counts[6] + 1u) + 1u);
            group[7] = static_cast<unsigned char>(
                (counts[8] * 255u) / (counts[8] + counts[9] + 1u) + 1u);

            row += 0x14;
            extra += 0xa;
            group += 0x5a;
        }

        ++row_base;
        group_base += 9;
        --step;
    }
}

// 0x00801CA1. Two kilobytes at +0x3C cleared and a table built in the middle
// of it: running from the centre outwards, the index itself upwards, its
// negative downwards, and two ramps of the count either side. The address of
// the centre comes back.
//
// The clear is the original's own `rep stosd` of 0x200 words.
void* BuildRamp_801ca1(void* self, int count) {
    int* const base = At<int*>(self, 0x3c);
    FillWords(base, 0u, 0x200);

    int* const centre = base + 0x100;
    if (count <= 0) {
        return centre;
    }

    int negative = -count;
    int descending = 0;
    int* low = centre - count;
    int* falling = centre;
    int* rising = centre + count;

    for (int index = 0; index < count; ++index) {
        const int value = descending;
        int* const here = falling;
        --falling;
        *low = negative;
        *here = value;
        centre[index] = index;
        int* const there = rising;
        ++rising;
        ++negative;
        --low;
        --descending;
        *there = value + count;
    }

    return centre;
}

}  // namespace nfs::sweep44

NFS_BIND_CODE(0x00800177, nfs::sweep44::DecodeRawBitThis_800177);
NFS_DIAGNOSTIC_CODE(0x00800177, nfs::sweep44::DecodeRawBitThis_800177);
NFS_BIND_CODE(0x0080023d, nfs::sweep44::ExpandTree11_80023d);
NFS_DIAGNOSTIC_CODE(0x0080023d, nfs::sweep44::ExpandTree11_80023d);
NFS_BIND_CODE(0x0080037d, nfs::sweep44::ExpandTree9_80037d);
NFS_DIAGNOSTIC_CODE(0x0080037d, nfs::sweep44::ExpandTree9_80037d);
NFS_BIND_CODE(0x00800825, nfs::sweep44::ResetRecords_800825);
NFS_DIAGNOSTIC_CODE(0x00800825, nfs::sweep44::ResetRecords_800825);
NFS_BIND_CODE(0x00800899, nfs::sweep44::ResetBlockRecords_800899);
NFS_DIAGNOSTIC_CODE(0x00800899, nfs::sweep44::ResetBlockRecords_800899);
NFS_BIND_CODE(0x0080135f, nfs::sweep44::InitBitReader_80135f);
NFS_DIAGNOSTIC_CODE(0x0080135f, nfs::sweep44::InitBitReader_80135f);
NFS_BIND_CODE(0x0080139d, nfs::sweep44::ReadBits_80139d);
NFS_DIAGNOSTIC_CODE(0x0080139d, nfs::sweep44::ReadBits_80139d);
NFS_BIND_CODE(0x00801ca1, nfs::sweep44::BuildRamp_801ca1);
NFS_DIAGNOSTIC_CODE(0x00801ca1, nfs::sweep44::BuildRamp_801ca1);
NFS_BIND_CODE(0x00808a53, nfs::sweep44::NormaliseCounts_808a53);
NFS_DIAGNOSTIC_CODE(0x00808a53, nfs::sweep44::NormaliseCounts_808a53);
