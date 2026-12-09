#include "game/video/vp6/vp6_frame_filters.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
unsigned BlockSpread_81922b(const unsigned char* block, int pitch);
void Predict_819507(void* decoder, unsigned char* reference, int x, int y);
}  // namespace nfs::video



// PredictBlock, EA library unit 16.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00819507 -- builds the bordered copy of the reference block at
// [decoder+0x294] around (base, x, y). Cdecl, four stack words.
// 0x0081922B -- a measure of the 8x8 block at `source`. Cdecl, two words.
// The slot at 0x009C681C: the two-point interpolating predictor. Cdecl,
// seven stack words.
using Blend8076a3Fn = void(const unsigned char* first,
                           const unsigned char* second, unsigned char* target,
                           int stride, int xFraction, int yFraction,
                           int filter);
// The slot at 0x009C6818: the plain 8x8 copy. Cdecl, three stack words.
using Copy8076a3Fn = void(const unsigned char* source, unsigned char* target,
                          int stride);

// +1 for a positive component, -1 otherwise (`setg` over a 16-bit compare,
// then `lea [x+x*2-1]` / `lea [x+x-1]`).
inline int Sign8076a3(short component) {
    return component > 0 ? 1 : -1;
}

}  // namespace

// 0x008076A3, 626 bytes. Predicts one 8x8 block of the decoder at `decoder`
// into `target` from its motion vector, the 16-bit pair at
// [decoder+0x24+block*4]. The reference frame is [+0x24C] when the table
// 0x008C4D50 has 2 for the frame kind at +0x08, else [+0x254]. With the
// flags at +0x19D and +0x4538 both set the block is first copied with a
// border by 0x00819507 and read from [+0x294] at offset 0x22, stride 16;
// otherwise it is read in place at [+0x70] plus the whole-pel vector (the
// components rounded toward zero by the shift at +0x7C, rows times +0x88)
// with the stride at +0x74. The fractional parts (masked with +0x80) move
// the second point one pel toward the vector's sign; with none the block
// is copied (0x009C6818), else blended (0x009C681C). For the four luma
// blocks the fractions are doubled and the filter flag comes from the mode
// byte +0x696: 1 filters; 2 does not when +0x697 is set and a component
// exceeds 4 << (+0x697 - 1) (unsigned `ja` at 0x00807857), and otherwise
// filters when +0x698 is zero or not above the measure of 0x0081922B
// (`sbb`/`inc` at 0x008078A2); anything else does not. Called by 0x007FFF3E and
// 0x00807915, which do not read the answer. Cdecl, three stack words, bare
// `ret`.
void Vp6FrameFilters::PredictMotionBlock(void* decoder, unsigned char* target, int block) {
    unsigned char* reference = At<unsigned char*>(decoder, 0x254);
    const int kind = At<int>(decoder, 0x8);
    int mask = At<int>(decoder, 0x80);
    if (reinterpret_cast<const int*>(NFS_AT(rdata_008C4D50))[kind] == 2) {
        reference = At<unsigned char*>(decoder, 0x24c);
    }
    const unsigned vector = 0x24u + static_cast<unsigned>(block) * 4u;
    const unsigned char* base;
    short x;
    short y;
    int first;
    int second;
    int stride;
    int xFraction;
    int yFraction;
    if (At<unsigned char>(decoder, 0x19d) != 0 &&
        At<unsigned char>(decoder, 0x4538) != 0) {
        Predict_819507(
            decoder, reference + At<int>(decoder, 0x70),
            At<short>(decoder, vector), At<short>(decoder, vector + 2u));
        x = At<short>(decoder, vector);
        y = At<short>(decoder, vector + 2u);
        mask = At<int>(decoder, 0x80);
        base = At<unsigned char*>(decoder, 0x294);
        first = 0x22;
        second = 0x22;
        xFraction = mask & x;
        yFraction = mask & y;
        stride = 0x10;
    } else {
        x = At<short>(decoder, vector);
        y = At<short>(decoder, vector + 2u);
        const int wideX = x;
        const int wideY = y;
        yFraction = wideY & mask;
        const int shift = At<int>(decoder, 0x7c);
        const int row = (wideY + ((wideY >> 31) & mask)) >> shift;
        xFraction = wideX & mask;
        const int column = (wideX + ((wideX >> 31) & mask)) >> shift;
        stride = At<int>(decoder, 0x74);
        base = reference + (row * At<int>(decoder, 0x88) + column +
                            At<int>(decoder, 0x70));
        first = 0;
        second = 0;
    }
    if (xFraction != 0) {
        second += Sign8076a3(x);
    }
    if (yFraction != 0) {
        second += Sign8076a3(y) * stride;
    }
    if (first == second) {
        Global<Copy8076a3Fn*>(NFS_AT(bss_009C6818))(base + first, target, stride);
        return;
    }
    if (block >= 4) {
        Global<Blend8076a3Fn*>(NFS_AT(bss_009C681C))(base + first, base + second,
                                            target, stride, xFraction,
                                            yFraction, 0);
        return;
    }
    yFraction <<= 1;
    xFraction <<= 1;
    int filter;
    if (At<unsigned char>(decoder, 0x19d) == 0) {
        filter = 0;
    } else {
        const unsigned char mode = At<unsigned char>(decoder, 0x696);
        if (mode != 2) {
            filter = mode == 1 ? 1 : 0;
        } else {
            const unsigned char bits = At<unsigned char>(decoder, 0x697);
            unsigned limit;
            if (bits > 0) {
                limit = (1u << ((bits - 1u) & 31u)) << 2;
            } else {
                limit = 0x80;
            }
            const int wideX = x;
            const int wideY = y;
            const unsigned absX = static_cast<unsigned>(
                wideX < 0 ? -wideX : wideX);
            const unsigned absY = static_cast<unsigned>(
                wideY < 0 ? -wideY : wideY);
            if (At<unsigned char>(decoder, 0x697) != 0 &&
                (absX > limit || absY > limit)) {
                filter = 0;
            } else if (At<unsigned>(decoder, 0x698) == 0) {
                filter = 1;
            } else {
                const unsigned measure =
                    BlockSpread_81922b(
                        base + first, stride);
                filter = measure >= At<unsigned>(decoder, 0x698) ? 1 : 0;
            }
        }
    }
    Global<Blend8076a3Fn*>(NFS_AT(bss_009C681C))(base + first, base + second, target,
                                        stride, xFraction, yFraction,
                                        filter);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008076a3, nfs::video::Vp6FrameFilters::PredictMotionBlock);
NFS_DIAGNOSTIC_CODE(0x008076a3, nfs::video::Vp6FrameFilters::PredictMotionBlock);
