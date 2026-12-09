#include "game/car/render/car_skin_quantization_storage.h"
#include "game/world/legacy/palette_quantizer_state.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// SpreadRowChannels, zWorld.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

namespace {

// One row of the table at 0x009AF388: four ints that are pulled towards four
// targets by a weight out of 262144. The original computes the step as
// `(value - target) * weight` in a 32-bit `imul` and divides the product by
// 262144 with the usual round-towards-zero sequence, so the product is taken
// modulo 2^32 here rather than left to signed overflow.
inline int PullTowards(int value, int target, int weight) {
    const unsigned difference =
        static_cast<unsigned>(value) - static_cast<unsigned>(target);
    const int scaled =
        static_cast<int>(difference * static_cast<unsigned>(weight));
    return value - scaled / 262144;
}

inline void PullRow(int* row, int first, int second, int third, int fourth,
                    int weight) {
    row[0] = PullTowards(row[0], first, weight);
    row[1] = PullTowards(row[1], second, weight);
    row[2] = PullTowards(row[2], third, weight);
    row[3] = PullTowards(row[3], fourth, weight);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0073C0B0. Four channels of one row of the table at 0x009AF390 spread
// outward over its neighbours, each neighbour pulled towards the same four
// targets by a weight that falls off with the distance.
//
// Neither of the first two arguments comes in on the stack: the centre row is
// in eax and the reach in ecx, and the four targets are pushed. That is
// regparm(3) in GCC's terms -- eax, edx, ecx -- with edx unused, and the one
// caller, 0x0073C260, sets exactly those two registers before the call.
//
// The table has a stride of twenty bytes and the original addresses it as
// `0x009AF390 + 20*row` with the four fields at -8, -4, 0 and +4; the fifth
// word of the row is never touched. The base literal is kept as the original
// writes it, with the negative offsets left where they are, so that the
// address in our code is the address in the image.
//
// The reach is clamped on both sides before the walk: the low end at -1, the
// high end at the row count in 0x00904A10. The weights are in the table at
// 0x009AE8B0 and are read from its SECOND word onward -- the pointer is
// advanced before it is read, once per step, so a neighbour at distance one
// takes weight[1]. Both ends advance in the same step, and the step happens
// as long as either end still has room.
void NFS_REGPARM3 SpreadRowChannels_73c0b0(int centre, int, int reach,
                                           int first, int second, int third,
                                           int fourth) {
    int low = centre - reach;
    if (low < -1) {
        low = -1;
    }

    int high = centre + reach;
    const int rows = Global<int>(::nfs::world::PaletteQuantizerState::CountAddress());
    if (high > rows) {
        high = rows;
    }

    unsigned char* table = reinterpret_cast<unsigned char*>(::nfs::world::PaletteQuantizerState::Address(::nfs::world::PaletteQuantizerState::Third));
    asm("" : "+r"(table));
    const unsigned char* weights =
        reinterpret_cast<const unsigned char*>(NFS_AT(carSkinQuantizationStorage));
    asm("" : "+r"(weights));

    int up = centre + 1;
    int down = centre - 1;

    while (up < high || down > low) {
        weights += 4;
        const int weight = *reinterpret_cast<const int*>(weights);

        if (up < high) {
            PullRow(reinterpret_cast<int*>(table + up * 20 - 8), first, second,
                    third, fourth, weight);
            ++up;
        }
        if (down > low) {
            PullRow(reinterpret_cast<int*>(table + down * 20 - 8), first,
                    second, third, fourth, weight);
            --down;
        }
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073c0b0, nfs::world::SpreadRowChannels_73c0b0);
NFS_DIAGNOSTIC_CODE(0x0073c0b0, nfs::world::SpreadRowChannels_73c0b0);
