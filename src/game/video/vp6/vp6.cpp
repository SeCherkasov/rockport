#include "game/video/decoder/frame_parameters.h"
#include "game/video/vp6/vp6_block_filter_scratch.h"
#include "game/video/vp6/vp6_block_routines.h"
#include "game/video/vp6/vp6_frame_decoder.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_filter_coefficient_catalog.h"
#include "game/video/vp6/vp6_frame_filter_tables.h"
#include "game/video/vp6/vp6_saturation_table.h"

namespace nfs::video {
alignas(32) constinit Vp6FrameFilterTables detail::vp6FrameFilterTables{};
alignas(4) constinit Vp6SaturationTable detail::vp6SaturationTable{};

alignas(16) constinit int detail::vp6BlockFilterScratch[Vp6FilterScratchRows * Vp6FilterRowWidth]{};
static_assert(sizeof(detail::vp6BlockFilterScratch) == 0x160);

alignas(16) constinit const Vp6FilterCoefficientCatalog detail::vp6FilterCoefficientCatalog{{
    // Motion prediction flags.
    0, 0, 1, 1, 1, 0, 1, 1,
    1, 1,
    // Eight four-tap interpolation phases.
    0, 128, 0, 0, -4, 118, 16, -2,
    -7, 106, 34, -5, -8, 90, 53, -7,
    -8, 72, 72, -8, -7, 53, 90, -8,
    -5, 34, 106, -7, -2, 16, 118, -4,
    // Eight two-tap interpolation phases.
    128, 0, 112, 16, 96, 32, 80, 48,
    64, 64, 48, 80, 32, 96, 16, 112,
    // Companion edge limits (low, medium, high quality).
    30, 25, 20, 20, 15, 15, 14, 14,
    13, 13, 12, 12, 11, 11, 10, 10,
    9, 9, 8, 8, 7, 7, 7, 7,
    6, 6, 6, 6, 5, 5, 5, 5,
    4, 4, 4, 4, 3, 3, 3, 3,
    2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2,
    1, 1, 1, 1, 1, 1, 1, 1,
    15, 15, 15, 15, 10, 10, 10, 10,
    10, 10, 10, 10, 10, 9, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 7, 7, 7, 7, 7, 7, 7,
    6, 6, 6, 6, 5, 5, 5, 5,
    5, 4, 4, 4, 4, 4, 4, 3,
    3, 3, 3, 3, 3, 2, 2, 2,
    2, 2, 1, 1, 1, 0, 0, 0,
    15, 15, 15, 15, 10, 10, 10, 10,
    10, 10, 10, 10, 10, 9, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 7, 7, 7, 7, 7, 7, 7,
    6, 6, 6, 6, 5, 5, 5, 5,
    5, 4, 4, 4, 4, 4, 4, 3,
    3, 3, 3, 3, 3, 2, 2, 2,
    2, 2, 1, 1, 1, 0, 0, 0,
    // Masked edge limits.
    30, 25, 20, 20, 15, 15, 14, 14,
    13, 13, 12, 12, 11, 11, 10, 10,
    9, 9, 8, 8, 7, 7, 7, 7,
    6, 6, 6, 6, 5, 5, 5, 5,
    4, 4, 4, 4, 3, 3, 3, 3,
    2, 2, 2, 2, 2, 2, 2, 2,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    // Selected edge limits (low, medium, high quality).
    30, 25, 20, 20, 15, 15, 14, 14,
    13, 13, 12, 12, 11, 11, 10, 10,
    9, 9, 8, 8, 7, 7, 7, 7,
    6, 6, 6, 6, 5, 5, 5, 5,
    4, 4, 4, 4, 3, 3, 3, 3,
    2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2,
    1, 1, 1, 1, 1, 1, 1, 1,
    14, 14, 13, 13, 12, 12, 10, 10,
    10, 10, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 7, 7, 7, 7,
    7, 7, 6, 6, 6, 6, 6, 6,
    5, 5, 5, 5, 4, 4, 4, 4,
    4, 4, 4, 3, 3, 3, 3, 2,
    14, 14, 13, 13, 12, 12, 10, 10,
    10, 10, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 7, 7, 7, 7,
    7, 7, 6, 6, 6, 6, 6, 6,
    5, 5, 5, 5, 4, 4, 4, 4,
    4, 4, 4, 3, 3, 3, 3, 2,
    // Postfilter strengths (mode 2, mode 5).
    9, 9, 8, 8, 7, 7, 7, 7,
    6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6,
    5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5,
    4, 4, 4, 4, 4, 4, 4, 4,
    4, 4, 4, 4, 4, 4, 4, 4,
    3, 3, 3, 3, 2, 2, 2, 2,
    9, 9, 9, 9, 8, 8, 8, 8,
    7, 7, 7, 7, 7, 7, 7, 7,
    6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 5, 5, 5, 5, 5, 5,
    4, 4, 4, 4, 3, 3, 3, 3,
    2, 2, 2, 0, 0, 0, 0, 0,
    // Signed smoothing floors.
    -12, -11, -10, -10, -9, -9, -9, -9,
    -6, -6, -6, -6, -6, -6, -6, -6,
    -4, -4, -4, -4, -4, -4, -4, -4,
    -2, -2, -2, -2, -2, -2, -2, -2,
    -2, -2, -2, -2, -2, -2, -2, -2,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
}};

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
unsigned MeasureClock_7fdd95();
void PublishDecoderRoutines_801939();
void Setup_7fd784();
void* Allocate_7fbb8f(unsigned size);
}  // namespace nfs::video



// The VP6 video decoder linked into speed.exe, housekeeping half.
//
// One string names the neighbourhood outright: "VP6_CODEC_INTERNAL::
// GetFrameFromList()" sits in the function that builds the object these
// routines serve. What is collected here is everything around the arithmetic
// core -- the two allocator relays the whole library goes through, the
// reserve/release pairs that hang blocks off the decoder context, the little
// field stores its option setter dispatches to, the per-frame geometry the
// layout routine derives from width and height, and the eight two-tap and
// four-tap interpolation filters that motion compensation calls.
//
// Three habits of this library decide most of the code below.
//
// Every block is taken with a size and a zero, and what is stored is the raw
// pointer in one field and `(pointer + 31) & ~31` in another: the library
// aligns by hand and keeps the unaligned original so it can hand it back. The
// pair is written before the next allocation is even attempted, and a failure
// anywhere runs the matching release over the whole context.
//
// The filters all have the same skeleton: rows outside, columns inside, a dot
// product of two or four taps with a fixed-point round of `+0x40 >> 7`, and a
// source pointer that walks the row and then jumps `pitch - columns` to the
// next one. They differ only in the width of the source element, the width of
// the destination element, and whether the result is clamped to a byte.
//
// The bulk fills the original spells out as `rep stos` are written here as
// loops through a volatile pointer. A plain loop at -O3 becomes a runtime call
// the original does not make; volatile stores are what `rep stos` does anyway
// and GCC will not rewrite them.
//
// What was left out of this file, and why, is at the bottom.

namespace nfs::video {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The startup table is published to all three filter-table slots.
int* DefaultPostFilterStrengths() {
    static constinit int strengths[Vp6FrameFilterTables::QuantiserCount]{};
    return strengths;
}

// The library aligns every block it takes by hand and keeps both values.
unsigned AlignUp32(void* block) {
    return (reinterpret_cast<unsigned>(block) + 0x1fu) & 0xffffffe0u;
}


}  // namespace

// The two relays the entire library allocates and frees through. Both consult
// the same global at 0x009c1948: when a host has installed an allocator there,
// the call goes through its first two vtable slots, otherwise the library's own
// heap answers. 0x007fc5f5 takes a second argument and does not pass it on.
void* Alloc_7fc5f5(unsigned size, unsigned flags) {
    (void)flags;
    return ::nfs::Named<void*(unsigned)>(&::nfs::video::Allocate_7fbb8f)(size);
}

void Free_7fc603(void* block) {
    ::nfs::CodeAt<void(void*)>(0x007fbbc2u)(block);
}

// Installs the host allocator object the two relays above look for.
void Store_7fbb7c(void* allocator) {
    NFS_OBJ(bss_009C1948) = allocator;
}

// Five blocks of the frame context go back, and ten fields are cleared: the
// five pointers and the five aligned copies that went with them.
void Release_7fb8f9(void* self) {
    void* block = At<void*>(self, 0x278);
    if (block != nullptr) Free_7fc603(block);
    block = At<void*>(self, 0x290);
    if (block != nullptr) Free_7fc603(block);
    block = At<void*>(self, 0x28c);
    if (block != nullptr) Free_7fc603(block);
    block = At<void*>(self, 0x284);
    if (block != nullptr) Free_7fc603(block);
    block = At<void*>(self, 0x268);
    if (block != nullptr) Free_7fc603(block);

    At<void*>(self, 0x278) = nullptr;
    At<void*>(self, 0x290) = nullptr;
    At<void*>(self, 0x28c) = nullptr;
    At<void*>(self, 0x284) = nullptr;
    At<void*>(self, 0x268) = nullptr;
    At<unsigned>(self, 0x274) = 0;
    At<unsigned>(self, 0x294) = 0;
    At<unsigned>(self, 0x288) = 0;
    At<unsigned>(self, 0x280) = 0;
    At<unsigned>(self, 0x264) = 0;
}

// Four blocks for the same context. The release runs first -- the original
// calls it on entry, not only on failure -- and again the moment any of the
// four comes back null.
int Reserve_7fb998(void* self) {
    Release_7fb8f9(self);

    void* block = Alloc_7fc5f5(0xa0, 0);
    At<void*>(self, 0x278) = block;
    if (block != nullptr) {
        At<unsigned>(self, 0x274) = AlignUp32(block);
        block = Alloc_7fc5f5(0xa0, 0);
        At<void*>(self, 0x28c) = block;
        if (block != nullptr) {
            At<unsigned>(self, 0x288) = AlignUp32(block);
            block = Alloc_7fc5f5(0x120, 0);
            At<void*>(self, 0x290) = block;
            if (block != nullptr) {
                At<unsigned>(self, 0x294) = AlignUp32(block);
                block = Alloc_7fc5f5(0xa0, 0);
                At<void*>(self, 0x284) = block;
                if (block != nullptr) {
                    At<unsigned>(self, 0x280) = AlignUp32(block);
                    return 1;
                }
            }
        }
    }
    Release_7fb8f9(self);
    return 0;
}

// The decoder context itself: one 0x4958-byte block, zeroed whole, with two
// eights written into the fourteen-word header at +0x1b0 and the frame buffers
// hung off it.
//
// The original writes that header out of a fourteen-word local that is zero
// but for those two slots, and later clears 418 more bytes at +0x3a4 with a
// second and third `rep stos`. Both runs land on memory the first fill has
// already zeroed, so only the two eights are written here; the resulting block
// is byte for byte the one the original produces.
void* Create_7fba80() {
    void* const self = Alloc_7fc5f5(0x4958, 0);
    if (self == nullptr) return nullptr;

    volatile unsigned* fill = static_cast<volatile unsigned*>(self);
    for (unsigned left = 0x1256; left != 0; --left) *fill++ = 0;

    At<unsigned>(self, 0x1c0) = 8;
    At<unsigned>(self, 0x1c4) = 8;

    if (Reserve_7fb998(self) == 0) {
        Free_7fc603(self);
        return nullptr;
    }

    At<unsigned>(self, 0x1a8) = 0x46;
    At<const uint32_t*>(self, 0x298) = Vp6BlockRoutines::PrimaryInverseTransformTable();
    return self;
}

// Three one-line field stores the option setter and the container dispatch to.
void Store_7fca52(void* self, unsigned value) { At<unsigned>(self, 0x6c) = value; }
void Store_7fca60(void* self, unsigned value) { At<unsigned>(self, 0xc0) = value; }
void Store_7fca71(void* self, unsigned value) { At<unsigned>(self, 0xc4) = value; }

// The option setter. Selector zero is a special case: with the value 9 it
// re-enters as selector 1 with the value 70, and with anything else it stores
// the value as the level outright and clears the scale.
//
// Selector 1 is the one that computes. It divides the square root of the frame
// area by one hundredth of (rate * value), scales by a hundred, and picks a
// level from four thresholds -- 150, 100, 90, 80. The comparisons are `fcom`
// plus `test ah,0x41`, which is taken when the value is below, equal, or
// unordered; the ladder below is written with `>` so that a NaN quotient --
// which a zero area over a zero rate really does produce -- falls through it
// exactly as the original's does, to level 6.
void Configure_7fbca3(void* self, unsigned selector, unsigned value) {
    if (selector == 0) {
        if (value != 9) {
            At<unsigned>(self, 0x1a8) = 0;
            At<unsigned>(self, 0x1a0) = value;
            return;
        }
        value = 0x46;
        selector = 1;
    }

    switch (selector) {
    case 1: {
        At<unsigned>(self, 0x1a8) = value;
        At<unsigned>(self, 0x1a0) = Vp6BudgetLevel(At<unsigned>(self, 0x1b4),
            At<unsigned>(self, 0x1b0), At<unsigned>(self, 0x1a4), value);
        break;
    }
    case 5:
        At<unsigned>(self, 0x4940) = value;
        break;
    case 6:
        At<unsigned>(self, 0x4944) = value;
        break;
    case 7:
        ::nfs::CodeAt<void(void*, unsigned, unsigned)>(0x007fe7f5u)(
            At<void*>(self, 0x29c), value, At<unsigned>(self, 0x254));
        ::nfs::CodeAt<void(void*, unsigned, unsigned)>(0x007fe7f5u)(
            At<void*>(self, 0x29c), value, At<unsigned>(self, 0x24c));
        break;
    case 8:
        At<unsigned>(self, 0x4948) = value;
        break;
    case 9:
        At<unsigned>(self, 0x494c) = value;
        Store_7fca71(At<void*>(self, 0x29c), value);
        break;
    default:
        break;
    }
}

// Picks the level the next frame is decoded at from how much of the bit budget
// the queued work would take.
//
// Three of the four thresholds at +0x92c, +0x930, +0x934 default to halves and
// quarters of the tail cost when they are still zero, and +0x93c to an eighth;
// the defaults are written back, and the comparisons below read them from
// memory afterwards, so the freshly written value is what is compared.
//
// The two arms differ only in which cost they add: over budget uses the head
// cost, which includes the per-frame term at +0x914, and under budget uses the
// tail cost, which does not. The budget itself is `scale` per cent of 31000,
// 30000 or 28000. Comparisons against the total are signed, those against the
// thresholds unsigned, exactly as the original's jumps are.
unsigned Select_7fbe2f(void* self) {
    const unsigned mode = At<unsigned>(self, 0x1a0);
    const int frame = At<int>(self, 0x944);
    const int eighth = At<int>(self, 0x93c);

    const int head = At<int>(self, 0x914) + eighth + frame;
    const int total = At<int>(self, 0x91c + mode * 4) + head;
    const int tail = At<int>(self, 0x918) + frame;

    if (At<int>(self, 0x934) == 0) At<int>(self, 0x934) = tail >> 1;
    if (At<int>(self, 0x930) == 0) At<int>(self, 0x930) = tail >> 1;
    if (At<int>(self, 0x92c) == 0) At<int>(self, 0x92c) = tail >> 2;
    if (eighth == 0)               At<int>(self, 0x93c) = tail >> 3;

    const unsigned scale = At<unsigned>(self, 0x1a8);
    if (scale == 0) return mode;

    unsigned budget = scale * 0x7918u / 100u;
    if (total > static_cast<int>(budget)) {
        At<int>(self, 0x918) = At<int>(self, 0x914);
        if (static_cast<unsigned>(At<int>(self, 0x934) + head) < budget) return 6;
        if (static_cast<unsigned>(At<int>(self, 0x930) + head) < budget) return 5;
        if (static_cast<unsigned>(At<int>(self, 0x92c) + head) < budget) return 4;
        return static_cast<unsigned>(At<int>(self, 0x93c) + head) < budget ? 8u : 0u;
    }

    budget = scale * 0x7530u / 100u;
    if (total < static_cast<int>(budget)) {
        const unsigned floor = scale * 0x6d60u / 100u;
        if (total > static_cast<int>(floor)) return mode;
    }

    budget = scale * 0x6d60u / 100u;
    if (static_cast<unsigned>(At<int>(self, 0x934) + tail) < budget) return 6;
    if (static_cast<unsigned>(At<int>(self, 0x930) + tail) < budget) return 5;
    if (static_cast<unsigned>(At<int>(self, 0x92c) + tail) < budget) return 4;
    return static_cast<unsigned>(At<int>(self, 0x93c) + tail) < budget ? 8u : 0u;
}

// Writes one value into every entry of the output table whose flag byte, taken
// from the row grid at [+0x18] with the stride at [+0x1c], shares a bit with
// the mask at +0x20.
void Scatter_7fca82(void* self) {
    const unsigned count = At<unsigned>(self, 0x8c);
    const unsigned value = At<unsigned>(self, 0xc);
    if (count == 0) return;

    for (unsigned i = 0; i < count; ++i) {
        const unsigned stride = At<unsigned>(self, 0x1c);
        const unsigned char* const grid = At<const unsigned char*>(self, 0x18);
        const unsigned char flag = grid[stride * i];
        if ((At<unsigned char>(self, 0x20) & flag) != 0) {
            At<unsigned*>(self, 0x24)[i] = value;
        }
    }
}

// Seeds the object's own copy of the 64-entry dequantisation table.
void CopyTable_7fd022(void* self) {
    const volatile unsigned* source = ::nfs::OpaqueAt<unsigned>(NFS_AT_INT(rdata_008C38B8));
    volatile unsigned* target = reinterpret_cast<volatile unsigned*>(
        static_cast<unsigned char*>(self) + 0x3c);
    for (unsigned left = 0x40; left != 0; --left) *target++ = *source++;
}

// Four-tap filter, bytes in, clamped words out.
void Filter_7fd78e(const unsigned char* source, unsigned short* destination,
                   unsigned pitch, unsigned step, unsigned rows,
                   unsigned columns, const int* taps) {
    if (rows == 0) return;
    const unsigned char* p = source;
    do {
        const unsigned char* back = p - step;
        const unsigned char* ahead = p + step;
        for (unsigned i = 0; i < columns; ++i) {
            int sum = static_cast<int>(ahead[step]) * taps[3];
            sum += static_cast<int>(p[0]) * taps[1];
            sum += static_cast<int>(ahead[0]) * taps[2];
            sum = (sum + static_cast<int>(back[0]) * taps[0] + 0x40) >> 7;
            if (sum < 0) sum = 0;
            else if (sum > 0xff) sum = 0xff;
            destination[i] = static_cast<unsigned short>(sum);
            ++p;
            ++ahead;
            ++back;
        }
        p += pitch - columns;
        destination += columns;
    } while (--rows != 0);
}

// The same filter writing full words instead of halves.
void Filter_7fd823(const unsigned char* source, int* destination,
                   unsigned pitch, unsigned step, unsigned rows,
                   unsigned columns, const int* taps) {
    if (rows == 0) return;
    const unsigned char* p = source;
    do {
        const unsigned char* back = p - step;
        const unsigned char* ahead = p + step;
        for (unsigned i = 0; i < columns; ++i) {
            int sum = static_cast<int>(ahead[step]) * taps[3];
            sum += static_cast<int>(p[0]) * taps[1];
            sum += static_cast<int>(ahead[0]) * taps[2];
            sum = (sum + static_cast<int>(back[0]) * taps[0] + 0x40) >> 7;
            if (sum < 0) sum = 0;
            else if (sum > 0xff) sum = 0xff;
            destination[i] = sum;
            ++p;
            ++ahead;
            ++back;
        }
        p += pitch - columns;
        destination += columns;
    } while (--rows != 0);
}

// The second pass of the same filter: the intermediate words the pass above
// produced go in, clamped halves come out.
void Filter_7fd8b8(const int* source, unsigned short* destination,
                   unsigned pitch, unsigned step, unsigned rows,
                   unsigned columns, const int* taps) {
    if (rows == 0) return;
    const int* p = source;
    do {
        const int* back = p - step;
        for (unsigned i = 0; i < columns; ++i) {
            int sum = p[step] * taps[2];
            sum += p[step * 2] * taps[3];
            sum += p[0] * taps[1];
            sum = (sum + back[0] * taps[0] + 0x40) >> 7;
            if (sum < 0) sum = 0;
            else if (sum > 0xff) sum = 0xff;
            destination[i] = static_cast<unsigned short>(sum);
            ++p;
            ++back;
        }
        destination += columns;
        p += pitch - columns;
    } while (--rows != 0);
}

// Both passes of the four-tap filter over one 8x8 block, through the scratch
// row buffer at 0x009c1950. The vertical pass starts one row above the block
// and produces eleven rows; the horizontal pass reads from the second of them.
void Filter_7fd952(const unsigned char* source, unsigned short* destination,
                   unsigned pitch, const int* vertical, const int* horizontal) {
    int* const scratch = Vp6BlockFilterScratch();
    Filter_7fd823(source - pitch, ::nfs::Opaque(scratch), pitch,
                  1, Vp6FilterScratchRows, Vp6FilterRowWidth, vertical);
    Filter_7fd8b8(::nfs::Opaque(scratch + Vp6FilterRowWidth), destination, 8, 8, 8, 8,
                  horizontal);
}

// Two-tap filter, bytes in, unclamped halves out.
void Filter_7fd98f(const unsigned char* source, unsigned short* destination,
                   unsigned pitch, unsigned step, unsigned rows,
                   unsigned columns, const int* taps) {
    if (rows == 0) return;
    const unsigned char* p = source;
    do {
        for (unsigned i = 0; i < columns; ++i) {
            int sum = static_cast<int>(p[step]) * taps[1];
            sum = (sum + static_cast<int>(p[0]) * taps[0] + 0x40) >> 7;
            destination[i] = static_cast<unsigned short>(sum);
            ++p;
        }
        p += pitch - columns;
        destination += columns;
    } while (--rows != 0);
}

// The same two taps writing full words.
void Filter_7fd9ea(const unsigned char* source, int* destination,
                   unsigned pitch, unsigned step, unsigned rows,
                   unsigned columns, const int* taps) {
    if (rows == 0) return;
    const unsigned char* p = source;
    do {
        for (unsigned i = 0; i < columns; ++i) {
            int sum = static_cast<int>(p[step]) * taps[1];
            sum = (sum + static_cast<int>(p[0]) * taps[0] + 0x40) >> 7;
            destination[i] = sum;
            ++p;
        }
        p += pitch - columns;
        destination += columns;
    } while (--rows != 0);
}

// Two taps over the words the pass above produced, back down to halves.
void Filter_7fda46(const int* source, unsigned short* destination,
                   unsigned pitch, unsigned step, unsigned rows,
                   unsigned columns, const int* taps) {
    if (rows == 0) return;
    const int* p = source;
    do {
        for (unsigned i = 0; i < columns; ++i) {
            int sum = p[step] * taps[1];
            sum = (sum + p[0] * taps[0] + 0x40) >> 7;
            destination[i] = static_cast<unsigned short>(sum);
            ++p;
        }
        destination += columns;
        p += pitch - columns;
    } while (--rows != 0);
}

// Two taps, bytes in and bytes out -- the single-pass form.
void Filter_7fdbf5(const unsigned char* source, unsigned char* destination,
                   unsigned pitch, unsigned step, unsigned rows,
                   unsigned columns, const int* taps) {
    if (rows == 0) return;
    const unsigned char* p = source;
    unsigned char* out = destination;
    do {
        for (unsigned i = 0; i < columns; ++i) {
            int sum = static_cast<int>(p[step]) * taps[1];
            sum = (sum + static_cast<int>(p[0]) * taps[0] + 0x40) >> 7;
            out[i] = static_cast<unsigned char>(sum);
            ++p;
        }
        out += columns;
        p += pitch - columns;
    } while (--rows != 0);
}

// Two taps over words, down to bytes: the second pass of the pair above.
void Filter_7fdc4c(const int* source, unsigned char* destination,
                   unsigned pitch, unsigned step, unsigned rows,
                   unsigned columns, const int* taps) {
    if (rows == 0) return;
    const int* p = source;
    do {
        for (unsigned i = 0; i < columns; ++i) {
            int sum = p[step] * taps[1];
            sum = (sum + p[0] * taps[0] + 0x40) >> 7;
            destination[i] = static_cast<unsigned char>(sum);
            ++p;
        }
        destination += columns;
        p += pitch - columns;
    } while (--rows != 0);
}

// Chooses the inverse transform for this machine. The probe at 0x008066bb
// reports through three out-parameters; the third one taken means the widest
// implementation, otherwise the middle one, and with the first one clear the
// plain C routine at 0x007fd03b.
void Select_7fde8f() {
    int first = 0;
    int second = 0;
    int third = 0;
    Vp6BlockRoutines::ReadFeatures(&first, &second, &third);

    if (third != 0) {
        *reinterpret_cast<unsigned*>(NFS_AT_INT(bss_009C6A74)) = CodeAddress(0x00806a31);
        return;
    }
    *reinterpret_cast<unsigned*>(NFS_AT_INT(bss_009C6A74)) = CodeAddress(0x00806a02);
    if (first == 0) *reinterpret_cast<unsigned*>(NFS_AT_INT(bss_009C6A74)) =
        reinterpret_cast<unsigned>(&Vp6FrameDecoder::BuildQuantizerIndex);
}

// Builds the 768-byte saturation table at 0x009c6c00 -- indices -256 through
// 511, clamped into a byte -- publishes the three tables the caller supplies,
// copies 256 bytes of the third into the library's own copy, and points the
// two coefficient tables at the pair the quality asks for.
void InitTables_7fc6c6(void* first, void* second, const void* source,
                       unsigned quality) {
    volatile unsigned char* const clamp = ::nfs::Opaque(Vp6SaturationCenter());
    for (int i = Vp6SaturationTable::FirstIndex; i < Vp6SaturationTable::EndIndex; ++i) {
        int value;
        if (i < 0) value = 0;
        else value = (i <= 0xff) ? i : 0xff;
        clamp[i] = static_cast<unsigned char>(value);
    }

    *reinterpret_cast<void**>(NFS_AT_INT(bss_009C67F0)) = first;
    *reinterpret_cast<void**>(NFS_AT_INT(bss_009C67E8)) = second;
    *reinterpret_cast<const void**>(NFS_AT_INT(bss_009C67E4)) = source;

    auto& tables = FrameFilterTables();
    volatile int* target = ::nfs::Opaque(tables.legacyPostFilterStrengths);
    const auto* copy = static_cast<const volatile int*>(source);
    for (unsigned left = Vp6FrameFilterTables::QuantiserCount; left != 0; --left) {
        *target++ = *copy++;
    }

    // Publish the edge limits before the separate companion coefficient table.
    using QualityBand = Vp6FilterCoefficientCatalog::QualityBand;
    const auto& catalog = FilterCoefficientCatalog();
    const int* volatile& edgeLimits = tables.selectedEdgeLimits;
    auto& coefficients = *reinterpret_cast<volatile unsigned*>(NFS_AT_INT(bss_009C67EC));
    if (quality >= 6) {
        edgeLimits = catalog.EdgeLimits(QualityBand::High);
        coefficients = reinterpret_cast<unsigned>(catalog.CompanionEdgeLimits(QualityBand::High));
    } else if (quality >= 5) {
        edgeLimits = catalog.EdgeLimits(QualityBand::Medium);
        coefficients = reinterpret_cast<unsigned>(catalog.CompanionEdgeLimits(QualityBand::Medium));
    } else {
        edgeLimits = catalog.EdgeLimits(QualityBand::Low);
        coefficients = reinterpret_cast<unsigned>(catalog.CompanionEdgeLimits(QualityBand::Low));
    }

    // 0x00801939 reads no incoming slot at all -- there is not one `[ebp+N]`
    // in its body, and it ends on a bare `ret` -- so the quality it was being
    // handed was never an argument of its. Ours since decoderroutines.cpp.
    ::nfs::Named<void()>(&::nfs::video::PublishDecoderRoutines_801939)();
}

// One-time start-up: the timer base, the transform choice, the sixty-four
// half-plus-two entries of the loop filter strength table at 0x009c1848, and
// the table publication above with that same table in all three slots. The
// original leaves through a tail jump into 0x007fd784.
void Init_7fbb31() {
    *reinterpret_cast<unsigned*>(NFS_AT_INT(bss_009C6E00)) =
        ::nfs::Named<unsigned()>(&::nfs::video::MeasureClock_7fdd95)();
    Select_7fde8f();

    int* const strength = ::nfs::Opaque(DefaultPostFilterStrengths());
    const short* limit = ::nfs::OpaqueAt<short>(NFS_AT_INT(rdata_008C3EB8));
    int* target = strength;
    for (unsigned left = Vp6FrameFilterTables::QuantiserCount; left != 0; --left) {
        *target++ = *limit++ / 2 + 2;
    }

    InitTables_7fc6c6(strength, strength, strength, 7);
    ::nfs::Named<void()>(&::nfs::video::Setup_7fd784)();
}

// Replaced in other files:
//
//   0x007fb350, 0x007fb4ad -- the butterfly halves of the inverse transform
//     (transformcolumn.cpp, transformrow.cpp). Both read esi without writing
//     it: the source block arrives in esi, and the answer goes through the
//     pointer at 0x00909e84 rather than a return value.
//   0x007fb5b7 -- calls both of the above with esi loaded
//     (transformblock.cpp).
//   0x007fc55d -- three lines, the middle one loading esi for 0x007fc3b4,
//     which reads it as the decoder context (vp6feed.cpp).
//   0x007fd429 -- reads esi as its argument; 0x007fd466 and 0x007fd4c3 call
//     it with esi loaded, and 0x007fd466 also takes an argument in eax
//     (net/unknown007f0f1b.cpp, vp6state.cpp).
//   0x007fc60c -- the library's own memset (vp6alloc.cpp).
//   0x007fdd78 -- pusha, cpuid, rdtsc (cpufeatures.cpp).

}  // namespace nfs::video

NFS_BIND_CODE(0x007fb8f9, nfs::video::Release_7fb8f9);
NFS_DIAGNOSTIC_CODE(0x007fb8f9, nfs::video::Release_7fb8f9);
NFS_BIND_CODE(0x007fb998, nfs::video::Reserve_7fb998);
NFS_DIAGNOSTIC_CODE(0x007fb998, nfs::video::Reserve_7fb998);
NFS_BIND_CODE(0x007fba80, nfs::video::Create_7fba80);
NFS_DIAGNOSTIC_CODE(0x007fba80, nfs::video::Create_7fba80);
NFS_BIND_CODE(0x007fbb31, nfs::video::Init_7fbb31);
NFS_DIAGNOSTIC_CODE(0x007fbb31, nfs::video::Init_7fbb31);
NFS_BIND_CODE(0x007fbb7c, nfs::video::Store_7fbb7c);
NFS_DIAGNOSTIC_CODE(0x007fbb7c, nfs::video::Store_7fbb7c);
NFS_BIND_CODE(0x007fbca3, nfs::video::Configure_7fbca3);
NFS_DIAGNOSTIC_CODE(0x007fbca3, nfs::video::Configure_7fbca3);
NFS_BIND_CODE(0x007fbe2f, nfs::video::Select_7fbe2f);
NFS_DIAGNOSTIC_CODE(0x007fbe2f, nfs::video::Select_7fbe2f);
NFS_BIND_CODE(0x007fc5f5, nfs::video::Alloc_7fc5f5);
NFS_DIAGNOSTIC_CODE(0x007fc5f5, nfs::video::Alloc_7fc5f5);
NFS_BIND_CODE(0x007fc603, nfs::video::Free_7fc603);
NFS_DIAGNOSTIC_CODE(0x007fc603, nfs::video::Free_7fc603);
NFS_BIND_CODE(0x007fc6c6, nfs::video::InitTables_7fc6c6);
NFS_DIAGNOSTIC_CODE(0x007fc6c6, nfs::video::InitTables_7fc6c6);
NFS_BIND_CODE(0x007fca52, nfs::video::Store_7fca52);
NFS_DIAGNOSTIC_CODE(0x007fca52, nfs::video::Store_7fca52);
NFS_BIND_CODE(0x007fca60, nfs::video::Store_7fca60);
NFS_DIAGNOSTIC_CODE(0x007fca60, nfs::video::Store_7fca60);
NFS_BIND_CODE(0x007fca71, nfs::video::Store_7fca71);
NFS_DIAGNOSTIC_CODE(0x007fca71, nfs::video::Store_7fca71);
NFS_BIND_CODE(0x007fca82, nfs::video::Scatter_7fca82);
NFS_DIAGNOSTIC_CODE(0x007fca82, nfs::video::Scatter_7fca82);
NFS_BIND_CODE(0x007fd022, nfs::video::CopyTable_7fd022);
NFS_DIAGNOSTIC_CODE(0x007fd022, nfs::video::CopyTable_7fd022);
NFS_BIND_CODE(0x007fd78e, nfs::video::Filter_7fd78e);
NFS_DIAGNOSTIC_CODE(0x007fd78e, nfs::video::Filter_7fd78e);
NFS_BIND_CODE(0x007fd823, nfs::video::Filter_7fd823);
NFS_DIAGNOSTIC_CODE(0x007fd823, nfs::video::Filter_7fd823);
NFS_BIND_CODE(0x007fd8b8, nfs::video::Filter_7fd8b8);
NFS_DIAGNOSTIC_CODE(0x007fd8b8, nfs::video::Filter_7fd8b8);
NFS_BIND_CODE(0x007fd952, nfs::video::Filter_7fd952);
NFS_DIAGNOSTIC_CODE(0x007fd952, nfs::video::Filter_7fd952);
NFS_BIND_CODE(0x007fd98f, nfs::video::Filter_7fd98f);
NFS_DIAGNOSTIC_CODE(0x007fd98f, nfs::video::Filter_7fd98f);
NFS_BIND_CODE(0x007fd9ea, nfs::video::Filter_7fd9ea);
NFS_DIAGNOSTIC_CODE(0x007fd9ea, nfs::video::Filter_7fd9ea);
NFS_BIND_CODE(0x007fda46, nfs::video::Filter_7fda46);
NFS_DIAGNOSTIC_CODE(0x007fda46, nfs::video::Filter_7fda46);
NFS_BIND_CODE(0x007fdbf5, nfs::video::Filter_7fdbf5);
NFS_DIAGNOSTIC_CODE(0x007fdbf5, nfs::video::Filter_7fdbf5);
NFS_BIND_CODE(0x007fdc4c, nfs::video::Filter_7fdc4c);
NFS_DIAGNOSTIC_CODE(0x007fdc4c, nfs::video::Filter_7fdc4c);
NFS_BIND_CODE(0x007fde8f, nfs::video::Select_7fde8f);
NFS_DIAGNOSTIC_CODE(0x007fde8f, nfs::video::Select_7fde8f);
