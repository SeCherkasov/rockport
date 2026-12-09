#include "game/video/decoder/vp6_decoder_routines.h"
#include "game/video/vp6/vp6_frame_filters.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_filter_coefficient_catalog.h"
#include "game/video/vp6/vp6_frame_filter_tables.h"

// FilterFrame, EA library unit 16.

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

// The block copy stored at 0x009C680C: cdecl, three stack words.
using BlockCopy8057afFn = void(const unsigned char* source,
                               unsigned char* target, unsigned stride);

// Block thresholds of one mode, compared signed against the block's
// accumulator at [context+0x28].
struct Limits8057af {
    int copy;    // at or below: copied (frame -0x34)
    int light;   // at or below: the light filter at 0x009C6ABC (-0x30)
    int heavy;   // above, with [context+8] above 5: filtered again (-0x40)
    int spread;  // a neighbour above it: two more passes (-0x24)
};

void Light8057af(void* context, const unsigned char* source,
                 unsigned char* target, unsigned stride, int quantiser,
                 const int* strengths) {
    ::nfs::video::Vp6DecoderRoutines::Current().copyFilteredBlock(
        context, source, target, static_cast<int>(stride), quantiser, strengths);
}

void Heavy8057af(void* context, const unsigned char* source,
                 unsigned char* target, unsigned stride, int quantiser,
                 const int* strengths) {
    ::nfs::video::Vp6DecoderRoutines::Current().smoothWeightedBlock(
        context, source, target, static_cast<int>(stride), quantiser, strengths);
}

// The choice shared by all four passes when the strong test fails: above
// `light` the filter at 0x009C6ADC, above `copy` the one at 0x009C6ABC,
// otherwise the block is copied.
void Graded8057af(void* context, const unsigned char* source,
                  unsigned char* target, unsigned stride, int value,
                  const Limits8057af& limits, int quantiser,
                  const int* strengths) {
    if (value > limits.light) {
        Heavy8057af(context, source, target, stride, quantiser, strengths);
    } else if (value > limits.copy) {
        Light8057af(context, source, target, stride, quantiser, strengths);
    } else {
        Global<BlockCopy8057afFn*>(NFS_AT(bss_009C680C))(source, target, stride);
    }
}

// The luma: `rows` rows of `columns` blocks, eight bytes wide and
// eight `stride` lines apart. A block above `heavy` (with [context+8]
// above 5) is filtered once, and twice more when a neighbour left, right,
// below or above is above `spread` (tested in that order, 0x008058C4).
void LumaField8057af(void* context, const unsigned char* source,
                     unsigned char* target, unsigned stride, unsigned rows,
                     unsigned columns, unsigned& index,
                     const Limits8057af& limits, int quantiser,
                     const int* strengths) {
    for (unsigned row = 0; row < rows; ++row) {
        const unsigned char* in = source;
        unsigned char* out = target;
        for (unsigned column = 0; column < columns; ++column) {
            const int value = At<const int*>(context, 0x28)[index];
            if (At<int>(context, 0x8) > 5 && value > limits.heavy) {
                Heavy8057af(context, in, out, stride, quantiser, strengths);
                const int* const sums = At<const int*>(context, 0x28);
                const int spread = limits.spread;
                if ((column > 0 && sums[index - 1] > spread) ||
                    (column + 1 < columns && sums[index + 1] > spread) ||
                    (row + 1 < rows && sums[index + columns] > spread) ||
                    (row > 0 && sums[index - columns] > spread)) {
                    Heavy8057af(context, in, out, stride, quantiser,
                                strengths);
                    Heavy8057af(context, in, out, stride, quantiser,
                                strengths);
                }
            } else {
                Graded8057af(context, in, out, stride, value, limits,
                             quantiser, strengths);
            }
            ++index;
            in += 8;
            out += 8;
        }
        source += stride * 8u;
        target += stride * 8u;
    }
}

// One chroma plane: a block above `spread` (with [context+8] above 5) is
// filtered three times running, the rest graded as in the luma.
// Below mode 5 (signed `jge` at 0x00805A0F) the quantiser is first replaced
// by the block's own from [context+0x24], and the replacement is kept for
// the blocks that follow.
void ChromaPlane8057af(void* context, const unsigned char* source,
                       unsigned char* target, unsigned stride, unsigned rows,
                       unsigned columns, unsigned& index,
                       const Limits8057af& limits, int& quantiser,
                       const int* strengths) {
    for (unsigned row = rows; row != 0; --row) {
        const unsigned char* in = source;
        unsigned char* out = target;
        for (unsigned column = columns; column != 0; --column) {
            const int value = At<const int*>(context, 0x28)[index];
            if (At<int>(context, 0x0) < 5) {
                quantiser = At<const int*>(context, 0x24)[index];
            }
            if (At<int>(context, 0x8) > 5 && value > limits.spread) {
                Heavy8057af(context, in, out, stride, quantiser, strengths);
                Heavy8057af(context, in, out, stride, quantiser, strengths);
                Heavy8057af(context, in, out, stride, quantiser, strengths);
            } else {
                Graded8057af(context, in, out, stride, value, limits,
                             quantiser, strengths);
            }
            ++index;
            in += 8;
            out += 8;
        }
        source += stride * 8u;
        target += stride * 8u;
    }
}

}  // namespace

// 0x008057AF, 1076 bytes. The progressive sibling of 0x00805BE3: the same
// thresholds (0x180 / 0x900 / 0xB40 / 0x1680 from mode 5, signed `jl` at
// 0x008057C6, else 0x800 / 0x7800 / 0x16800 / 0x1E000) and strength tables
// (0x0090ABB8, 0x0090AAB8 from mode 2, 0x009C66E0), one running block
// index into [context+0x28]. The luma at +0x78 is one pass of [+0x94] block
// rows and [+0x90] columns with the line +0x98 as stride; the chroma planes
// at +0x7C and +0x80 follow with half the rows, columns and stride (`shr` at
// 0x008059C6). The quantiser starts as [context+0x0C] (0x008057BA). Called
// as the finishing pass by 0x007FCC70. Cdecl, three stack words, bare
// `ret`.
void Vp6FrameFilters::FilterProgressiveFrame(void* context, const unsigned char* source,
                        unsigned char* target) {
    int quantiser = At<int>(context, 0xc);
    Limits8057af limits;
    const int mode = At<int>(context, 0x0);
    if (mode >= 5) {
        limits.copy = 0x180;
        limits.light = 0x900;
        limits.heavy = 0xb40;
        limits.spread = 0x1680;
    } else {
        limits.copy = 0x800;
        limits.light = 0x7800;
        limits.heavy = 0x16800;
        limits.spread = 0x1e000;
    }
    const int* strengths;
    if (mode >= 5) {
        strengths = FilterCoefficientCatalog().PostFilterStrengths(Vp6FilterCoefficientCatalog::PostFilterMode::Mode5);
    } else if (mode >= 2) {
        strengths = FilterCoefficientCatalog().PostFilterStrengths(Vp6FilterCoefficientCatalog::PostFilterMode::Mode2);
    } else {
        strengths = FrameFilterTables().legacyPostFilterStrengths;
    }
    unsigned index = 0;
    const unsigned columns = At<unsigned>(context, 0x90);
    const unsigned rows = At<unsigned>(context, 0x94);
    const unsigned stride = At<unsigned>(context, 0x98);
    const unsigned luma = At<unsigned>(context, 0x78);
    LumaField8057af(context, source + luma, target + luma, stride, rows,
                    columns, index, limits, quantiser, strengths);
    const unsigned blue = At<unsigned>(context, 0x7c);
    ChromaPlane8057af(context, source + blue, target + blue, stride >> 1,
                      rows >> 1, columns >> 1, index, limits, quantiser,
                      strengths);
    const unsigned red = At<unsigned>(context, 0x80);
    ChromaPlane8057af(context, source + red, target + red, stride >> 1,
                      rows >> 1, columns >> 1, index, limits, quantiser,
                      strengths);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008057af, nfs::video::Vp6FrameFilters::FilterProgressiveFrame);
NFS_DIAGNOSTIC_CODE(0x008057af, nfs::video::Vp6FrameFilters::FilterProgressiveFrame);
