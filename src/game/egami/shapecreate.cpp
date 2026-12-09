#include "game/egami/pixel_depth.h"
#include "game/egami/shape_layout.h"
#include "game/egami/shape_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::egami {
bool InSet_7e9560(unsigned code);
int CompressedSize(unsigned format, int width, int height);
unsigned TotalSpan_7e9e40(const void* self);
}  // namespace nfs::egami

// Two more bodies of the EAGL shape library -- the same run whose assertions
// name D:\env\egami\realgraph\6\source\shape\cmn\shpcreate.cpp, and the same
// record format that egami/shape.cpp and egami/clone.cpp already describe.
//
// Routing put both of these in `video`, and that verdict is wrong for the same
// reason it is usually wrong: the witnesses are callers, and the callers are
// the video codecs. The file the assertion names, the "Created Shape" label
// next door to the labels already quoted in shape.cpp, and the descriptor
// layout shared with 0x007E9E40 all say `egami`, so `egami` is where they are.
//
// 0x007E9BF0 is the size of the image the descriptor asks for, and 0x007EADA0
// is the whole shape: measure it, allocate it, fill it in, and mark it as
// owning its own block.

namespace nfs::egami {
namespace {

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The same allocator signature shape.cpp uses: name, size, alignment, a second
// alignment, the caller's tag, and the file and line of the assertion.

// 0x007E9560 -- whether the format code is one of the eight packed ones.
using PackedFn = bool(unsigned);

// 0x007EC0B0 -- what the packed blocks of one level come to on top of the
// linear count. The original hands it the two spans in the order
// (height, width), which is the opposite of the way clone.cpp names that
// body's parameters; the body multiplies them together, so the order does not
// change the answer, and it is quoted here the way the call is written.
using BlockExtraFn = int(unsigned, int, int);

}  // namespace

// 0x007E9BF0. cdecl, one stack argument, bare `ret`. What the image data of a
// descriptor comes to, header included.
//
// The header is a flat 0x20 and it is added on every path that answers at all,
// including the two that answer before a single level is measured: a
// descriptor that carries the flag at +0x50 is not measured here, and neither
// is one whose level count is negative.
//
// Bits per pixel come from the byte table at 0x008C1798, indexed by the low
// byte of the format at +0x14, with the one value 0x0F standing for a full
// sixteen. Each level rounds its two spans up first -- by four for the three
// codes 0x60..0x62, by two in width alone for 0x68, by 32 and 16 for a packed
// format, and not at all otherwise -- then takes `(width * bits + 7) / 8` bytes
// per row.
//
// The width and height halve every level and stop at one, and the level index
// runs to the count at +0x28 inclusive. Both loop exits are kept as the
// original has them: the size test comes before the halving, the count test
// after it.
//
// Three comparisons are left out. The original guards each span, and their
// product, against 0x7FFFFFFF with a signed `jg`, which no 32-bit signed value
// answers; the tests against zero above them are the ones that can fire, and
// they are written.
unsigned Measure_7e9bf0(const void* self) {
    const unsigned format = At<unsigned>(self, 0x14);
    int width = At<int>(self, 0x18);
    int height = At<int>(self, 0x1c);
    const int levels = At<int>(self, 0x28);

    unsigned total = 0u;
    if (At<unsigned>(self, 0x50) != 0u) {
        return total + 0x20u;
    }

    unsigned bits = PixelDepth(format);
    if (bits == 0xfu) {
        bits = 0x10u;
    }

    if (width <= 0 || height <= 0) {
        return 0u;
    }
    if (levels < 0) {
        return total + 0x20u;
    }

    const bool packed = ::nfs::Named<PackedFn>(&::nfs::egami::InSet_7e9560)(format);

    int index = 0;
    for (;;) {
        int spanX;
        int spanY;
        if (format == 0x60u || format == 0x61u || format == 0x62u) {
            spanX = (width + 3) & ~3;
            spanY = (height + 3) & ~3;
        } else if (format == 0x68u) {
            spanX = (width + 1) & ~1;
            spanY = height;
        } else if (packed) {
            spanX = (width + 0x1f) & ~0x1f;
            spanY = (height + 0xf) & ~0xf;
        } else {
            spanX = width;
            spanY = height;
        }

        total += static_cast<unsigned>(
            ((spanX * static_cast<int>(bits) + 7) >> 3) * spanY);

        if (packed) {
            total += static_cast<unsigned>(
                ::nfs::Named<BlockExtraFn>(&::nfs::egami::CompressedSize)(format, spanY, spanX));
        }

        if (width == 1 && height == width) {
            break;
        }
        width >>= 1;
        height >>= 1;
        if (width < 1) {
            width = 1;
        }
        if (height < 1) {
            height = 1;
        }
        ++index;
        if (index > levels) {
            break;
        }
    }

    return total + 0x20u;
}

// 0x007EADA0. cdecl, two stack arguments, bare `ret`; it answers the shape.
//
// The size comes from 0x007E9E40, which is ours, and the block from the same
// allocator every "Created ..." line in this run uses -- aligned to 0x80 with
// a second alignment of 0x20, and blamed on line 0x2D2 of shpcreate.cpp.
//
// The last word is the same pair of masks the seven builders in shape.cpp
// carry: bit 10 is cleared and set again, which sets it and does nothing else.
// It is the bit 0x007E94F0 reads to decide whether the element owns the block
// it lives in, and the bit every copy body in elementcopy.cpp clears in the
// destination.
void* Create_7eada0(void* descriptor, unsigned tag) {
    using TotalSpanFn = unsigned(const void*);

    const unsigned span = ::nfs::Named<TotalSpanFn>(&::nfs::egami::TotalSpan_7e9e40)(descriptor);

    void* const self = ::nfs::egami::ShapeMemory::Allocate(
        reinterpret_cast<const char*>(NFS_AT(rdata_008C1950)), span, 0x80u, 0x20u, tag,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C18B0)), 0x2d2u);

    ShapeLayout::Write(self, static_cast<const ImageDescriptor*>(descriptor));

    At<unsigned>(self, 0x0) = (At<unsigned>(self, 0x0) & 0xfffffbffu) | 0x400u;
    return self;
}

}  // namespace nfs::egami

NFS_BIND_CODE(0x007e9bf0, nfs::egami::Measure_7e9bf0);
NFS_DIAGNOSTIC_CODE(0x007e9bf0, nfs::egami::Measure_7e9bf0);
NFS_BIND_CODE(0x007eada0, nfs::egami::Create_7eada0);
NFS_DIAGNOSTIC_CODE(0x007eada0, nfs::egami::Create_7eada0);
