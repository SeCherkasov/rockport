#include "game/video/decoder/vp6_decoder_routines.h"
#include "game/video/vp6/vp6_debug_overlay.h"
#include "game/video/vp6/vp6_frame_filters.h"
#include "game/video/vp6/vp6_mmx_transform_constants.h"
#include "game/video/buffers/video_plane_scaler.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"
#include "game/video/vp6/vp6_filter_coefficient_catalog.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



namespace nfs::sweep44 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The two string operations MSVC inlined as `rep stos` / `rep movs`. Written
// as the instruction itself because at -O3 any loop over these turns into a
// call to memset or memcpy, and the original makes no call there. The counts
// here are dynamic, so unrolling is not on the table.
inline void FillBytes(void* destination, unsigned char value, unsigned size) {
    __asm__ volatile("rep stosb"
                     : "+D"(destination), "+c"(size)
                     : "a"(value)
                     : "memory", "cc");
}

inline void CopyForward(void* destination, const void* source, unsigned size) {
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(size)
                     :
                     : "memory", "cc");
}

}  // namespace

// 0x008012E4. The coder's own four-byte prime, with the range and the counter
// set up beside it. Same shape as 0x0080135F but a different object: here the
// buffer lives at +0x14 and the word goes to +8.
void InitCoderFromBytes_8012e4(void* self, const unsigned char* buffer) {
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0x4) = 0xffu;
    At<unsigned>(self, 0xc) = 8u;
    At<const unsigned char*>(self, 0x14) = buffer;
    At<unsigned>(self, 0x8) = (static_cast<unsigned>(buffer[0]) << 24) |
                              (static_cast<unsigned>(buffer[1]) << 16) |
                              (static_cast<unsigned>(buffer[2]) << 8) |
                              buffer[3];
    At<unsigned>(self, 0x10) = 4u;
}

// 0x008009CC, and 0x00800A00 which MSVC emitted a second, byte-identical copy
// of. Three fields of a record filled from the decoder: an int from the array
// at +0xC, a word from the table at +4 stepped by 128, and a word from the
// game's own table at 0x008C4D50 indexed by the value at +8.
void FillRecord_8009cc(void* decoder, void* record, unsigned index) {
    At<int>(record, 0x4) = At<int>(decoder, 0xc + index * 4u);

    const unsigned char* const table = At<const unsigned char*>(decoder, 0x4);
    At<short>(record, 0xa) =
        *reinterpret_cast<const short*>(table + index * 128u);

    const unsigned selector = At<unsigned>(decoder, 0x8);
    At<short>(record, 0x8) =
        reinterpret_cast<const short*>(NFS_AT_INT(rdata_008C4D50))[selector * 2u];
}

// 0x00806637. Sixteen words of a global cleared, four of them then forced to
// 0xFFFF, a second global filled four words at a time out of the table at
// 0x0090B418, and four trailing words set to eight.
//
// The clear is written through a volatile pointer for the usual reason: as a
// plain loop -O3 turns thirty-two bytes into a memset.
void ResetGlobals_806637() {
    using Constants = video::Vp6MmxTransformConstants;
    auto& table = video::MmxTransformConstants();
    auto* const firstMask = ::nfs::Opaque(table.words);
    volatile Constants::Word* cursor = ::nfs::Opaque(table.words + Constants::MaskWordCount);
    do {
        --cursor;
        *cursor = 0;
    } while (cursor != firstMask);

    volatile Constants::Word* const words = table.words;
    const auto enableMask = [words](unsigned index) {
        words[index] = static_cast<Constants::Word>(words[index] | 0xffffu);
    };
    enableMask(15);
    enableMask(10);
    enableMask(5);
    enableMask(0);

    constexpr unsigned HalfRow = Constants::RowWords / 2;
    volatile Constants::Word* out =
        ::nfs::Opaque(table.words + Constants::MaskWordCount + HalfRow);
    const auto* const lastCenter =
        ::nfs::Opaque(table.words + Constants::RoundingWordIndex - HalfRow);
    const unsigned short* in =
        ::nfs::Opaque(::nfs::video::SimdFilterConstants().inverseTransformSeed);
    do {
        const unsigned short value = *in;
        out[1] = value;
        out[0] = value;
        out[-1] = value;
        out[-2] = value;
        out += Constants::RowWords;
        ++in;
    } while (out <= lastCenter);

    auto* const rounding = words + Constants::RoundingWordIndex;
    rounding[3] = 8;
    rounding[2] = 8;
    rounding[1] = 8;
    rounding[0] = 8;
}

// 0x00808055. One motion-vector component predicted from up to two neighbours.
// With neither of them usable the value comes out of the table the caller
// passes; with both, their sum is halved with the round-towards-zero the
// original writes as `movzx eax,dx; shr eax,0xf; add eax,edx; sar eax,1`,
// which takes the sign from the sixteen-bit value and not from the int.
void PredictComponent_808055(void* self, unsigned slot, short* table,
                             void* first, void* second) {
    const unsigned selector = At<unsigned>(self, 0x8);
    const unsigned char key = *reinterpret_cast<const unsigned char*>(
        NFS_AT_INT(rdata_008C4D50) + selector * 4u);
    const unsigned short wide = key;

    int value = 0;
    unsigned char found = 0;

    if (wide == At<unsigned short>(second, 0x8)) {
        value = At<short>(second, 0xa);
        found = 1;
    }

    if (wide == At<unsigned short>(first, 0x8)) {
        value += At<short>(first, 0xa);
        ++found;
    }

    if (found == 0) {
        value = table[key];
    }

    if (found == 2) {
        value = (value + (static_cast<unsigned>(
                              static_cast<unsigned short>(value)) >> 15)) >> 1;
    }

    short* const row = reinterpret_cast<short*>(
        At<unsigned char*>(self, 0x4) + slot * 128u);
    *row = static_cast<short>(*row + static_cast<short>(value));
    table[key] = *row;
}

// 0x00807915. The frame handed to whichever of the three blit entry points the
// mode at +8 names. Mode zero and mode five differ only in which of the two
// pointers at +0x254 and +0x24C is added to the offset at +0x70; the original
// shares the tail between them with a jump backwards into the first branch.
void Present_807915(void* self, int argument) {
    using BlitFive = void(void*, void*, void*, void*, void*);
    using BlitFour = void(void*, void*, void*, void*);

    const unsigned mode = At<unsigned>(self, 0x8);
    const unsigned offset = At<unsigned>(self, 0x70);

    if (mode == 0) {
        CodeAt<BlitFive>(Global<unsigned>(NFS_AT(bss_009C6A64)))(
            At<void*>(self, 0x288), At<unsigned char*>(self, 0x244) + offset,
            At<unsigned char*>(self, 0x254) + offset, At<void*>(self, 0x274),
            At<void*>(self, 0x74));
        return;
    }

    if (video::FilterCoefficientCatalog().MotionPredictionModes()[mode] != 0) {
        video::Vp6FrameFilters::PredictMotionBlock(
            self, At<unsigned char*>(self, 0x288), argument);
        CodeAt<BlitFour>(Global<unsigned>(NFS_AT(bss_009C6A68)))(
            At<void*>(self, 0x288), At<void*>(self, 0x274),
            At<unsigned char*>(self, 0x244) + offset, At<void*>(self, 0x74));
        return;
    }

    if (mode == 5) {
        CodeAt<BlitFive>(Global<unsigned>(NFS_AT(bss_009C6A64)))(
            At<void*>(self, 0x288), At<unsigned char*>(self, 0x244) + offset,
            At<unsigned char*>(self, 0x24c) + offset, At<void*>(self, 0x274),
            At<void*>(self, 0x74));
        return;
    }

    CodeAt<BlitFour>(Global<unsigned>(NFS_AT(bss_009C6A6C)))(
        At<void*>(self, 0x288), At<unsigned char*>(self, 0x244) + offset,
        At<void*>(self, 0x274), At<void*>(self, 0x74));
}
namespace {

// ---------------------------------------------------------------------------
// Frame delivery: the three planes scaled out of the decoder into the surface
// the caller describes, and the border extension around the decoded picture.


}  // namespace

// 0x007FF8CC. The three planes handed to 0x007FF6F0 in turn, with the two
// margins of the luma plane cleared afterwards: the columns past the scaled
// width on every row, and every row past the scaled height in full.
//
// The rounding of the widths follows the original exactly, including the
// `(x * 8) / 8` that is not a no-op because the divide is signed and the
// multiply is by the field at +0x58 in between.
int DeliverFrame_7ff8cc(void* self, unsigned char* frame, void* planes,
                        unsigned destination_base, unsigned chroma_base) {
    const int luma_width = At<int>(self, 0x70);
    const int luma_height = At<int>(self, 0x74);
    const int width_numerator = At<int>(self, 0x58);
    const int width_denominator = At<int>(self, 0x5c);
    const int height_numerator = At<int>(self, 0x60);
    const int height_denominator = At<int>(self, 0x64);

    const int scaled_width =
        static_cast<int>((static_cast<unsigned>(luma_width * width_denominator) +
                          static_cast<unsigned>(width_numerator) - 1u) /
                         static_cast<unsigned>(width_numerator));
    const int scaled_height = static_cast<int>(
        (static_cast<unsigned>(luma_height * height_denominator) +
         static_cast<unsigned>(height_numerator) - 1u) /
        static_cast<unsigned>(height_numerator));

    int padded_width;
    if (width_denominator == 3) {
        padded_width = ((scaled_width + 2) / 3) * width_numerator * 3 / 3;
    } else {
        padded_width =
            ((scaled_width + 7) / 8) * width_numerator * 8 / width_denominator;
    }

    int padded_height;
    if (height_denominator == 3) {
        padded_height = ((scaled_height + 2) / 3) * height_numerator * 3 / 3;
    } else {
        padded_height = ((scaled_height + 7) / 8) * height_numerator * 8 /
                        height_denominator;
    }

    unsigned char* const target =
        At<unsigned char*>(planes, 0x18) + destination_base;
    const int target_pitch = At<int>(planes, 0x8);

    const int answer = ::nfs::video::VideoPlaneScaler::Scale(
        self, frame + At<int>(self, 0x78),
        At<int>(self, 0x40) + At<int>(self, 0xb4) * 2, scaled_width,
        scaled_height, target, target_pitch, luma_width, luma_height);

    for (int row = 0; row < padded_height; ++row) {
        FillBytes(target + target_pitch * row + luma_width, 0,
                  static_cast<unsigned>(padded_width - luma_width));
    }
    for (int row = luma_height; row < padded_height; ++row) {
        FillBytes(target + target_pitch * row, 0,
                  static_cast<unsigned>(padded_width));
    }

    // 0x007FFA19: when the luma pass answers zero the original returns that
    // answer at once and the two chroma planes are never scaled. Reading the
    // tail as unconditional costs two calls into 0x007FF6F0 with a plane the
    // original never touched.
    if (answer == 0) {
        return 0;
    }

    const int chroma_width = (scaled_width + 1) >> 1;
    const int chroma_height = (scaled_height + 1) >> 1;
    const int chroma_luma_width = (luma_width + 1) >> 1;
    const int chroma_luma_height = (luma_height + 1) >> 1;
    const int chroma_border =
        static_cast<int>(static_cast<unsigned>(At<int>(self, 0x40)) >> 1) +
        At<int>(self, 0xb4);

    ::nfs::video::VideoPlaneScaler::Scale(
        self, frame + At<int>(self, 0x7c), chroma_border,
        chroma_width, chroma_height,
        At<unsigned char*>(planes, 0x1c) + chroma_base,
        At<int>(planes, 0x14), chroma_luma_width, chroma_luma_height);

    ::nfs::video::VideoPlaneScaler::Scale(
        self, frame + At<int>(self, 0x80), chroma_border,
        chroma_width, chroma_height,
        At<unsigned char*>(planes, 0x20) + chroma_base,
        At<int>(planes, 0x14), chroma_luma_width, chroma_luma_height);

    return answer;
}

// 0x007FE49D. The border around the decoded frame: each plane gets its left
// and right edges filled with the first and last pixel of the row, and then
// its first and last rows -- borders included, which is why the copy starts a
// border to the left -- replicated up and down.
//
// The chroma planes use half the border and half the pitch; the values come
// from +0x9C and from the luma border shifted right by one.
void ExtendBorders_7fe49d(void* self, unsigned char* frame) {
    const int border = At<int>(self, 0xb4);
    const int luma_pitch = At<int>(self, 0x98);
    const int macro_width = At<int>(self, 0x90);
    const int macro_height = At<int>(self, 0x94);

    {
        unsigned char* row_start = frame + At<int>(self, 0x78);
        unsigned char* row_end = row_start + macro_width * 8 - 1;
        for (int row = macro_height * 8; row > 0; --row) {
            FillBytes(row_start - border, row_start[0],
                      static_cast<unsigned>(border));
            FillBytes(row_end + 1, row_end[0], static_cast<unsigned>(border));
            row_start += luma_pitch;
            row_end += luma_pitch;
        }
    }

    {
        unsigned char* const first = frame + luma_pitch * border;
        unsigned char* const last = first + luma_pitch * (macro_height * 8 - 1);
        const int below = static_cast<int>(last + luma_pitch - frame);
        unsigned char* target = frame;
        for (int step = 0; step < border; ++step) {
            CopyForward(target, first, static_cast<unsigned>(luma_pitch));
            CopyForward(target + below, last,
                        static_cast<unsigned>(luma_pitch));
            target += luma_pitch;
        }
    }

    const int chroma_border =
        static_cast<int>(static_cast<unsigned>(border) >> 1);
    const int chroma_pitch = At<int>(self, 0x9c);
    const int chroma_rows = macro_height * 4;

    for (int plane = 0; plane < 2; ++plane) {
        const unsigned offset = plane == 0 ? 0x7cu : 0x80u;

        unsigned char* row_start = frame + At<int>(self, offset);
        unsigned char* row_end = row_start + macro_width * 4 - 1;
        for (int row = chroma_rows; row > 0; --row) {
            FillBytes(row_start - chroma_border, row_start[0],
                      static_cast<unsigned>(chroma_border));
            FillBytes(row_end + 1, row_end[0],
                      static_cast<unsigned>(chroma_border));
            row_start += chroma_pitch;
            row_end += chroma_pitch;
        }

        unsigned char* const first =
            frame + At<int>(self, offset) - chroma_border;
        unsigned char* const last =
            first + chroma_pitch * (macro_height * 4 - 1);
        const int below = static_cast<int>(
            (last + chroma_pitch) - (first - chroma_pitch * chroma_border));
        unsigned char* target = first - chroma_pitch * chroma_border;
        for (int step = 0; step < chroma_border; ++step) {
            CopyForward(target, first, static_cast<unsigned>(chroma_pitch));
            CopyForward(target + below, last,
                        static_cast<unsigned>(chroma_pitch));
            target += chroma_pitch;
        }
    }
}

// 0x007FFBF0. The frame given to whichever delivery path the mode at +0x68
// names. The offsets handed to 0x007FF8CC are built from the surface
// description the caller passes: the width and height differences halved once
// for the chroma planes and again for the second of them.
void PresentFrame_7ffbf0(void* self, unsigned char* frame, void* surface) {
    using DeliverTwoFn = void(void*, unsigned char*, void*);

    if (At<unsigned>(self, 0x8) != 0) {
        ExtendBorders_7fe49d(self, frame);
    }

    const unsigned mode = At<unsigned>(self, 0x68);
    if (mode <= 1) {
        const unsigned vertical =
            (At<unsigned>(surface, 0x4) - At<unsigned>(self, 0x74)) >> 1;
        const unsigned width = At<unsigned>(surface, 0x0);
        const unsigned horizontal =
            (width - At<unsigned>(self, 0x70)) >> 1;

        const int chroma = static_cast<int>(vertical) / 2 *
                               At<int>(surface, 0xc) +
                           static_cast<int>(horizontal) / 2;
        const int luma =
            static_cast<int>(width * vertical) + static_cast<int>(horizontal);

        DeliverFrame_7ff8cc(self, frame, surface, static_cast<unsigned>(luma),
                            static_cast<unsigned>(chroma));
        return;
    }

    if (mode == 2) {
        ::nfs::CodeAt<DeliverTwoFn>(0x007ffaa6u)(self, frame, surface);
    }
}

// 0x007FFE05. The one-line statistics report, fifteen arguments wide, handed
// to the formatter at 0x00806D1A. The first of them is a byte count: the
// number of macroblock rows plus one, times three, times sixteen.
void ReportStatistics_7ffe05(void* self) {
    video::Vp6DebugOverlay::Write(
        self, static_cast<unsigned>((At<int>(self, 0x1b8) + 1) * 3 * 16),
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_008C4850)),
        At<unsigned char>(self, 0x1ac), At<unsigned>(self, 0x69c),
        *At<unsigned*>(self, 0x13c), At<unsigned>(self, 0x1e8),
        At<unsigned>(self, 0x160), At<unsigned>(self, 0x1f8),
        At<unsigned>(self, 0x1f4), At<unsigned char>(self, 0x19c),
        At<unsigned>(self, 0x918), At<unsigned>(self, 0x944),
        At<unsigned>(self, 0x93c), At<unsigned>(self, 0x1a0));
}

// 0x00803B27. A band blitted row by row through the hook at 0x009C6AD0, with
// four rows copied straight across before it and four after. The two copies
// take their source from the same offset the row calls use, which is why the
// difference between the two pointers is taken once and reapplied.
void BlitRows_803b27(void* self, int width, unsigned char* aux, int aux_step,
                     unsigned rows, unsigned char* source,
                     unsigned char* destination, void* tail) {
    {
        const int delta = static_cast<int>(source - destination);
        unsigned char* cursor = destination;
        for (int row = 0; row < 4; ++row) {
            CopyForward(cursor, cursor + delta, static_cast<unsigned>(width));
            cursor += width;
        }
    }

    if (rows > 1u) {
        const int band = width * 8;
        for (unsigned index = rows - 1u; index != 0u; --index) {
            destination += band;
            source += band;
            ::nfs::video::Vp6DecoderRoutines::Current().filterPredictionBand(
                self, source, destination, width, static_cast<unsigned>(aux_step),
                reinterpret_cast<unsigned>(aux), static_cast<const int*>(tail));
            aux += aux_step;
        }
    }

    {
        const int delta = static_cast<int>(source - destination);
        unsigned char* cursor = destination + width * 4;
        for (int row = 0; row < 4; ++row) {
            CopyForward(cursor, cursor + delta, static_cast<unsigned>(width));
            cursor += width;
        }
    }

    video::Vp6FrameFilters::FilterPredictionBandEdges(
        self, source, destination, width, static_cast<unsigned>(aux_step),
        reinterpret_cast<unsigned>(aux), static_cast<const int*>(tail));
}

}  // namespace nfs::sweep44

// Ordered by address, the way nfsmw_decomp.log is, so that a line number from
// the log is a line number here.
NFS_BIND_CODE(0x007fe49d, nfs::sweep44::ExtendBorders_7fe49d);
NFS_DIAGNOSTIC_CODE(0x007fe49d, nfs::sweep44::ExtendBorders_7fe49d);
NFS_BIND_CODE(0x007ff8cc, nfs::sweep44::DeliverFrame_7ff8cc);
NFS_DIAGNOSTIC_CODE(0x007ff8cc, nfs::sweep44::DeliverFrame_7ff8cc);
NFS_BIND_CODE(0x007ffbf0, nfs::sweep44::PresentFrame_7ffbf0);
NFS_DIAGNOSTIC_CODE(0x007ffbf0, nfs::sweep44::PresentFrame_7ffbf0);
NFS_BIND_CODE(0x007ffe05, nfs::sweep44::ReportStatistics_7ffe05);
NFS_DIAGNOSTIC_CODE(0x007ffe05, nfs::sweep44::ReportStatistics_7ffe05);
NFS_BIND_CODE(0x008009cc, nfs::sweep44::FillRecord_8009cc);
NFS_DIAGNOSTIC_CODE(0x008009cc, nfs::sweep44::FillRecord_8009cc);
// 0x00800A00 is 0x008009CC again, byte for byte -- MSVC emitted the body twice
// and the linker did not fold it. Both addresses take the same implementation.
NFS_BIND_CODE(0x00800a00, nfs::sweep44::FillRecord_8009cc);
NFS_DIAGNOSTIC_CODE(0x00800a00, nfs::sweep44::FillRecord_8009cc);
NFS_BIND_CODE(0x008012e4, nfs::sweep44::InitCoderFromBytes_8012e4);
NFS_DIAGNOSTIC_CODE(0x008012e4, nfs::sweep44::InitCoderFromBytes_8012e4);
NFS_BIND_CODE(0x00803b27, nfs::sweep44::BlitRows_803b27);
NFS_DIAGNOSTIC_CODE(0x00803b27, nfs::sweep44::BlitRows_803b27);
NFS_BIND_CODE(0x00806637, nfs::sweep44::ResetGlobals_806637);
NFS_DIAGNOSTIC_CODE(0x00806637, nfs::sweep44::ResetGlobals_806637);
NFS_BIND_CODE(0x00807915, nfs::sweep44::Present_807915);
NFS_DIAGNOSTIC_CODE(0x00807915, nfs::sweep44::Present_807915);
NFS_BIND_CODE(0x00808055, nfs::sweep44::PredictComponent_808055);
NFS_DIAGNOSTIC_CODE(0x00808055, nfs::sweep44::PredictComponent_808055);
