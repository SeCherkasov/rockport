#include "game/video/vp6/vp6_saturation_table.h"
#include "game/video/vp6/vp6_frame_filters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"
#include "game/video/vp6/vp6_filter_coefficient_catalog.h"
#include "game/video/vp6/vp6_frame_filter_tables.h"
#include "game/video/vp6/vp6_scan_order.h"

namespace nfs::video {
void FilterAcross_817bbd( const unsigned char* source, unsigned char* destination, int pitch, [[maybe_unused]] int step, int rows, int destinationStep, const unsigned char* row);;
using FilterAcross_817bbdFn = void( const unsigned char* source, unsigned char* destination, int pitch, [[maybe_unused]] int step, int rows, int destinationStep, const unsigned char* row);;
void FilterDown_817c43( const unsigned char* source, unsigned char* destination, int pitch, [[maybe_unused]] int step, int rows, int destinationStep, const unsigned char* row);;
using FilterDown_817c43Fn = void( const unsigned char* source, unsigned char* destination, int pitch, [[maybe_unused]] int step, int rows, int destinationStep, const unsigned char* row);;
void FilterBoth_817f21( const unsigned char* source, unsigned char* destination, int pitch, const unsigned char* first, const unsigned char* second);;
using FilterBoth_817f21Fn = void( const unsigned char* source, unsigned char* destination, int pitch, const unsigned char* first, const unsigned char* second);;
}  // namespace nfs::video

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
int FoldSignedOffset_804cc1(int a, int b);
}  // namespace nfs::video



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

}  // namespace

// 0x007FD327, 258 bytes. Dequantise one 8x8 block of coefficients: the
// output (64 shorts) is cleared, then each scan position k takes the source
// coefficient at the zigzag index from the dword table 0x008C44B8, and the
// plane's parameter bank (byte table 0x008C47B8, 0x100 bytes each) supplies
// dead-zone thresholds (+0x590), offsets (+0x390) and scales (+0x190). A
// coefficient inside the dead zone writes nothing and bumps the zero-run
// counter that selects the extra threshold at +0x790. cdecl, bare `ret`.
void Dequantise_7fd327(unsigned char* context, const short* source,
                       short* out, unsigned char plane) {
    const unsigned bank =
        static_cast<unsigned>(
            reinterpret_cast<const unsigned char*>(NFS_AT(rdata_008C47B8))[plane])
        << 8;
    unsigned char* params = context + bank;
    ::nfs::FillWords(out, 0, 0x20);
    unsigned char run = 0;
    {
        const int value = source[0];
        const int limit = At<int>(params, 0x590);
        if (value >= limit) {
            const unsigned product =
                static_cast<unsigned>(At<int>(params, 0x390) + value) *
                static_cast<unsigned>(At<int>(params, 0x190));
            out[0] = static_cast<short>(static_cast<int>(product) >> 16);
        } else if (value > -limit) {
            run = 1;
        } else {
            const unsigned product =
                static_cast<unsigned>(value - At<int>(params, 0x390)) *
                static_cast<unsigned>(At<int>(params, 0x190));
            out[0] =
                static_cast<short>(static_cast<int>(product + 0xffffu) >> 16);
        }
    }
    const unsigned* scan = ::nfs::Opaque(ScanOrderCatalog().ZigZag());
    for (unsigned k = 1; k < 0x40; ++k) {
        const unsigned index = scan[k];
        const int limit = At<int>(params, 0x590 + index * 4) +
                          At<int>(params, 0x790 + run * 4u);
        const int value = source[index];
        if (value >= limit) {
            const unsigned product =
                static_cast<unsigned>(At<int>(params, 0x390 + index * 4) +
                                      value) *
                static_cast<unsigned>(At<int>(params, 0x190 + index * 4));
            out[k] = static_cast<short>(static_cast<int>(product) >> 16);
            run = 0;
        } else if (value > -limit) {
            ++run;
        } else {
            const unsigned product =
                static_cast<unsigned>(value -
                                      At<int>(params, 0x390 + index * 4)) *
                static_cast<unsigned>(At<int>(params, 0x190 + index * 4));
            out[k] =
                static_cast<short>(static_cast<int>(product + 0xffffu) >> 16);
            run = 0;
        }
    }
}

// 0x007FDBF5 -- cdecl, seven stack words, bare `ret`: two-tap filter.
using TwoTapFn7fdceb = void(unsigned char* source, unsigned char* out,
                            int stride, int tap, unsigned rows,
                            unsigned columns, const int* weights);
// 0x007FDCB3 -- cdecl, five stack words, bare `ret`: separable filter.
using FourTapFn7fdceb = void(unsigned char* source, unsigned char* out,
                             int stride, const int* first,
                             const int* second);

// 0x007FDCEB, 141 bytes. Pick the sub-pixel filter for a predicted 8x8
// block from the two candidate source addresses: one byte apart is a
// horizontal two-tap (weights `horizontal`), one row apart a vertical
// two-tap (weights `vertical`), a diagonal neighbour (row -1 or +1 byte)
// the separable filter from the lower address (one byte back for row-1).
// Weight pairs live at 0x0090A378, eight bytes each. cdecl, bare `ret`.
void FilterPrediction_7fdceb(unsigned char* first, unsigned char* second,
                             unsigned char* out, int stride,
                             int horizontal, int vertical) {
    unsigned char* low = first;
    int distance = static_cast<int>(second - first);
    if (distance < 0) {
        low = second;
        distance = static_cast<int>(first - second);
    }
    const int* weights = FilterCoefficientCatalog().TwoTapPhases();
    if (distance == 1) {
        ::nfs::CodeAt<TwoTapFn7fdceb>(0x007fdbf5u)(
            low, out, stride, 1, 8, 8, weights + horizontal * 2);
        return;
    }
    if (distance == stride) {
        ::nfs::CodeAt<TwoTapFn7fdceb>(0x007fdbf5u)(
            low, out, stride, stride, 8, 8, weights + vertical * 2);
        return;
    }
    if (distance == stride - 1) {
        --low;
    } else if (distance != stride + 1) {
        return;
    }
    ::nfs::CodeAt<FourTapFn7fdceb>(0x007fdcb3u)(low, out, stride,
                                                weights + horizontal * 2,
                                                weights + vertical * 2);
}

// 0x00804CC1 -- cdecl, two stack words, bare `ret`: fold the filter
// response against the strength limit (FoldSignedOffset_804cc1).
using FoldFn803f91 = int(int limit, int response);

// The VP6 saturation table at 0x009C6C00 (built in video/vp6.cpp), read
// with a signed index exactly as `mov al,[reg+0x9c6c00]` does.
static inline unsigned char Saturate803e34(int index) {
    return ::nfs::video::Vp6SaturationCenter()[index];
}

// The edge response the loop filters share: taps p1 (two before the
// edge), p0, q0 and q1 (one past), `(3*(q0-p0) - q1 + p1 + 4) >> 3`.
static inline int EdgeResponse803e34(int p1, int p0, int q0, int q1) {
    return ((q0 - p0) * 3 - q1 + p1 + 4) >> 3;
}

// Strength limit for the current quantiser from the int table the global
// 0x009C67E0 points at (`mov ecx,ds:0x9c67e0; mov eax,[ecx+eax*4]`).
static inline int StrengthLimit803e34(int quantiser) {
    return FrameFilterTables().selectedEdgeLimits[quantiser];
}

// Horizontal edge (across rows) over `count` columns with the fold call.
[[gnu::always_inline]] static inline void FilterRowEdge803e34(int quantiser,
                                                       unsigned char* edge,
                                                       int stride,
                                                       int count) {
    const int limit = StrengthLimit803e34(quantiser);
    unsigned char* above = edge - stride;
    const unsigned char* farAbove = edge - stride * 2;
    do {
        const int response = EdgeResponse803e34(*farAbove, *above, *edge,
                                                edge[stride]);
        const int delta =
            ::nfs::Named<FoldFn803f91>(&::nfs::video::FoldSignedOffset_804cc1)(limit, response);
        *above = Saturate803e34(*above + delta);
        *edge = Saturate803e34(*edge - delta);
        ++edge;
        ++farAbove;
        ++above;
    } while (--count != 0);
}

// Vertical edge (across columns) over `count` rows with the fold call.
[[gnu::always_inline]] static inline void FilterColumnEdge803e34(int quantiser,
                                                          unsigned char* edge,
                                                          int stride,
                                                          int count) {
    const int limit = StrengthLimit803e34(quantiser);
    do {
        const int q0 = edge[0];
        const int p0 = edge[-1];
        const int response = EdgeResponse803e34(edge[-2], p0, q0, edge[1]);
        const int delta =
            ::nfs::Named<FoldFn803f91>(&::nfs::video::FoldSignedOffset_804cc1)(limit, response);
        edge[-1] = Saturate803e34(p0 + delta);
        edge[0] = Saturate803e34(q0 - delta);
        edge += stride;
    } while (--count != 0);
}

// 0x00803F91, 107 bytes. Vertical edge filter over 8 rows. cdecl, bare
// `ret`.
void FilterColumnEdge8_803f91(int quantiser, unsigned char* edge,
                              int stride) {
    FilterColumnEdge803e34(quantiser, edge, stride, 8);
}

// 0x00803FFC, 127 bytes. Horizontal edge filter over 8 columns. cdecl,
// bare `ret`.
void FilterRowEdge8_803ffc(int quantiser, unsigned char* edge, int stride) {
    FilterRowEdge803e34(quantiser, edge, stride, 8);
}

// 0x0080407B, 107 bytes. Vertical edge filter over 12 rows. cdecl, bare
// `ret`.
void FilterColumnEdge12_80407b(int quantiser, unsigned char* edge,
                               int stride) {
    FilterColumnEdge803e34(quantiser, edge, stride, 12);
}

// 0x008040E6, 127 bytes. Horizontal edge filter over 12 columns. cdecl,
// bare `ret`.
void FilterRowEdge12_8040e6(int quantiser, unsigned char* edge,
                            int stride) {
    FilterRowEdge803e34(quantiser, edge, stride, 12);
}

// 0x0080710B, 111 bytes. Decode one bool from the range coder at `coder`
// (+0x4 range, +0x8 value, +0xC bits left, +0x10 read position, +0x14
// buffer) with an 8-bit probability, then renormalise the range to at
// least 0x80, pulling a byte whenever the bit count runs out. Answers
// the bit. cdecl, bare `ret`.
int DecodeBool_80710b(unsigned char* coder, unsigned probability) {
    int bit = 0;
    unsigned bits = At<unsigned>(coder, 0xc);
    unsigned value = At<unsigned>(coder, 0x8);
    unsigned range = At<unsigned>(coder, 0x4);
    const unsigned split = (((range - 1) * probability) >> 8) + 1;
    const unsigned bigSplit = split << 24;
    if (value >= bigSplit) {
        range -= split;
        value -= bigSplit;
        bit = 1;
    } else {
        range = split;
    }
    while (range < 0x80) {
        range += range;
        value += value;
        if (--bits == 0) {
            const unsigned position = At<unsigned>(coder, 0x10);
            value |= At<unsigned char*>(coder, 0x14)[position];
            bits = 8;
            At<unsigned>(coder, 0x10) = position + 1;
        }
    }
    At<unsigned>(coder, 0x4) = range;
    At<unsigned>(coder, 0xc) = bits;
    At<unsigned>(coder, 0x8) = value;
    return bit;
}

// 0x00805501, 382 bytes. Edge-preserving smoothing of an 8x8 block: each
// output pixel is (C*wsum + sum(n_k*w_k) + 0x80) >> 8 over its eight
// neighbours, clamped to 0..255, where w_k = strength - (|C-n_k|*mult >> 2)
// + 0x20 is forced to the table value at 0x0090ACB8[quantiser] below -0x40,
// to 0 below zero and to `limit` above it, and wsum = 0x100 - sum(w_k).
// strength comes from `strengths[quantiser]`, or context+0x8 minus 100
// when that exceeds 100; limit = min(3*strength, 32); mult is 8 for an
// `energy` in (0x800, 0x8000] and 4 otherwise. cdecl, bare `ret`.
void SmoothBlock_805501(unsigned char* context, const unsigned char* source,
                        unsigned char* out, int stride, int quantiser,
                        const int* strengths, unsigned energy) {
    int strength = static_cast<const volatile int*>(strengths)[quantiser];
    const int floor = FilterCoefficientCatalog().ReadSmoothingFloor(quantiser);
    const int override = At<volatile int>(context, 0x8);
    int mult = 4;
    if (override > 100) {
        strength = override - 100;
    }
    if (energy > 0x8000) {
        mult = 4;
    } else if (energy > 0x800) {
        mult = 8;
    }
    int limit = strength * 3;
    if (limit > 0x20) {
        limit = 0x20;
    }
    const int s = stride;
    const unsigned char* line = source;
    for (int row = 8; row != 0; --row) {
        for (unsigned x = 0; x < 8; ++x) {
            const unsigned char* p = line + x;
            int neighbours[8];
            neighbours[0] = p[-s - 1];
            neighbours[1] = p[-s];
            neighbours[2] = p[-s + 1];
            neighbours[3] = p[-1];
            neighbours[4] = p[1];
            neighbours[5] = p[s - 1];
            neighbours[6] = p[s];
            neighbours[7] = p[s + 1];
            const int centre = p[0];
            int weightSum = 0x100;
            int accumulator = 0x80;
            for (unsigned k = 0; k < 8; ++k) {
                const int neighbour = neighbours[k];
                int distance = centre - neighbour;
                if (distance <= 0) {
                    distance = neighbour - centre;
                }
                int weight = strength - ((distance * mult) >> 2) + 0x20;
                if (weight < -0x40) {
                    weight = floor;
                } else if (weight < 0) {
                    weight = 0;
                } else if (weight > limit) {
                    weight = limit;
                }
                weightSum -= weight;
                accumulator += neighbour * weight;
            }
            int value = (centre * weightSum + accumulator) >> 8;
            if (value < 0) {
                value = 0;
            } else if (value > 0xff) {
                value = 0xff;
            }
            out[x] = static_cast<unsigned char>(value);
        }
        line += s;
        out += s;
    }
}

// Edge weight between two pixels for 0x008052E5: strength + 2*(16 - |a-b|),
// forced to `floor` below -0x40, to 0 below zero and to `limit` above it.
static inline short EdgeWeight8052e5(int a, int b, int strength, int floor,
                                     int limit) {
    int distance = a - b;
    if (distance <= 0) {
        distance = b - a;
    }
    int weight = strength + (0x10 - distance) * 2;
    if (weight < -0x40) {
        weight = floor;
    } else if (weight < 0) {
        weight = 0;
    } else if (weight > limit) {
        weight = limit;
    }
    return static_cast<short>(weight);
}

// 0x008052E5, 540 bytes. Weighted 4-neighbour smoothing of an 8x8 block.
// Two short tables on the stack hold the edge weights first: vertical[9][8]
// between row r-1 and row r (frame -0xAC), horizontal[8][9] between pixel x-1
// and x (-0x13C). Each output is then (C*(0x80 - four weights) + sum of
// neighbour*weight + 0x40) >> 7, clamped to 0..255. strength is
// strengths[quantiser], floor 0x0090ACB8[quantiser], limit min(3*strength,
// 24). The first word is not read. cdecl, bare `ret`.
void SmoothBlockWeighted_8052e5(void* unused, const unsigned char* source,
                                unsigned char* out, int stride,
                                int quantiser, const int* strengths) {
    (void)unused;
    const int strength = static_cast<const volatile int*>(strengths)[quantiser];
    const int floor = FilterCoefficientCatalog().ReadSmoothingFloor(quantiser);
    int limit = strength * 3;
    if (limit > 0x18) {
        limit = 0x18;
    }
    const int s = stride;
    short horizontal[8][9];
    short vertical[9][8];
    for (int row = 0; row < 9; ++row) {
        const unsigned char* line = source + row * s;
        for (int x = 0; x < 8; ++x) {
            vertical[row][x] =
                EdgeWeight8052e5(line[x], line[x - s], strength, floor, limit);
        }
    }
    for (int row = 0; row < 8; ++row) {
        const unsigned char* line = source + row * s;
        for (unsigned x = 0; x < 9; ++x) {
            horizontal[row][x] =
                EdgeWeight8052e5(line[x], line[x - 1], strength, floor, limit);
        }
    }
    for (int row = 0; row < 8; ++row) {
        const unsigned char* line = source + row * s;
        unsigned char* target = out + row * s;
        for (unsigned x = 0; x < 8; ++x) {
            const int left = horizontal[row][x];
            const int up = vertical[row][x];
            const int down = vertical[row + 1][x];
            const int right = horizontal[row][x + 1];
            const int centre = 0x80 - right - down - up - left;
            int sum = centre * line[x] + line[x + 1] * right +
                      line[x + s] * down + line[x - 1] * left +
                      line[x - s] * up;
            int value = (sum + 0x40) >> 7;
            if (value < 0) {
                value = 0;
            } else if (value > 0xff) {
                value = 0xff;
            }
            target[x] = static_cast<unsigned char>(value);
        }
    }
}

// Function pointers held in .data (`call DWORD PTR ds:0x9c6a64` etc.),
// all cdecl.
using CopyFiveFn7fff3e = void(void* target, unsigned char* first,
                              unsigned char* second, void* block, int size);
using CopyFourFn7fff3e = void(void* target, void* block,
                              unsigned char* source, int size);
using CopyFourBFn7fff3e = void(void* target, unsigned char* source,
                               void* block, int size);

// 0x007FFF3E, 187 bytes. Clear the 32-word block at context+0x274 and
// reconstruct by the mode at +0x8: mode 0 through the pointer at
// 0x009C6A64 from +0x25C and +0x254; a mode flagged in the table at
// 0x0090A2D0 prepares with 0x008076A3 and goes through 0x009C6A68; mode 5
// through 0x009C6A64 from +0x25C and +0x24C; anything else through
// 0x009C6A6C. Every source is offset by +0x70. cdecl, bare `ret`.
void Reconstruct_7fff3e(unsigned char* context, int argument) {
    ::nfs::FillWords(At<void*>(context, 0x274), 0, 0x20);
    const int mode = At<int>(context, 0x8);
    unsigned char* second;
    if (mode == 0) {
        second = At<unsigned char*>(context, 0x254);
    } else if (FilterCoefficientCatalog().MotionPredictionModes()[mode] != 0) {
        Vp6FrameFilters::PredictMotionBlock(
            context, At<unsigned char*>(context, 0x288), argument);
        Global<CopyFourFn7fff3e*>(NFS_AT(bss_009C6A68))(
            At<void*>(context, 0x288), At<void*>(context, 0x274),
            At<unsigned char*>(context, 0x25c) + At<int>(context, 0x70),
            At<int>(context, 0x74));
        return;
    } else if (mode == 5) {
        second = At<unsigned char*>(context, 0x24c);
    } else {
        Global<CopyFourBFn7fff3e*>(NFS_AT(bss_009C6A6C))(
            At<void*>(context, 0x288),
            At<unsigned char*>(context, 0x25c) + At<int>(context, 0x70),
            At<void*>(context, 0x274), At<int>(context, 0x74));
        return;
    }
    const int offset = At<int>(context, 0x70);
    Global<CopyFiveFn7fff3e*>(NFS_AT(bss_009C6A64))(
        At<void*>(context, 0x288), At<unsigned char*>(context, 0x25c) + offset,
        second + offset, At<void*>(context, 0x274), At<int>(context, 0x74));
}

// 0x00817BBD / 0x00817C43 -- cdecl, seven stack words, bare `ret`:
// horizontal and vertical two-tap filters.
using TwoTapFn817cc0 = void(unsigned char* source, unsigned char* out,
                            int stride, int tap, int rows, int columns,
                            const unsigned char* weights);
// 0x00817F21 -- cdecl, five stack words, bare `ret`: separable filter.
using FourTapFn817cc0 = void(unsigned char* source, unsigned char* out,
                             int stride, const unsigned char* first,
                             const unsigned char* second);

// 0x00817CC0, 175 bytes. The sibling of 0x007FDCEB with its own filters and
// weight table (0x0090B440, 32 bytes an entry): one byte apart goes to
// 0x00817BBD, one row apart to 0x00817C43, a diagonal neighbour to
// 0x00817F21 from the lower address (one byte back for row-1).
// cdecl, bare `ret`.
void FilterPrediction_817cc0(unsigned char* first, unsigned char* second,
                             unsigned char* out, int stride,
                             int horizontal, int vertical) {
    unsigned char* low = first;
    int distance = static_cast<int>(second - first);
    if (distance < 0) {
        low = second;
        distance = static_cast<int>(first - second);
    }
    if (distance == 1) {
        ::nfs::Named<::nfs::video::FilterAcross_817bbdFn>(&::nfs::video::FilterAcross_817bbd)(
            low, out, stride, 1, 8, 8, static_cast<const unsigned char*>(SimdFilterConstants().mmxPrediction.TwoTap(horizontal)));
        return;
    }
    if (distance == stride) {
        ::nfs::Named<::nfs::video::FilterDown_817c43Fn>(&::nfs::video::FilterDown_817c43)(
            low, out, stride, stride, 8, 8, static_cast<const unsigned char*>(SimdFilterConstants().mmxPrediction.TwoTap(vertical)));
        return;
    }
    if (distance == stride - 1) {
        --low;
    } else if (distance != stride + 1) {
        return;
    }
    ::nfs::Named<::nfs::video::FilterBoth_817f21Fn>(&::nfs::video::FilterBoth_817f21)(
        low, out, stride, static_cast<const unsigned char*>(SimdFilterConstants().mmxPrediction.TwoTap(horizontal)),
        static_cast<const unsigned char*>(SimdFilterConstants().mmxPrediction.TwoTap(vertical)));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fd327, nfs::video::Dequantise_7fd327);
NFS_DIAGNOSTIC_CODE(0x007fd327, nfs::video::Dequantise_7fd327);
NFS_BIND_CODE(0x007fdceb, nfs::video::FilterPrediction_7fdceb);
NFS_DIAGNOSTIC_CODE(0x007fdceb, nfs::video::FilterPrediction_7fdceb);
NFS_BIND_CODE(0x00803f91, nfs::video::FilterColumnEdge8_803f91);
NFS_DIAGNOSTIC_CODE(0x00803f91, nfs::video::FilterColumnEdge8_803f91);
NFS_BIND_CODE(0x00803ffc, nfs::video::FilterRowEdge8_803ffc);
NFS_DIAGNOSTIC_CODE(0x00803ffc, nfs::video::FilterRowEdge8_803ffc);
NFS_BIND_CODE(0x0080407b, nfs::video::FilterColumnEdge12_80407b);
NFS_DIAGNOSTIC_CODE(0x0080407b, nfs::video::FilterColumnEdge12_80407b);
NFS_BIND_CODE(0x008040e6, nfs::video::FilterRowEdge12_8040e6);
NFS_DIAGNOSTIC_CODE(0x008040e6, nfs::video::FilterRowEdge12_8040e6);
NFS_BIND_CODE(0x0080710b, nfs::video::DecodeBool_80710b);
NFS_DIAGNOSTIC_CODE(0x0080710b, nfs::video::DecodeBool_80710b);
NFS_BIND_CODE(0x00805501, nfs::video::SmoothBlock_805501);
NFS_DIAGNOSTIC_CODE(0x00805501, nfs::video::SmoothBlock_805501);
NFS_BIND_CODE(0x008052e5, nfs::video::SmoothBlockWeighted_8052e5);
NFS_DIAGNOSTIC_CODE(0x008052e5, nfs::video::SmoothBlockWeighted_8052e5);
NFS_BIND_CODE(0x007fff3e, nfs::video::Reconstruct_7fff3e);
NFS_DIAGNOSTIC_CODE(0x007fff3e, nfs::video::Reconstruct_7fff3e);
NFS_BIND_CODE(0x00817cc0, nfs::video::FilterPrediction_817cc0);
NFS_DIAGNOSTIC_CODE(0x00817cc0, nfs::video::FilterPrediction_817cc0);
