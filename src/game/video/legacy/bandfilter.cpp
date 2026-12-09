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

// Absolute difference in the form the original takes it: `a - b` when that
// is above zero, `b - a` otherwise.
inline int Distance_803370(int a, int b) {
    const int difference = a - b;
    return difference > 0 ? difference : b - a;
}

// Activity is added to the sums clamped to 255 (`jg` at 0x00803570).
inline int Clamp_803370(int activity) {
    return activity > 0xff ? 0xff : activity;
}

// One line of ten pixels across a block edge: e0..e9 at edge[-5 * pitch]
// through edge[4 * pitch], the edge pixel being e5. The activity of each
// half (sum of |e[i] - e[i-1]| for i = 1..4, and of |e[i] - e[i+1]| for
// i = 5..8) goes, clamped to 255, to sums[low] and sums[high]. When both are
// below `limit` and |e5 - e4| below the threshold, e1..e8 are smoothed into
// `out` at the same offsets (eight-tap running sum, >> 3); otherwise e4 and
// e5 are moved by the step table at [context+0x38] through the clip table
// at 0x009C6C00, and the answer is false with only those two written. Every
// read comes first, so `out` may be `edge`.
bool FilterLine_803370(void* context, const unsigned char* edge,
                       unsigned char* out, int pitch, int threshold,
                       int limit, int* sums, unsigned low, unsigned high) {
    const int e0 = edge[-5 * pitch];
    const int e1 = edge[-4 * pitch];
    const int e2 = edge[-3 * pitch];
    const int e3 = edge[-2 * pitch];
    const int e4 = edge[-1 * pitch];
    const int e5 = edge[0];
    const int e6 = edge[1 * pitch];
    const int e7 = edge[2 * pitch];
    const int e8 = edge[3 * pitch];
    const int e9 = edge[4 * pitch];
    const int left = Distance_803370(e1, e0) + Distance_803370(e2, e1) +
                     Distance_803370(e3, e2) + Distance_803370(e4, e3);
    const int right = Distance_803370(e5, e6) + Distance_803370(e6, e7) +
                      Distance_803370(e7, e8) + Distance_803370(e8, e9);
    sums[low] += Clamp_803370(left);
    sums[high] += Clamp_803370(right);
    if (left < limit && right < limit && e5 - e4 < threshold &&
        e4 - e5 < threshold) {
        int acc = e0 * 3 + e1 + e2 + e3 + e4 + 4;
        out[-4 * pitch] = static_cast<unsigned char>((acc + e1) >> 3);
        acc += e5 - e0;
        out[-3 * pitch] = static_cast<unsigned char>((acc + e2) >> 3);
        acc += e6 - e0;
        out[-2 * pitch] = static_cast<unsigned char>((acc + e3) >> 3);
        acc += e7 - e0;
        out[-1 * pitch] = static_cast<unsigned char>((acc + e4) >> 3);
        acc += e8 - e1;
        out[0] = static_cast<unsigned char>((acc + e5) >> 3);
        acc += e9 - e2;
        out[1 * pitch] = static_cast<unsigned char>((acc + e6) >> 3);
        acc += e9 - e3;
        out[2 * pitch] = static_cast<unsigned char>((acc + e7) >> 3);
        out[3 * pitch] =
            static_cast<unsigned char>((acc - e4 + e9 + e8) >> 3);
        return true;
    }
    const int* const steps = At<const int*>(context, 0x38);
    const int step = steps[((e5 - e4) * 3 - e6 + e3 + 4) >> 3];
    const unsigned char* const clip =
        ::nfs::video::Vp6SaturationCenter();
    out[-1 * pitch] = clip[e4 + step];
    out[0] = clip[e5 - step];
    return false;
}

}  // namespace

// 0x00803370, 1581 bytes. A band filter of the same family as 0x0080200B,
// stored at 0x009C6AD0 (0x00801BE1) and called with the same seven stack
// words (context, source, target, stride, count, first, thresholds). One
// threshold for the whole band, thresholds[[context+0x0C]] (0x00803386),
// and the flatness limit is threshold * 3 >> 2 (arithmetic, 0x008033B2);
// the test is on summed neighbour differences instead of variances. Blocks
// run from `first` while below count + first (unsigned `jb` at
// 0x00803992). For each block, column by column, the horizontal edge with
// the band above is filtered from `source` into `target` (activity at
// block and block + count); where not flat, the six pixels other than the
// two corrected ones are copied from `source` (0x008036DC). Then, for every
// block but the first, the vertical edge on its left in the band above is
// filtered in place in `target` eight rows up, row by row (activity at
// block - 1 and block). Cdecl, seven stack words, bare `ret`.
void Vp6FrameFilters::FilterPredictionBand(void* context, const unsigned char* source,
                       unsigned char* target, int stride, unsigned count,
                       unsigned first, const int* thresholds) {
    const int threshold = thresholds[At<int>(context, 0xc)];
    const unsigned end = count + first;
    if (first >= end) {
        return;
    }
    const int limit =
        static_cast<int>(static_cast<unsigned>(threshold) * 3u) >> 2;
    for (unsigned block = first; block < end; ++block) {
        const unsigned offset = (block - first) * 8u;
        const unsigned char* in = source + offset;
        unsigned char* out = target + offset;
        for (int column = 8; column != 0; --column) {
            if (!FilterLine_803370(context, in, out, stride, threshold,
                                   limit, At<int*>(context, 0x28), block,
                                   block + count)) {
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
        if (block != first) {
            unsigned char* row = target - stride * 8 + offset;
            for (int line = 8; line != 0; --line) {
                FilterLine_803370(context, row, row, 1, threshold, limit,
                                  At<int*>(context, 0x28), block - 1u,
                                  block);
                row += stride;
            }
        }
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00803370, nfs::video::Vp6FrameFilters::FilterPredictionBand);
NFS_DIAGNOSTIC_CODE(0x00803370, nfs::video::Vp6FrameFilters::FilterPredictionBand);
