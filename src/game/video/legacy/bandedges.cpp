#include "game/video/vp6/vp6_saturation_table.h"
#include "game/video/vp6/vp6_frame_filters.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// FilterBandEdges, EA library unit 16.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Absolute difference in the form the original takes it: `a - b` when that
// is above zero, `b - a` otherwise.
inline int Distance_8029a5(int a, int b) {
    const int difference = a - b;
    return difference > 0 ? difference : b - a;
}

// One row of ten pixels across a vertical block edge: e0..e9 at in[-5]
// through in[4], the edge pixel being e5. The activity of each half (sum of
// |e[i] - e[i-1]| for i = 1..4, and of |e[i] - e[i+1]| for i = 5..8) is
// compared with `limit`; no sums are kept. When both are below it and
// |e5 - e4| is below the threshold, e1..e8 are smoothed into out[-4..3]
// (eight-tap running sum, >> 3); otherwise e4 and e5 are moved by the step
// table at [context+0x38] through the clip table at 0x009C6C00. Every read
// comes first.
void FilterRow_8029a5(void* context, const unsigned char* in,
                      unsigned char* out, int threshold, int limit) {
    int e[10];
    for (int i = 0; i < 10; ++i) {
        e[i] = in[i - 5];
    }
    int left = 0;
    int right = 0;
    for (unsigned i = 1; i <= 4; ++i) {
        left += Distance_8029a5(e[i], e[i - 1]);
    }
    for (unsigned i = 5; i <= 8; ++i) {
        right += Distance_8029a5(e[i], e[i + 1]);
    }
    if (left < limit && right < limit && e[5] - e[4] < threshold &&
        e[4] - e[5] < threshold) {
        int acc = e[0] * 3 + e[1] + e[2] + e[3] + e[4] + 4;
        out[-4] = static_cast<unsigned char>((acc + e[1]) >> 3);
        acc += e[5] - e[0];
        out[-3] = static_cast<unsigned char>((acc + e[2]) >> 3);
        acc += e[6] - e[0];
        out[-2] = static_cast<unsigned char>((acc + e[3]) >> 3);
        acc += e[7] - e[0];
        out[-1] = static_cast<unsigned char>((acc + e[4]) >> 3);
        acc += e[8] - e[1];
        out[0] = static_cast<unsigned char>((acc + e[5]) >> 3);
        acc += e[9] - e[2];
        out[1] = static_cast<unsigned char>((acc + e[6]) >> 3);
        acc += e[9] - e[3];
        out[2] = static_cast<unsigned char>((acc + e[7]) >> 3);
        out[3] = static_cast<unsigned char>((acc - e[4] + e[9] + e[8]) >> 3);
        return;
    }
    const int* const steps = At<const int*>(context, 0x38);
    const int step = steps[((e[5] - e[4]) * 3 - e[6] + e[3] + 4) >> 3];
    const unsigned char* const clip =
        ::nfs::video::Vp6SaturationCenter();
    out[-1] = clip[e[4] + step];
    out[0] = clip[e[5] - step];
}

}  // namespace

// 0x008029A5, 583 bytes. The direct edge filter of the last band, called by
// 0x00803B27 with the seven words of the band filters (context, source,
// target, stride, count, first, thresholds): one threshold for the band,
// thresholds[[context+0x0C]], and the limit threshold * threshold * 3 >> 5
// (`sar` at 0x008029D6). For the count - 1 vertical edges between the
// band's blocks (none when first is not below count + first - 1, unsigned
// `jae` at 0x008029C7), eight rows each, the row across the edge is read
// from `source` and written to `target`. The block indices take no part.
// Cdecl, seven stack words, bare `ret`.
void Vp6FrameFilters::FilterPredictionBandEdges(void* context, const unsigned char* source,
                            unsigned char* target, int stride,
                            unsigned count, unsigned first,
                            const int* thresholds) {
    const int threshold = thresholds[At<int>(context, 0xc)];
    const unsigned end = count + first - 1u;
    if (first >= end) {
        return;
    }
    const int limit = static_cast<int>(static_cast<unsigned>(threshold) *
                                       static_cast<unsigned>(threshold) *
                                       3u) >>
                      5;
    const unsigned char* column = source + 8;
    unsigned char* output = target + 8;
    for (unsigned edges = end - first; edges != 0; --edges) {
        const unsigned char* in = column;
        unsigned char* out = output;
        for (int row = 8; row != 0; --row) {
            FilterRow_8029a5(context, in, out, threshold, limit);
            in += stride;
            out += stride;
        }
        column += 8;
        output += 8;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008029a5, nfs::video::Vp6FrameFilters::FilterPredictionBandEdges);
NFS_DIAGNOSTIC_CODE(0x008029a5, nfs::video::Vp6FrameFilters::FilterPredictionBandEdges);
