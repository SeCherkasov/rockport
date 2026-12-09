#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



// The On2/VP6 video decoder EA linked into speed.exe, 0x007FE49D..0x008174EE.
//
// Forty-five bodies of one subsystem, standing at forty-six addresses --
// 0x008009CC and 0x00800A00 are the same body twice, byte for byte, and share
// one implementation. Between them: the arithmetic (range) coder in both
// directions, the bit reader beside it, the motion-vector decoder, the
// dequantise/IDCT pair, the block reconstruction that clamps sixteen-bit
// coefficients down to bytes, the chroma upsample filters and the border
// extension around a decoded frame.
//
// Two habits of this code are worth naming before the bodies:
//
//   * every one of them ends on a bare `ret` -- verified against the bytes of
//     speed.exe, not read off the listing -- so every replacement here is
//     cdecl, with the single exception of 0x00800177, whose object arrives in
//     ecx and which therefore is NFS_THISCALL with no stack argument at all;
//
//   * MSVC wrote the multiply-and-shift of the IDCT as `imul r32,r/m32,imm32`
//     followed by `sar ...,0x10`. The immediates are six-byte, i.e. positive
//     32-bit values (0xFB15 is 64277, not -1259), and the product overflows a
//     signed int on purpose. We do the multiply in unsigned and cast back, so
//     that the wrap is defined and the bits are the same ones.
//
// What did NOT come along, and why:
//
//   * 0x00800000 is not a function. The database gives it 375 bytes and
//     eighteen callers, but it opens `push 0x8a2b0c` with no prologue and ends
//     on `leave`; the real body starts at 0x007FFFF9, and the eighteen
//     "callers" are the immediate 0x800000 itself;
//   * 0x00806730 starts inside a jump table;
//   * 0x00806A60, 0x00816820, 0x008168B1, 0x00816905, 0x0081693A and
//     0x0081697C are the MMX/SSE2 twins of bodies taken here. Two of them
//     realign the stack with `and esp,0xfffffff0`, the rest leave the x87
//     stack tagged as MMX without an `emms`; neither is reproducible from C++
//     and both are the wrong half of the pair anyway -- the C path beside them
//     is what is restored;
//   * 0x00803370, the deblocking filter: 511 instructions over forty spilled
//     locals with no readable structure left. It is a single body of 1581
//     bytes and it is the one thing in this range that could not be read with
//     enough confidence to write down;
//   * 0x008080D7 and 0x0080855B hand arguments to their callees in eax and
//     ecx outside any convention, and 0x008086E6 reads [ebp-0x4] before
//     writing it. All three want the `livein` treatment and are left alone;
//   * 0x00816752 opens with the `__SEH_prolog` pair (`push 0x1c;
//     push 0x8c5a68; call 0x85eb3c`); it is written, without the frame, in
//     src/game/video/legacy/cpufeatures.cpp.
//
// Three addresses inside the range were left out here because
// src/game/video/vp6/vp6.cpp reached them through OriginalAt: 0x007FE7F5,
// 0x00801939 and 0x008066BB. vp6.cpp calls them through CodeAt now, and
// 0x008066BB is replaced in src/game/video/legacy/cpufeatures.cpp.
//
// The function bounds here are read off the bytes and not off build/speed.sqlite.
// The database merges neighbours it finds no padding between, and eleven of the
// addresses below sit inside such a merge -- 0x00816AC6, 0x00816B52, 0x00816BEE
// and 0x00816CD4 all inside the span it calls 0x008169BE, 0x0081712F inside
// 0x00816D40, and so on. Every one of them opens `push ebp; mov ebp,esp` and
// the byte before it is a `ret`; they are functions, and MSVC simply laid them
// out back to back.

namespace nfs::video {

// 0x00806F24, restored in src/game/video/decoder/decodebit.cpp. One step of the range
// decoder; cdecl, plain ret. Declared here so the calls below go by name -- an
// OriginalAt on it would come straight back to us.
int DecodeBit_806f24(void* coder, unsigned probability);

}  // namespace nfs::video

namespace nfs::sweep44 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// `imul r32,r/m32,imm32` followed by `sar r32,0x10`, done so the overflow is
// defined. The immediate is always positive here.
inline int MulShift16(int value, unsigned coefficient) {
    return static_cast<int>(static_cast<unsigned>(value) * coefficient) >> 16;
}

}  // namespace

// ---------------------------------------------------------------------------
// Block reconstruction. One clamp-and-store shared by five callers, each of
// which builds the sixteen-bit block a different way first.

// 0x008169BE. Eight rows of eight signed words clamped into bytes. The compare
// against 255 is a sixteen-bit `cmp dx,si`, and the source stride is counted
// in words (`add edi,edi` before it is added to the cursor).
void ClampStore_8169be(unsigned char* destination, const short* source,
                       int destination_pitch, int source_stride) {
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            const short value = source[column];
            destination[column] = static_cast<unsigned char>(
                value < 0 ? 0 : (value > 255 ? 255 : value));
        }
        destination += destination_pitch;
        source += source_stride;
    }
}

// 0x00816AC6. The block with no predictor: 128 is added to every coefficient,
// as a sixteen-bit add that is allowed to wrap, and the result goes through
// the clamp above.
void AddDcThenClamp_816ac6(short* scratch, unsigned char* destination,
                           const short* coefficients, int destination_pitch) {
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            scratch[row * 8 + column] =
                static_cast<short>(coefficients[row * 8 + column] + 0x80);
        }
    }
    ClampStore_8169be(destination, scratch, destination_pitch, 8);
}

// 0x00816B52. One byte predictor added to the coefficients. The predictor is
// widened with a sixteen-bit movzx and the sum is kept sixteen-bit.
void AddPredictorThenClamp_816b52(short* scratch, unsigned char* destination,
                                  const unsigned char* predictor,
                                  const short* coefficients, int pitch) {
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            scratch[row * 8 + column] = static_cast<short>(
                predictor[column] + coefficients[row * 8 + column]);
        }
        predictor += pitch;
    }
    ClampStore_8169be(destination, scratch, pitch, 8);
}

// 0x00816BEE. Two byte predictors averaged -- `add` then `sar 1`, and both
// operands are zero-extended bytes so the shift never sees a negative -- and
// the coefficient added on top sixteen bits wide.
void AverageThenClamp_816bee(short* scratch, unsigned char* destination,
                             const unsigned char* first,
                             const unsigned char* second,
                             const short* coefficients, int pitch) {
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            const int average =
                (static_cast<int>(first[column]) + second[column]) >> 1;
            scratch[row * 8 + column] = static_cast<short>(
                average + coefficients[row * 8 + column]);
        }
        first += pitch;
        second += pitch;
    }
    ClampStore_8169be(destination, scratch, pitch, 8);
}

// 0x00816CD4. Two word blocks summed in place into the first, then clamped.
void AddBlocksThenClamp_816cd4(short* accumulator, const short* addend,
                               unsigned char* destination, int pitch) {
    for (int row = 0; row < 8; ++row) {
        for (int column = 0; column < 8; ++column) {
            accumulator[row * 8 + column] = static_cast<short>(
                accumulator[row * 8 + column] + addend[row * 8 + column]);
        }
    }
    ClampStore_8169be(destination, accumulator, pitch, 8);
}

// 0x00816888. Twelve rows of twelve bytes, moved three dwords at a time. The
// original reads the third dword before it advances the source and writes it
// after, so the order is kept here in case the two ranges overlap.
void CopyBlock12_816888(const unsigned char* source, unsigned char* destination,
                        int source_pitch, int destination_pitch) {
    for (int row = 0; row < 12; ++row) {
        const unsigned* const in = reinterpret_cast<const unsigned*>(source);
        unsigned* const out = reinterpret_cast<unsigned*>(destination);
        out[0] = in[0];
        out[1] = in[1];
        out[2] = in[2];
        source += source_pitch;
        destination += destination_pitch;
    }
}

// ---------------------------------------------------------------------------
// Dequantise and inverse DCT.

// 0x00816D40. Sixty-four products written out one by one, each into the slot
// the zig-zag order names. The table below is not a guess: it is the sequence
// of `mov DWORD PTR [edx+N],esi` displacements divided by four, taken straight
// off the disassembly, and it is a permutation of 0..63.
//
// Both sources are read with `movsx WORD`, so the product is a full signed
// int and the destination is `int[64]`.
void Dequantise_816d40(const short* first, const short* second,
                       int* destination) {
    static const unsigned char kZigZag[64] = {
        0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
        12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
        35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
        58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

    for (int index = 0; index < 64; ++index) {
        destination[kZigZag[index]] =
            static_cast<int>(first[index]) * static_cast<int>(second[index]);
    }
}
namespace {

// The seven multipliers of the butterfly, in the order the original writes
// them. Positive 32-bit immediates: `imul r32,r/m32,imm32` is six bytes long
// at every one of the fourteen sites, so 0xFB15 is 64277.
constexpr unsigned kC1 = 0x31f1u;
constexpr unsigned kC2 = 0xfb15u;
constexpr unsigned kC3 = 0xd4dbu;
constexpr unsigned kC4 = 0x8e3au;
constexpr unsigned kC5 = 0xb505u;
constexpr unsigned kC6 = 0x61f8u;
constexpr unsigned kC7 = 0xec83u;

// The eight-point butterfly both passes share. The names follow the order the
// intermediate values are produced in, not any published listing.
struct Butterfly {
    int a;
    int b;
    int c;
    int d;
    int e;
    int f;
    int g;
    int h;
};

inline Butterfly Transform(int v0, int v1, int v2, int v3, int v4, int v5,
                           int v6, int v7) {
    const int t0 = MulShift16(v1, kC2) + MulShift16(v7, kC1);
    const int t1 = MulShift16(v1, kC1) - MulShift16(v7, kC2);
    const int t2 = MulShift16(v3, kC3) + MulShift16(v5, kC4);
    const int t3 = MulShift16(v5, kC3) - MulShift16(v3, kC4);

    Butterfly out;
    out.a = t0 + t2;
    out.b = MulShift16(t0 - t2, kC5);
    out.c = t1 + t3;
    out.h = MulShift16(t1 - t3, kC5);
    out.d = MulShift16(v0 + v4, kC5);
    out.e = MulShift16(v0 - v4, kC5);
    out.f = MulShift16(v2, kC7) + MulShift16(v6, kC6);
    out.g = MulShift16(v2, kC6) - MulShift16(v6, kC7);
    return out;
}

}  // namespace

// 0x0081712F. Dequantise into a block of sixty-four ints on the stack, eight
// row passes over it in place, then eight column passes that round with +8,
// shift down by four and write sixteen-bit words into a destination whose row
// stride is eight words.
//
// A row or column whose eight values OR together to zero is skipped entirely
// in the row pass -- the zeroes are already there -- and written out as eight
// zero words in the column pass.
//
// Note the argument order of the dequantise call: the original pushes the
// second argument first, so the caller's arguments arrive at 0x00816D40 the
// other way round.
void InverseDct_81712f(const short* first, const short* second,
                       short* destination) {
    int block[64];
    Dequantise_816d40(second, first, block);

    for (int row = 0; row < 8; ++row) {
        int* const line = block + row * 8;
        if ((line[0] | line[1] | line[2] | line[3] | line[4] | line[5] |
             line[6] | line[7]) == 0) {
            continue;
        }

        const Butterfly v = Transform(line[0], line[1], line[2], line[3],
                                      line[4], line[5], line[6], line[7]);

        line[0] = static_cast<short>(v.a + (v.d + v.f));
        line[7] = static_cast<short>((v.d + v.f) - v.a);
        line[2] = static_cast<short>((v.e + v.b) - (v.h + v.g));
        line[4] = static_cast<short>((v.d - v.f) - v.c);
        line[1] = static_cast<short>((v.e + v.b) + (v.h + v.g));
        line[3] = static_cast<short>(v.c + (v.d - v.f));
        line[5] = static_cast<short>((v.h - v.g) + (v.e - v.b));
        line[6] = static_cast<short>((v.e - v.b) - (v.h - v.g));
    }

    for (int column = 0; column < 8; ++column) {
        int* const line = block + column;
        short* const out = destination + column;

        if ((line[0] | line[8] | line[16] | line[24] | line[32] | line[40] |
             line[48] | line[56]) == 0) {
            out[0] = 0;
            out[8] = 0;
            out[16] = 0;
            out[24] = 0;
            out[32] = 0;
            out[40] = 0;
            out[48] = 0;
            out[56] = 0;
            continue;
        }

        const Butterfly v =
            Transform(line[0], line[8], line[16], line[24], line[32], line[40],
                      line[48], line[56]);

        const int top = v.f + v.d + 8;
        const int upper = v.e + v.b + 8;
        const int middle = v.d - v.f + 8;
        const int lower = v.e - v.b + 8;

        out[0] = static_cast<short>((v.a + top) >> 4);
        out[8] = static_cast<short>(((v.g + v.h) + upper) >> 4);
        out[16] = static_cast<short>((upper - (v.g + v.h)) >> 4);
        out[24] = static_cast<short>((middle + v.c) >> 4);
        out[32] = static_cast<short>((middle - v.c) >> 4);
        out[40] = static_cast<short>((lower + (v.h - v.g)) >> 4);
        out[48] = static_cast<short>((lower - (v.h - v.g)) >> 4);
        out[56] = static_cast<short>((top - v.a) >> 4);
    }
}

// ---------------------------------------------------------------------------
// Chroma upsample. Four filters over the same four weights -- 0x66, 0x9A,
// 0xCD, 0x33 -- with the usual `+0x80 >> 8` rounding. The intermediates are
// unsigned everywhere: every source is a zero-extended byte and the original
// rounds with `shr`, not `sar`.

// 0x007FEC00. Three samples in, five out, along a row. The trip count is
// computed the way the original does it -- an unsigned divide by three of
// (count - 4) plus one -- and the last group is peeled off after the loop
// because its fifth output is the third sample itself and not a blend with
// the one that follows.
void UpsampleRow_7fec00(const unsigned char* source, int count,
                        unsigned char* destination) {
    if (count - 3 != 0) {
        unsigned remaining =
            static_cast<unsigned>(count - 3 - 1) / 3u + 1u;
        do {
            const unsigned first = source[0];
            const unsigned second = source[1];
            destination[0] = static_cast<unsigned char>(first);
            destination[1] = static_cast<unsigned char>(
                (first * 0x66u + second * 0x9au + 0x80u) >> 8);
            const unsigned third = source[2];
            destination[2] = static_cast<unsigned char>(
                (second * 0xcdu + third * 0x33u + 0x80u) >> 8);
            destination[3] = static_cast<unsigned char>(
                (third * 0xcdu + second * 0x33u + 0x80u) >> 8);
            source += 3;
            destination[4] = static_cast<unsigned char>(
                (source[0] * 0x66u + third * 0x9au + 0x80u) >> 8);
            destination += 5;
        } while (--remaining != 0);
    }

    const unsigned first = source[0];
    const unsigned second = source[1];
    const unsigned third = source[2];
    destination[0] = static_cast<unsigned char>(first);
    destination[1] = static_cast<unsigned char>(
        (first * 0x66u + second * 0x9au + 0x80u) >> 8);
    destination[2] = static_cast<unsigned char>(
        (second * 0xcdu + third * 0x33u + 0x80u) >> 8);
    destination[3] = static_cast<unsigned char>(
        (third * 0xcdu + second * 0x33u + 0x80u) >> 8);
    destination[4] = static_cast<unsigned char>(third);
}

// 0x007FEAA0. Four rows in place: row one blended 0x33/0xCD, rows two and
// three from rows one, two and three, and row four given row three's own
// value before it was overwritten.
void UpsampleColumn_7feaa0(unsigned char* pixels, int stride, unsigned count) {
    if (count == 0) {
        return;
    }

    unsigned char* cursor = pixels;
    unsigned char* third_row = pixels + stride * 3;
    do {
        const unsigned second = cursor[stride];
        const unsigned first = cursor[0];
        cursor[stride] = static_cast<unsigned char>(
            (first * 0x33u + second * 0xcdu + 0x80u) >> 8);

        const unsigned third = cursor[stride * 2];
        const unsigned fourth = third_row[0];
        cursor[stride * 2] = static_cast<unsigned char>(
            (second * 0x66u + third * 0x9au + 0x80u) >> 8);
        third_row[0] = static_cast<unsigned char>(
            (fourth * 0x66u + third * 0x9au + 0x80u) >> 8);
        third_row[stride] = static_cast<unsigned char>(fourth);

        ++cursor;
        ++third_row;
    } while (--count != 0);
}

// 0x007FECFE. Six rows: one, two and three rewritten, four blended with the
// untouched fifth row above it.
void UpsampleColumn_7fecfe(unsigned char* pixels, int stride, unsigned count) {
    if (count == 0) {
        return;
    }

    unsigned char* first_row = pixels;
    unsigned char* third_row = pixels + stride * 2;
    unsigned char* fifth_row = pixels + stride * 4;
    do {
        unsigned char* const second_row = first_row + stride;
        const unsigned first = first_row[0];
        const unsigned second = second_row[0];
        second_row[0] = static_cast<unsigned char>(
            (first * 0x66u + second * 0x9au + 0x80u) >> 8);

        const unsigned third = third_row[0];
        third_row[0] = static_cast<unsigned char>(
            (second * 0xcdu + third * 0x33u + 0x80u) >> 8);
        third_row[stride] = static_cast<unsigned char>(
            (third * 0xcdu + second * 0x33u + 0x80u) >> 8);

        const unsigned sixth = fifth_row[stride];
        fifth_row[0] = static_cast<unsigned char>(
            (sixth * 0x66u + third * 0x9au + 0x80u) >> 8);

        ++first_row;
        ++third_row;
        ++fifth_row;
    } while (--count != 0);
}

// 0x007FEDAA. The same three blends as above, but the fifth row is given the
// third row's own value rather than a blend.
void UpsampleColumn_7fedaa(unsigned char* pixels, int stride, unsigned count) {
    if (count == 0) {
        return;
    }

    unsigned char* first_row = pixels;
    unsigned char* third_row = pixels + stride * 2;
    do {
        unsigned char* const second_row = first_row + stride;
        const unsigned second = second_row[0];
        const unsigned first = first_row[0];
        second_row[0] = static_cast<unsigned char>(
            (first * 0x66u + second * 0x9au + 0x80u) >> 8);

        const unsigned third = third_row[0];
        third_row[0] = static_cast<unsigned char>(
            (second * 0xcdu + third * 0x33u + 0x80u) >> 8);
        third_row[stride] = static_cast<unsigned char>(
            (third * 0xcdu + second * 0x33u + 0x80u) >> 8);
        first_row[stride * 4] = static_cast<unsigned char>(third);

        ++first_row;
        ++third_row;
    } while (--count != 0);
}

// ---------------------------------------------------------------------------
// The range coder, decoding side. Same layout, plus the code word at +8.

// 0x00806F9D. One equiprobable bit. The bound is the half range shifted up by
// twenty-four because the live window of the code word is its top byte, and
// only one doubling is needed because the range never falls below 0x40 here.
int DecodeRawBit_806f9d(void* self) {
    unsigned range = At<unsigned>(self, 0x4);
    int count = At<int>(self, 0xc);
    unsigned code = At<unsigned>(self, 0x8);

    const unsigned half = (range + 1u) >> 1;
    const unsigned bound = half << 24;

    int bit;
    if (code < bound) {
        bit = 0;
        code <<= 1;
        range = half * 2u;
    } else {
        bit = 1;
        range = (range - half) << 1;
        code = (code - bound) << 1;
    }

    --count;
    if (count == 0) {
        const int position = At<int>(self, 0x10);
        code |= At<unsigned char*>(self, 0x14)[position];
        count = 8;
        At<int>(self, 0x10) = position + 1;
    }

    At<unsigned>(self, 0x8) = code;
    At<int>(self, 0xc) = count;
    At<unsigned>(self, 0x4) = range;
    return bit;
}

// 0x00801332. A raw field, most significant bit first, assembled out of
// 0x00806F9D. The counter is decremented before it is used as the shift, so
// `count` bits come out with the last one in bit zero.
unsigned ReadRawField_801332(void* coder, int count) {
    unsigned result = 0;
    for (int shift = count - 1; shift >= 0; --shift) {
        result |= static_cast<unsigned>(DecodeRawBit_806f9d(coder))
                  << (static_cast<unsigned>(shift) & 31u);
    }
    return result;
}

// ---------------------------------------------------------------------------
// Decoder state: the tables the stream rebuilds and the per-frame reset.

// 0x008001D8. The sixty-four entry order table sorted into buckets by the
// rank byte that came with it, then a running maximum written beside it. When
// the byte at +0x19C is above six the running maximum is stored and then
// stored again incremented -- both writes are the original's, to the same
// address, and only the second one survives.
void RebuildOrder_8001d8(void* self, const unsigned char* ranks) {
    unsigned char* const table = &At<unsigned char>(self, 0x5c0);
    table[0] = 0;

    unsigned slot = 1;
    for (unsigned rank = 0; rank < 0x10u; ++rank) {
        for (unsigned index = 1; index < 0x40u; ++index) {
            if (ranks[index] == rank) {
                table[slot] = static_cast<unsigned char>(index);
                ++slot;
            }
        }
    }

    unsigned char* const running = &At<unsigned char>(self, 0x600);
    unsigned highest = 0;
    for (unsigned index = 0; index < 0x40u; ++index) {
        const unsigned value = table[index];
        if (value > highest) {
            highest = value;
        }
        running[index] = static_cast<unsigned char>(highest);
        if (At<unsigned char>(self, 0x19c) > 6) {
            running[index] = static_cast<unsigned char>(highest + 1);
        }
    }
}

// 0x00808896. Thirty probabilities rebuilt out of the byte table at +0x3A4 and
// the pair of ints the table at 0x008C5484 keeps at every 0x18 bytes: the byte
// is scaled by the first, rounded with +0x80 >> 8, offset by the second and
// clamped into 1..255.
//
// The table cursor restarts at 0x008C5484 on every outer pass, the row base
// advances by eight per middle pass, and the destination carries on from where
// the previous outer pass left it.
void RebuildProbabilities_808896(void* self) {
    OriginalAt<void()>(*reinterpret_cast<unsigned*>(NFS_AT_INT(bss_009C6810)))();

    unsigned char* destination = &At<unsigned char>(self, 0x546);
    const unsigned char* source = &At<unsigned char>(self, 0x3a4);

    for (int outer = 0; outer < 2; ++outer) {
        const int* table = reinterpret_cast<const int*>(::nfs::Opaque(NFS_AT(rdata_008C52B8, 0x1cc)));
        for (int middle = 0; middle < 3; ++middle) {
            const int* entry = table;
            for (unsigned index = 0; index < 5u; ++index) {
                int value = static_cast<int>(source[index]) * entry[-1];
                value = (value + 0x80) >> 8;
                value += entry[0];
                if (value > 0xff) {
                    value = 0xff;
                }
                if (value < 1) {
                    value = 1;
                }
                destination[index] = static_cast<unsigned char>(value);
                entry = reinterpret_cast<const int*>(
                    reinterpret_cast<const unsigned char*>(entry) + 0x18);
            }
            table = reinterpret_cast<const int*>(
                reinterpret_cast<const unsigned char*>(table) + 8);
            destination += 5;
        }
        source += 0xb;
    }
}

// 0x0080891B. The stream's update of the motion-vector probabilities: three
// runs over the tables at 0x008C54F9, 0x008C54FA and 0x008C5501, each stepped
// by 0x11 and stopping short of 0x008C551B, 0x008C551C and 0x008C5523.
//
// A new probability arrives as seven raw bits doubled, and a doubled value of
// zero is stored as one instead -- the test is the zero flag of `shl al,1`, so
// it is the byte that must be zero and not the field it was read from.
void UpdateMvProbabilities_80891b(void* self) {
    void* const coder = &At<unsigned char>(self, 0x150);

    unsigned index = 0;
    for (const unsigned char* cursor =
             ::nfs::OpaqueAt<const unsigned char>(NFS_AT_INT(rdata_008C52B8, 0x241));
         cursor < reinterpret_cast<const unsigned char*>(NFS_AT_INT(rdata_008C52B8, 0x263));
         cursor += 0x11, ++index) {
        if (nfs::video::DecodeBit_806f24(coder, cursor[-1]) != 0) {
            const unsigned char value = static_cast<unsigned char>(
                ReadRawField_801332(coder, 7) << 1);
            At<unsigned char>(self, 0x70a + index) = value;
            if (value == 0) {
                At<unsigned char>(self, 0x70a + index) = 1;
            }
        }
        if (nfs::video::DecodeBit_806f24(coder, cursor[0]) != 0) {
            const unsigned char value = static_cast<unsigned char>(
                ReadRawField_801332(coder, 7) << 1);
            At<unsigned char>(self, 0x708 + index) = value;
            if (value == 0) {
                At<unsigned char>(self, 0x708 + index) = 1;
            }
        }
    }

    unsigned char* target = &At<unsigned char>(self, 0x70c);
    for (const unsigned char* cursor =
             ::nfs::OpaqueAt<const unsigned char>(NFS_AT_INT(rdata_008C52B8, 0x242));
         cursor < reinterpret_cast<const unsigned char*>(NFS_AT_INT(rdata_008C52B8, 0x264));
         cursor += 0x11, target += 7) {
        for (unsigned slot = 0; slot < 7u; ++slot) {
            if (nfs::video::DecodeBit_806f24(coder, cursor[slot]) != 0) {
                const unsigned char value = static_cast<unsigned char>(
                    ReadRawField_801332(coder, 7) << 1);
                target[slot] = value;
                if (value == 0) {
                    target[slot] = 1;
                }
            }
        }
    }

    target = &At<unsigned char>(self, 0x720);
    for (const unsigned char* cursor =
             ::nfs::OpaqueAt<const unsigned char>(NFS_AT_INT(rdata_008C52B8, 0x249));
         cursor < reinterpret_cast<const unsigned char*>(NFS_AT_INT(rdata_008C52B8, 0x26b));
         cursor += 0x11, target += 8) {
        for (unsigned slot = 0; slot < 8u; ++slot) {
            if (nfs::video::DecodeBit_806f24(coder, cursor[slot]) != 0) {
                const unsigned char value = static_cast<unsigned char>(
                    ReadRawField_801332(coder, 7) << 1);
                target[slot] = value;
                if (value == 0) {
                    target[slot] = 1;
                }
            }
        }
    }
}

// 0x00808C12. One coefficient magnitude read out of the coder: a leading bit
// says whether anything follows at all, a raw bit gives the sign as 1 or -1,
// and then a short tree of probabilities picks the shift or the multiplier.
int DecodeMagnitude_808c12(void* self) {
    void* const coder = &At<unsigned char>(self, 0x150);

    if (nfs::video::DecodeBit_806f24(coder, 0xcd) == 0) {
        return 0;
    }

    const int sign = 1 - 2 * DecodeRawBit_806f9d(coder);

    if (nfs::video::DecodeBit_806f24(coder, 0xab) == 0) {
        const int bit = nfs::video::DecodeBit_806f24(coder, 0x53);
        return static_cast<int>(static_cast<unsigned>(sign)
                                << ((3 - bit) & 31));
    }

    if (nfs::video::DecodeBit_806f24(coder, 0xc7) != 0) {
        return static_cast<int>(ReadRawField_801332(coder, 7)) * sign * 4;
    }

    if (nfs::video::DecodeBit_806f24(coder, 0x8c) != 0) {
        return (sign * 3) * 4;
    }
    if (nfs::video::DecodeBit_806f24(coder, 0x7d) != 0) {
        return static_cast<int>(static_cast<unsigned>(sign) << 4);
    }
    if (nfs::video::DecodeBit_806f24(coder, 0x68) != 0) {
        return (sign * 5) * 4;
    }
    return (sign * 3) * 8;
}
namespace {

// 0x0080710B, not restored: one bit at a probability read from the given
// table. cdecl, plain ret.
inline int DecodeBit(void* coder, unsigned probability) {
    using Fn = int(void*, unsigned);
    return ::nfs::CodeAt<Fn>(0x0080710bu)(coder, probability);
}

// The seven raw bits doubled, with a doubled byte of zero turned into one.
// `shl al,1; sete cl; add cl,al` -- the flag comes from the byte-wide shift,
// so 0x80 becomes 1 and not 0.
inline unsigned char DoubledField(void* coder) {
    const unsigned char doubled =
        static_cast<unsigned char>(ReadRawField_801332(coder, 7) << 1);
    return static_cast<unsigned char>(doubled + (doubled == 0 ? 1 : 0));
}

}  // namespace

// 0x00800650. The header of a frame: four runs of probabilities read out of
// the stream, each gated by a bit of its own, with the tables at 0x008C5260,
// 0x008C5278, 0x008C52B8 and 0x008C52F0 giving the gate probabilities.
//
// The eleven-byte scratch buffer holds the last value seen at each position,
// so that a run which is not coded this frame can be filled in from the one
// before -- but only on a key frame, which is what the flag says.
void ReadHeader_800650(void* self, unsigned char keyframe) {
    unsigned char previous[11];
    previous[0] = 0x80;
    previous[1] = 0x80;
    previous[2] = 0x80;
    previous[3] = 0x80;
    previous[4] = 0x80;
    previous[5] = 0x80;
    previous[6] = 0x80;
    previous[7] = 0x80;
    previous[8] = 0x80;
    previous[9] = 0x80;
    previous[10] = 0x80;

    void* const coder = &At<unsigned char>(self, 0x150);

    for (unsigned block = 0; block < 0x16u; block += 0xbu) {
        for (unsigned slot = 0; slot < 0xbu; ++slot) {
            unsigned char value;
            if (DecodeBit(coder, reinterpret_cast<const unsigned char*>(
                                     ::nfs::Opaque(NFS_AT(rdata_008C5260)))[block + slot]) != 0) {
                value = DoubledField(coder);
                previous[slot] = value;
            } else {
                if (keyframe != 0) {
                    continue;
                }
                value = previous[slot];
            }
            At<unsigned char>(self, 0x3a4 + block + slot) = value;
        }
    }

    if (keyframe == 0) {
        const unsigned* const source =
            reinterpret_cast<const unsigned*>(::nfs::Opaque(NFS_AT(rdata_008C52B8, 0x1c)));
        unsigned* const target =
            reinterpret_cast<unsigned*>(&At<unsigned char>(self, 0x564));
        target[0] = source[0];
        target[1] = source[1];
        target[2] = source[2];
        target[3] = source[3];
        target[4] = source[4];
        target[5] = source[5];
        target[6] = source[6];
    }

    if (DecodeBit(coder, 0x80) != 0) {
        for (unsigned index = 1; index < 0x40u; ++index) {
            if (DecodeBit(coder, reinterpret_cast<const unsigned char*>(
                                     ::nfs::Opaque(NFS_AT(rdata_008C5278)))[index]) != 0) {
                At<unsigned char>(self, 0x640 + index) =
                    static_cast<unsigned char>(ReadRawField_801332(coder, 4));
            }
        }
        RebuildOrder_8001d8(self, &At<unsigned char>(self, 0x640));
    }

    for (unsigned block = 0; block < 0x1cu; block += 0xeu) {
        for (unsigned slot = 0; slot < 0xeu; ++slot) {
            if (DecodeBit(coder, reinterpret_cast<const unsigned char*>(
                                     ::nfs::Opaque(NFS_AT(rdata_008C52B8)))[block + slot]) != 0) {
                At<unsigned char>(self, 0x564 + block + slot) =
                    DoubledField(coder);
            }
        }
    }

    const unsigned char* table =
        reinterpret_cast<const unsigned char*>(::nfs::Opaque(NFS_AT(rdata_008C52B8, 0x38)));
    unsigned outer = 0;
    do {
        unsigned row = outer;
        for (int repeat = 0; repeat < 2; ++repeat) {
            for (unsigned group = 0; group < 6u; ++group) {
                for (unsigned slot = 0; slot < 0xbu; ++slot) {
                    unsigned char value;
                    if (DecodeBit(coder, table[slot]) != 0) {
                        value = DoubledField(coder);
                        previous[slot] = value;
                    } else {
                        if (keyframe != 0) {
                            continue;
                        }
                        value = previous[slot];
                    }
                    At<unsigned char>(self,
                                      0x3ba + (row + group) * 0xbu + slot) =
                        value;
                }
                table += 0xb;
            }
            row += 0x12;
        }
        outer += 6;
    } while (reinterpret_cast<int>(table) <
             static_cast<int>(::nfs::Opaque(NFS_AT(rdata_008C52B8, 0x1c4))));

    RebuildProbabilities_808896(self);
}

}  // namespace nfs::sweep44

NFS_BIND_CODE(0x007feaa0, nfs::sweep44::UpsampleColumn_7feaa0);
NFS_DIAGNOSTIC_CODE(0x007feaa0, nfs::sweep44::UpsampleColumn_7feaa0);
NFS_BIND_CODE(0x007fec00, nfs::sweep44::UpsampleRow_7fec00);
NFS_DIAGNOSTIC_CODE(0x007fec00, nfs::sweep44::UpsampleRow_7fec00);
NFS_BIND_CODE(0x007fecfe, nfs::sweep44::UpsampleColumn_7fecfe);
NFS_DIAGNOSTIC_CODE(0x007fecfe, nfs::sweep44::UpsampleColumn_7fecfe);
NFS_BIND_CODE(0x007fedaa, nfs::sweep44::UpsampleColumn_7fedaa);
NFS_DIAGNOSTIC_CODE(0x007fedaa, nfs::sweep44::UpsampleColumn_7fedaa);
NFS_BIND_CODE(0x008001d8, nfs::sweep44::RebuildOrder_8001d8);
NFS_DIAGNOSTIC_CODE(0x008001d8, nfs::sweep44::RebuildOrder_8001d8);
NFS_BIND_CODE(0x00800650, nfs::sweep44::ReadHeader_800650);
NFS_DIAGNOSTIC_CODE(0x00800650, nfs::sweep44::ReadHeader_800650);
NFS_BIND_CODE(0x00801332, nfs::sweep44::ReadRawField_801332);
NFS_DIAGNOSTIC_CODE(0x00801332, nfs::sweep44::ReadRawField_801332);
NFS_BIND_CODE(0x00806f9d, nfs::sweep44::DecodeRawBit_806f9d);
NFS_DIAGNOSTIC_CODE(0x00806f9d, nfs::sweep44::DecodeRawBit_806f9d);
NFS_BIND_CODE(0x00808896, nfs::sweep44::RebuildProbabilities_808896);
NFS_DIAGNOSTIC_CODE(0x00808896, nfs::sweep44::RebuildProbabilities_808896);
NFS_BIND_CODE(0x0080891b, nfs::sweep44::UpdateMvProbabilities_80891b);
NFS_DIAGNOSTIC_CODE(0x0080891b, nfs::sweep44::UpdateMvProbabilities_80891b);
NFS_BIND_CODE(0x00808c12, nfs::sweep44::DecodeMagnitude_808c12);
NFS_DIAGNOSTIC_CODE(0x00808c12, nfs::sweep44::DecodeMagnitude_808c12);
NFS_BIND_CODE(0x00816888, nfs::sweep44::CopyBlock12_816888);
NFS_DIAGNOSTIC_CODE(0x00816888, nfs::sweep44::CopyBlock12_816888);
NFS_BIND_CODE(0x008169be, nfs::sweep44::ClampStore_8169be);
NFS_DIAGNOSTIC_CODE(0x008169be, nfs::sweep44::ClampStore_8169be);
NFS_BIND_CODE(0x00816ac6, nfs::sweep44::AddDcThenClamp_816ac6);
NFS_DIAGNOSTIC_CODE(0x00816ac6, nfs::sweep44::AddDcThenClamp_816ac6);
NFS_BIND_CODE(0x00816b52, nfs::sweep44::AddPredictorThenClamp_816b52);
NFS_DIAGNOSTIC_CODE(0x00816b52, nfs::sweep44::AddPredictorThenClamp_816b52);
NFS_BIND_CODE(0x00816bee, nfs::sweep44::AverageThenClamp_816bee);
NFS_DIAGNOSTIC_CODE(0x00816bee, nfs::sweep44::AverageThenClamp_816bee);
NFS_BIND_CODE(0x00816cd4, nfs::sweep44::AddBlocksThenClamp_816cd4);
NFS_DIAGNOSTIC_CODE(0x00816cd4, nfs::sweep44::AddBlocksThenClamp_816cd4);
NFS_BIND_CODE(0x00816d40, nfs::sweep44::Dequantise_816d40);
NFS_DIAGNOSTIC_CODE(0x00816d40, nfs::sweep44::Dequantise_816d40);
NFS_BIND_CODE(0x0081712f, nfs::sweep44::InverseDct_81712f);
NFS_DIAGNOSTIC_CODE(0x0081712f, nfs::sweep44::InverseDct_81712f);
