#include "game/video/vp6/vp6_saturation_table.h"
#include "game/video/vp6/vp6_frame_filters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// FilterBand, EA library unit 16.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Absolute difference in the form the original takes it: `b - a` when that
// is above zero, `a - b` otherwise.
inline int Distance_802bec(int a, int b) {
    const int difference = b - a;
    return difference > 0 ? difference : a - b;
}

// One line of eight pixels across a block edge: w1..w8 at edge[-4 * pitch]
// through edge[3 * pitch], the edge pixel being w5. Both halves' variances
// (sum of squares less ((s + 1) >> 1) * (s >> 1)) are added to sums[low] and
// sums[high]; when both are below `flat` and |w5 - w4| is below the
// threshold the eight pixels are smoothed into out (same offsets) and the
// answer is true. Every read comes before the first write, as in the
// original, so `out` may be `edge` itself.
bool SmoothLine_802bec(const unsigned char* edge, unsigned char* out,
                       int pitch, int threshold, int flat, int* sums,
                       unsigned low, unsigned high) {
    const int w1 = edge[-4 * pitch];
    const int w2 = edge[-3 * pitch];
    const int w3 = edge[-2 * pitch];
    const int w4 = edge[-1 * pitch];
    const int w5 = edge[0];
    const int w6 = edge[1 * pitch];
    const int w7 = edge[2 * pitch];
    const int w8 = edge[3 * pitch];
    const int leftSum = w1 + w2 + w3 + w4;
    const int rightSum = w5 + w6 + w7 + w8;
    int left = w1 * w1 + w2 * w2 + w3 * w3 + w4 * w4;
    int right = w5 * w5 + w6 * w6 + w7 * w7 + w8 * w8;
    left -= ((leftSum + 1) >> 1) * (leftSum >> 1);
    right -= ((rightSum + 1) >> 1) * (rightSum >> 1);
    sums[low] += left;
    sums[high] += right;
    if (!(left < flat && right < flat && w5 - w4 < threshold &&
          w4 - w5 < threshold)) {
        return false;
    }
    const int outerLeft = edge[-5 * pitch];
    const int outerRight = edge[4 * pitch];
    const int pl = Distance_802bec(outerLeft, w1) < threshold ? outerLeft
                                                              : w1;
    const int pr = Distance_802bec(outerRight, w8) < threshold ? outerRight
                                                               : w8;
    int acc = pl * 3 + w1 + w2 + w3 + w4 + 4;
    out[-4 * pitch] =
        static_cast<unsigned char>(((w1 + acc) * 2 - w4 + w5) >> 4);
    acc += w5 - pl;
    out[-3 * pitch] =
        static_cast<unsigned char>(((w2 + acc) * 2 - w5 + w6) >> 4);
    acc += w6 - pl;
    out[-2 * pitch] =
        static_cast<unsigned char>(((w3 + acc) * 2 - w6 + w7) >> 4);
    acc += w7 - pl;
    out[-1 * pitch] = static_cast<unsigned char>(
        ((acc + w4) * 2 - w7 - w1 + pl + w8) >> 4);
    acc += w8 - w1;
    out[0] = static_cast<unsigned char>(
        ((w5 + acc) * 2 - w8 - w2 + pr + w1) >> 4);
    acc += pr - w2;
    out[1 * pitch] =
        static_cast<unsigned char>(((w6 + acc) * 2 - w3 + w2) >> 4);
    acc += pr - w3;
    out[2 * pitch] =
        static_cast<unsigned char>(((w7 + acc) * 2 - w4 + w3) >> 4);
    acc += pr + w8;
    out[3 * pitch] = static_cast<unsigned char>((acc * 2 - w5 - w4) >> 4);
    return true;
}

int Flatness_802bec(int threshold) {
    return static_cast<int>(static_cast<unsigned>(threshold) *
                            static_cast<unsigned>(threshold) * 3u) >>
           5;
}

// The correction taken when a line is not flat: the step d from the int
// table at [context+0x38], indexed by (3 * (w5 - w4) - w6 + w3 + 4) >> 3
// (arithmetic shift), moves w4 up and w5 down through the clip table at
// 0x009C6C00 (signed indices, `mov dl,[ecx+edx+0x9c6c00]`).
void CorrectLine_802bec(void* context, const unsigned char* edge,
                        unsigned char* out, int pitch) {
    const int w3 = edge[-2 * pitch];
    const int w4 = edge[-1 * pitch];
    const int w5 = edge[0];
    const int w6 = edge[1 * pitch];
    const int* const steps = At<const int*>(context, 0x38);
    const int step = steps[((w5 - w4) * 3 - w6 + w3 + 4) >> 3];
    const unsigned char* const clip =
        ::nfs::video::Vp6SaturationCenter();
    out[-1 * pitch] = clip[w4 + step];
    out[0] = clip[w5 - step];
}

}  // namespace

// 0x00802BEC, 1924 bytes. The high-mode band filter stored at 0x009C6AB0,
// called like 0x0080200B. One pass over the blocks from `first` while below
// count + first (unsigned `jb` at 0x00803365). For each block, first the
// horizontal edge with the band above, column by column: the eight pixels
// from four rows above to three rows below are smoothed from `source` into
// `target` when flat (threshold of block + count, variances at block and
// block + count); otherwise the two pixels at the edge are corrected by the
// step table at [context+0x38] and the other six copied (0x00802FBE).
// Then, for every block but the first, the vertical edge on its left in
// the band above, in place in `target` eight rows up: threshold of the
// block, variances at block - 1 and block, smoothing or the same
// correction. After the first block the index and every cursor are
// advanced twice (0x00803072 and again at 0x00803337), so block first + 1
// is passed over entirely; this is kept. Cdecl, seven stack words, bare
// `ret`.
void Vp6FrameFilters::FilterBandHigh(void* context, const unsigned char* source,
                       unsigned char* target, int stride, unsigned count,
                       unsigned first, const int* thresholds) {
    const unsigned end = count + first;
    unsigned block = first;
    while (block < end) {
        const unsigned offset = (block - first) * 8u;
        const int* quant = At<const int*>(context, 0x24);
        int threshold = thresholds[quant[block + count]];
        int flat = Flatness_802bec(threshold);
        const unsigned char* in = source + offset;
        unsigned char* out = target + offset;
        for (int column = 8; column != 0; --column) {
            if (!SmoothLine_802bec(in, out, stride, threshold, flat,
                                   At<int*>(context, 0x28), block,
                                   block + count)) {
                CorrectLine_802bec(context, in, out, stride);
                out[-4 * stride] = in[-4 * stride];
                out[-3 * stride] = in[-3 * stride];
                out[-2 * stride] = in[-2 * stride];
                out[1 * stride] = in[1 * stride];
                out[2 * stride] = in[2 * stride];
                out[3 * stride] = in[3 * stride];
            }
            ++in;
            ++out;
        }
        if (block == first) {
            ++block;
        } else {
            quant = At<const int*>(context, 0x24);
            threshold = thresholds[quant[block]];
            flat = Flatness_802bec(threshold);
            unsigned char* row = target - stride * 8 + offset;
            for (int line = 8; line != 0; --line) {
                if (!SmoothLine_802bec(row, row, 1, threshold, flat,
                                       At<int*>(context, 0x28), block - 1u,
                                       block)) {
                    CorrectLine_802bec(context, row, row, 1);
                }
                row += stride;
            }
        }
        ++block;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00802bec, nfs::video::Vp6FrameFilters::FilterBandHigh);
NFS_DIAGNOSTIC_CODE(0x00802bec, nfs::video::Vp6FrameFilters::FilterBandHigh);
