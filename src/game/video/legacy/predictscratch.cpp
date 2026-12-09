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
void FetchAndBlend_817d6f(const unsigned char* source, void* destination, int pitch, const void* firstRow, const void* secondRow);
}  // namespace nfs::video



// PredictBlock, EA library unit 19.

// Driver library (unassigned_19.obj): the chooser of the prediction kernels
// that go through a scratch block. The kernels are MMX without `emms`; this
// body touches neither vector nor x87 registers.

namespace nfs::audio {
namespace {

using Kernel817db4Fn = void(const unsigned char* source, void* destination,
                            int pitch, int step, int width, int height,
                            const void* row);
using Pair817db4Fn = void(const unsigned char* source, void* destination,
                          int pitch, const void* firstRow,
                          const void* secondRow);
using Widen817db4Fn = void(const void* block, void* destination, int width);

}  // namespace

// 0x00817DB4, 365 bytes. The sibling of 0x00818638: picks the kernel from the
// distance between the two reference pointers (one byte, one row `pitch`, a
// row minus or plus one byte; any other distance picks none), fills a
// 0x100-byte scratch block with it and widens the block into the destination
// through 0x00816905 -- also when no kernel was picked, as the original does.
// A distance of zero does nothing. Cdecl, seven stack words, bare `ret`;
// reached only through a table (no direct caller).
//   E+4 `from`, E+8 `to`, E+0xC destination, E+0x10 pitch, E+0x14 and E+0x18
//   the rows of the weight tables, E+0x1C the kernel set: set, the tables at
//   0x0090B540 (0x40 bytes a row); clear, 0x0090B440 (0x20 a row).
void PredictBlock_817db4(const unsigned char* from, const unsigned char* to,
                         void* destination, int pitch, unsigned firstRow,
                         unsigned secondRow, int wide) {
    // The kernels read from the lower of the two pointers: the original
    // keeps it in edx (0x00817DC9), `to` when `to` lies below `from`.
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

    alignas(8) unsigned char block[0x100];
    if (distance == 1) {
        if (wide != 0) {
            ::nfs::CodeAt<Kernel817db4Fn>(0x0081788du)(
                low, block, pitch, 1, 8, 8,
                ::nfs::video::SimdFilterConstants().mmxPrediction.FourTap(firstRow));
        } else {
            ::nfs::CodeAt<Kernel817db4Fn>(0x00817bbdu)(
                low, block, pitch, 1, 8, 8,
                ::nfs::video::SimdFilterConstants().mmxPrediction.TwoTap(firstRow));
        }
    } else if (distance == pitch) {
        if (wide != 0) {
            ::nfs::CodeAt<Kernel817db4Fn>(0x00817960u)(
                low, block, pitch, pitch, 8, 8,
                ::nfs::video::SimdFilterConstants().mmxPrediction.FourTap(secondRow));
        } else {
            ::nfs::CodeAt<Kernel817db4Fn>(0x00817c43u)(
                low, block, pitch, pitch, 8, 8,
                ::nfs::video::SimdFilterConstants().mmxPrediction.TwoTap(secondRow));
        }
    } else if (distance == pitch - 1 || distance == pitch + 1) {
        const unsigned char* const source =
            distance == pitch - 1 ? low - 1 : low;
        if (wide != 0) {
            ::nfs::CodeAt<Pair817db4Fn>(0x00817d6fu)(
                source, block, pitch,
                ::nfs::video::SimdFilterConstants().mmxPrediction.FourTap(firstRow),
                ::nfs::video::SimdFilterConstants().mmxPrediction.FourTap(secondRow));
        } else {
            ::nfs::CodeAt<Pair817db4Fn>(0x00817f21u)(
                source, block, pitch,
                ::nfs::video::SimdFilterConstants().mmxPrediction.TwoTap(firstRow),
                ::nfs::video::SimdFilterConstants().mmxPrediction.TwoTap(secondRow));
        }
    }
    ::nfs::CodeAt<Widen817db4Fn>(0x00816905u)(block, destination, 8);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00817db4, nfs::audio::PredictBlock_817db4);
NFS_DIAGNOSTIC_CODE(0x00817db4, nfs::audio::PredictBlock_817db4);
