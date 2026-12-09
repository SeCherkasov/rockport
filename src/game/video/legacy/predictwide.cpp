#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
void FetchAndBlend_8185f1(const unsigned char* source, void* destination, int pitch, const void* firstRow, const void* secondRow);
}  // namespace nfs::video



// PredictBlock, EA library unit 19.

// Driver library (unassigned_19.obj): the chooser of the 8-wide prediction
// kernels. The kernels themselves are MMX without `emms`; this body touches
// neither vector nor x87 registers, so the tag word passes through untouched.

namespace nfs::audio {
namespace {

using Kernel818638Fn = void(const unsigned char* source, void* destination,
                            int pitch, int step, int width, int height,
                            const void* row);
using Pair818638Fn = void(const unsigned char* source, void* destination,
                          int pitch, const void* firstRow,
                          const void* secondRow);
using Widen818638Fn = void(const void* block, void* destination, int width);

}  // namespace

// 0x00818638, 387 bytes. Picks the kernel from the distance between the two
// reference pointers: one byte apart, one row apart (`pitch`), or a row minus
// or plus one byte; any other distance, and zero, picks none. Cdecl, seven
// stack words, bare `ret`; reached only through a table (no direct caller).
//   E+4 `from`, E+8 `to`, E+0xC destination, E+0x10 pitch, E+0x14 and E+0x18
//   the rows of the weight tables, E+0x1C the output form.
// With the form set, the kernel fills a 0x100-byte scratch block (weights at
// 0x0090B870, 0x40 bytes a row) and 0x008187BB widens it into the
// destination -- also when no kernel was picked, as the original does (it
// falls through to that call from the last `jne`). Without it, the kernel
// writes the destination directly (weights at 0x0090B770, 0x20 a row).
void PredictBlock_818638(const unsigned char* from, const unsigned char* to,
                         void* destination, int pitch, unsigned firstRow,
                         unsigned secondRow, int form) {
    // The kernels read from the lower of the two pointers: the original
    // keeps it in edx (0x0081864D), `to` when `to` lies below `from`.
    const unsigned char* low = from;
    int distance = static_cast<int>(reinterpret_cast<unsigned>(to) -
                                    reinterpret_cast<unsigned>(from));
    if (distance < 0) {
        low = to;
        distance = static_cast<int>(reinterpret_cast<unsigned>(from) -
                                    reinterpret_cast<unsigned>(to));
    }
    if (distance == 0) {
        return;
    }

    if (form != 0) {
        alignas(8) unsigned char block[0x100];
        const void* const first =
            ::nfs::video::SimdFilterConstants().sse2Prediction.FourTap(firstRow);
        const void* const second =
            ::nfs::video::SimdFilterConstants().sse2Prediction.FourTap(secondRow);
        if (distance == 1) {
            ::nfs::CodeAt<Kernel818638Fn>(0x0081810fu)(low, block, pitch, 1,
                                                       8, 8, first);
        } else if (distance == pitch) {
            ::nfs::CodeAt<Kernel818638Fn>(0x008181aeu)(low, block, pitch,
                                                       pitch, 8, 8, second);
        } else if (distance == pitch - 1) {
            ::nfs::CodeAt<Pair818638Fn>(0x008185f1u)(low - 1, block, pitch,
                                                     first, second);
        } else if (distance == pitch + 1) {
            ::nfs::CodeAt<Pair818638Fn>(0x008185f1u)(low, block, pitch,
                                                     first, second);
        }
        ::nfs::CodeAt<Widen818638Fn>(0x008187bbu)(block, destination, 8);
        return;
    }

    const void* const first =
        ::nfs::video::SimdFilterConstants().sse2Prediction.TwoTap(firstRow);
    const void* const second =
        ::nfs::video::SimdFilterConstants().sse2Prediction.TwoTap(secondRow);
    if (distance == 1) {
        ::nfs::CodeAt<Kernel818638Fn>(0x00818486u)(low, destination, pitch,
                                                   1, 8, 0x10, first);
    } else if (distance == pitch) {
        ::nfs::CodeAt<Kernel818638Fn>(0x008184e5u)(low, destination, pitch,
                                                   pitch, 8, 0x10, second);
    } else if (distance == pitch - 1) {
        ::nfs::CodeAt<Pair818638Fn>(0x008183cau)(low - 1, destination, pitch,
                                                 first, second);
    } else if (distance == pitch + 1) {
        ::nfs::CodeAt<Pair818638Fn>(0x008183cau)(low, destination, pitch,
                                                 first, second);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00818638, nfs::audio::PredictBlock_818638);
NFS_DIAGNOSTIC_CODE(0x00818638, nfs::audio::PredictBlock_818638);
