#include "game/video/vp6/vp6_frame_filters.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_filter_coefficient_catalog.h"

// SmoothBlockWeighted, EA library unit 16.

namespace nfs::video {
namespace {

// Edge weight between two neighbouring pixels: strength - |a - b| + 0x20,
// forced to `floor` below -0x40 (signed `jge` at 0x00804D87), to 0 below
// zero and to `limit` above it. The difference is taken as `a - b` when
// that is above zero, `b - a` otherwise. Kept as a 16-bit word.
short EdgeWeight_804cfe(int a, int b, int strength, int floor, int limit) {
    int distance = a - b;
    if (distance <= 0) {
        distance = b - a;
    }
    int weight = strength - distance + 0x20;
    if (weight < -0x40) {
        weight = floor;
    } else if (weight < 0) {
        weight = 0;
    } else if (weight > limit) {
        weight = limit;
    }
    return static_cast<short>(weight);
}

}  // namespace

// 0x00804CFE, 1511 bytes. Weighted four-neighbour smoothing of an 8x8
// block, the routine stored at 0x009C6ADC in the plain mode (sibling of
// 0x008052E5, which weighs 2 * (16 - |a - b|) and caps at 24). Two tables of
// 16-bit weights are built first: vertical[9][8] between row r - 1 and row
// r (frame -0x168), horizontal[8][9] between pixel x - 1 and x (-0xD8).
// Each output is then (C * (0x80 - four weights) + sum of neighbour *
// weight + 0x40) >> 7 (`sar`), clamped to 0..255. The eight answers of a row
// are all computed before the first of them is stored (0x0080527B), so the
// row above is read as it was. strength is strengths[quantiser], floor
// 0x0090ACB8[quantiser], limit min(3 * strength, 32) (`jle` at 0x00804D3E).
// The first word is not read. Cdecl, six stack words, bare `ret`.
void Vp6FrameFilters::SmoothWeightedBlock(void* unused, const unsigned char* source,
                                unsigned char* out, int stride,
                                int quantiser, const int* strengths) {
    (void)unused;
    const int strength = static_cast<const volatile int*>(strengths)[quantiser];
    const int floor = FilterCoefficientCatalog().ReadSmoothingFloor(quantiser);
    int limit = strength * 3;
    if (limit > 0x20) {
        limit = 0x20;
    }
    const int s = stride;
    short vertical[9][8];
    short horizontal[8][9];
    for (int row = 0; row < 9; ++row) {
        const unsigned char* line = source + row * s;
        for (int x = 0; x < 8; ++x) {
            vertical[row][x] = EdgeWeight_804cfe(line[x], line[x - s],
                                                 strength, floor, limit);
        }
    }
    for (int row = 0; row < 8; ++row) {
        const unsigned char* line = source + row * s;
        for (unsigned x = 0; x < 9; ++x) {
            horizontal[row][x] = EdgeWeight_804cfe(line[x], line[x - 1],
                                                   strength, floor, limit);
        }
    }
    for (int row = 0; row < 8; ++row) {
        const unsigned char* line = source + row * s;
        unsigned char* target = out + row * s;
        int values[8];
        for (unsigned x = 0; x < 8; ++x) {
            const int left = horizontal[row][x];
            const int right = horizontal[row][x + 1];
            const int up = vertical[row][x];
            const int down = vertical[row + 1][x];
            const int centre = 0x80 - right - down - up - left;
            const int sum = centre * line[x] + line[x + s] * down +
                            line[x - 1] * left + line[x - s] * up +
                            line[x + 1] * right;
            int value = (sum + 0x40) >> 7;
            if (value < 0) {
                value = 0;
            } else if (value > 0xff) {
                value = 0xff;
            }
            values[x] = value;
        }
        for (unsigned x = 0; x < 8; ++x) {
            target[x] = static_cast<unsigned char>(values[x]);
        }
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00804cfe, nfs::video::Vp6FrameFilters::SmoothWeightedBlock);
NFS_DIAGNOSTIC_CODE(0x00804cfe, nfs::video::Vp6FrameFilters::SmoothWeightedBlock);
