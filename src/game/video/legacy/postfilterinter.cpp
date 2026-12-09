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
using BlockCopy805be3Fn = void(const unsigned char* source,
                               unsigned char* target, unsigned stride);

// Block thresholds of one mode, compared signed against the block's
// accumulator at [context+0x28].
struct Limits805be3 {
    int copy;    // at or below: copied (frame -0x34)
    int light;   // at or below: the light filter at 0x009C6ABC (-0x30)
    int heavy;   // above, with [context+8] above 5: filtered again (-0x40)
    int spread;  // a neighbour above it: two more passes (-0x24)
};

void Light805be3(void* context, const unsigned char* source,
                 unsigned char* target, unsigned stride, int quantiser,
                 const int* strengths) {
    ::nfs::video::Vp6DecoderRoutines::Current().copyFilteredBlock(
        context, source, target, static_cast<int>(stride), quantiser, strengths);
}

void Heavy805be3(void* context, const unsigned char* source,
                 unsigned char* target, unsigned stride, int quantiser,
                 const int* strengths) {
    ::nfs::video::Vp6DecoderRoutines::Current().smoothWeightedBlock(
        context, source, target, static_cast<int>(stride), quantiser, strengths);
}

// The choice shared by all four passes when the strong test fails: above
// `light` the filter at 0x009C6ADC, above `copy` the one at 0x009C6ABC,
// otherwise the block is copied.
void Graded805be3(void* context, const unsigned char* source,
                  unsigned char* target, unsigned stride, int value,
                  const Limits805be3& limits, int quantiser,
                  const int* strengths) {
    if (value > limits.light) {
        Heavy805be3(context, source, target, stride, quantiser, strengths);
    } else if (value > limits.copy) {
        Light805be3(context, source, target, stride, quantiser, strengths);
    } else {
        Global<BlockCopy805be3Fn*>(NFS_AT(bss_009C680C))(source, target, stride);
    }
}

// One luma field: `rows` rows of `columns` blocks, eight bytes wide and
// eight `stride` lines apart. A block above `heavy` (with [context+8]
// above 5) is filtered once, and twice more when a neighbour left, right,
// below or above is above `spread` (tested in that order, 0x00805D02).
void LumaField805be3(void* context, const unsigned char* source,
                     unsigned char* target, unsigned stride, unsigned rows,
                     unsigned columns, unsigned& index,
                     const Limits805be3& limits, int quantiser,
                     const int* strengths) {
    for (unsigned row = 0; row < rows; ++row) {
        const unsigned char* in = source;
        unsigned char* out = target;
        for (unsigned column = 0; column < columns; ++column) {
            const int value = At<const int*>(context, 0x28)[index];
            if (At<int>(context, 0x8) > 5 && value > limits.heavy) {
                Heavy805be3(context, in, out, stride, quantiser, strengths);
                const int* const sums = At<const int*>(context, 0x28);
                const int spread = limits.spread;
                if ((column > 0 && sums[index - 1] > spread) ||
                    (column + 1 < columns && sums[index + 1] > spread) ||
                    (row + 1 < rows && sums[index + columns] > spread) ||
                    (row > 0 && sums[index - columns] > spread)) {
                    Heavy805be3(context, in, out, stride, quantiser,
                                strengths);
                    Heavy805be3(context, in, out, stride, quantiser,
                                strengths);
                }
            } else {
                Graded805be3(context, in, out, stride, value, limits,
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
void ChromaPlane805be3(void* context, const unsigned char* source,
                       unsigned char* target, unsigned stride, unsigned rows,
                       unsigned columns, unsigned& index,
                       const Limits805be3& limits, int quantiser,
                       const int* strengths) {
    for (unsigned row = rows; row != 0; --row) {
        const unsigned char* in = source;
        unsigned char* out = target;
        for (unsigned column = columns; column != 0; --column) {
            const int value = At<const int*>(context, 0x28)[index];
            if (At<int>(context, 0x8) > 5 && value > limits.spread) {
                Heavy805be3(context, in, out, stride, quantiser, strengths);
                Heavy805be3(context, in, out, stride, quantiser, strengths);
                Heavy805be3(context, in, out, stride, quantiser, strengths);
            } else {
                Graded805be3(context, in, out, stride, value, limits,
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

// 0x00805BE3, 1432 bytes. Post-filters an interlaced frame from `source`
// into `target` block by block, by the per-block accumulator at
// [context+0x28] (one running index through all four passes). With the mode
// at +0x00 of at least 5 (signed `jl` at 0x00805BFA) the thresholds are
// 0x180 / 0x900 / 0xB40 / 0x1680 and the strength table 0x0090ABB8; below
// that 0x800 / 0x7800 / 0x16800 / 0x1E000, with the table 0x0090AAB8 from
// mode 2 and 0x009C66E0 below it. The luma is walked as two fields: from
// +0x78 and from +0x78 plus the line +0x98, each with twice that line as
// its stride, [+0x94] >> 1 block rows and [+0x90] block columns. The chroma
// planes at +0x7C and +0x80 follow with half the columns, the same rows and
// a quarter of the field stride (`shr edi,2` at 0x00805F94). Called as the
// finishing pass by 0x007FCC70. Cdecl, three stack words, bare `ret`.
void Vp6FrameFilters::FilterInterlacedFrame(void* context, const unsigned char* source,
                        unsigned char* target) {
    Limits805be3 limits;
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
    // Read once (0x00805BEE) and passed to every filter call.
    const int quantiser = At<int>(context, 0xc);
    unsigned index = 0;
    const unsigned columns = At<unsigned>(context, 0x90);
    const unsigned rows = At<unsigned>(context, 0x94) >> 1;
    unsigned stride = At<unsigned>(context, 0x98) << 1;
    const unsigned luma = At<unsigned>(context, 0x78);
    LumaField805be3(context, source + luma, target + luma, stride, rows,
                    columns, index, limits, quantiser, strengths);
    const unsigned second = luma + At<unsigned>(context, 0x98);
    LumaField805be3(context, source + second, target + second, stride, rows,
                    columns, index, limits, quantiser, strengths);
    stride >>= 2;
    const unsigned half = columns >> 1;
    const unsigned blue = At<unsigned>(context, 0x7c);
    ChromaPlane805be3(context, source + blue, target + blue, stride, rows,
                      half, index, limits, quantiser, strengths);
    const unsigned red = At<unsigned>(context, 0x80);
    ChromaPlane805be3(context, source + red, target + red, stride, rows,
                      half, index, limits, quantiser, strengths);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00805be3, nfs::video::Vp6FrameFilters::FilterInterlacedFrame);
NFS_DIAGNOSTIC_CODE(0x00805be3, nfs::video::Vp6FrameFilters::FilterInterlacedFrame);
