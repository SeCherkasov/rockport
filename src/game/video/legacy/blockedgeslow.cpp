#include "game/video/vp6/vp6_frame_filters.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// FilterBlockEdges, EA library unit 15.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Absolute difference in the form the original takes it: `b - a` when that
// is above zero, `a - b` otherwise.
inline int Distance_801d44(int a, int b) {
    const int difference = b - a;
    return difference > 0 ? difference : a - b;
}

}  // namespace

// 0x00801D44, 711 bytes. Smooths the vertical edges between horizontally
// neighbouring 8x8 blocks of one block row, eight pixel rows each. Blocks
// run from `first` while below count + first - 1 (unsigned, `jae` at
// 0x00801D5C, `jb` at 0x00802000), so the last block has no right edge.
// For block b the threshold is thresholds[q] with q the int at
// [[context+0x24] + (b + 1) * 4] (0x00801D86), and the flatness limit is
// threshold^2 * 3 >> 5. Per row the eight pixels v1..v8 at source[4..11]
// give two variances (sum of squares less ((s + 1) >> 1) * (s >> 1),
// arithmetic shifts at 0x00801E3E) that are added to the ints at
// [[context+0x28] + b * 4] and + (b + 1) * 4 on every row. When both are
// below the limit and |v5 - v4| is below the threshold, eight filtered
// pixels go to target[4..11]; the padding pixel on each side is the outer
// one (source[3] / source[12]) when it is within the threshold of its
// neighbour, else the neighbour itself. Called from 0x0080399D with
// (context, source, target, stride, count, first, thresholds). Cdecl, seven
// stack words, bare `ret`.
void Vp6FrameFilters::FilterBlockEdgesLow(void* context, const unsigned char* source,
                             unsigned char* target, int stride,
                             unsigned count, unsigned first,
                             const int* thresholds) {
    const unsigned last = count + first - 1u;
    for (unsigned block = first; block < last; ++block) {
        const int* const quant = At<const int*>(context, 0x24);
        const int threshold = thresholds[quant[block + 1u]];
        const int flat = static_cast<int>(static_cast<unsigned>(threshold) *
                                          static_cast<unsigned>(threshold) *
                                          3u) >>
                         5;
        const unsigned char* in = source + (block - first) * 8u;
        unsigned char* out = target + (block - first) * 8u;
        for (int line = 8; line != 0; --line) {
            const int v1 = in[4];
            const int v2 = in[5];
            const int v3 = in[6];
            const int v4 = in[7];
            const int v5 = in[8];
            const int v6 = in[9];
            const int v7 = in[10];
            const int v8 = in[11];
            const int leftSum = v1 + v2 + v3 + v4;
            const int rightSum = v5 + v6 + v7 + v8;
            int left = v1 * v1 + v2 * v2 + v3 * v3 + v4 * v4;
            int right = v5 * v5 + v6 * v6 + v7 * v7 + v8 * v8;
            left -= ((leftSum + 1) >> 1) * (leftSum >> 1);
            right -= ((rightSum + 1) >> 1) * (rightSum >> 1);
            int* const sums = At<int*>(context, 0x28);
            sums[block] += left;
            sums[block + 1u] += right;
            if (left < flat && right < flat && v5 - v4 < threshold &&
                v4 - v5 < threshold) {
                const int pl = Distance_801d44(in[3], in[4]) < threshold
                                   ? in[3]
                                   : in[4];
                const int pr = Distance_801d44(in[12], in[11]) < threshold
                                   ? in[12]
                                   : in[11];
                int acc = pl * 3 + v1 + v2 + v3 + v4 + 4;
                out[4] = static_cast<unsigned char>(
                    ((v1 + acc) * 2 - v4 + v5) >> 4);
                acc += v5 - pl;
                out[5] = static_cast<unsigned char>(
                    ((v2 + acc) * 2 - v5 + v6) >> 4);
                acc += v6 - pl;
                out[6] = static_cast<unsigned char>(
                    ((v3 + acc) * 2 - v6 + v7) >> 4);
                acc += v7 - pl;
                out[7] = static_cast<unsigned char>(
                    ((acc + v4) * 2 - v7 - v1 + pl + v8) >> 4);
                acc += v8 - v1;
                out[8] = static_cast<unsigned char>(
                    ((v5 + acc) * 2 - v8 - v2 + pr + v1) >> 4);
                acc += pr - v2;
                out[9] = static_cast<unsigned char>(
                    ((v6 + acc) * 2 - v3 + v2) >> 4);
                acc += pr - v3;
                out[10] = static_cast<unsigned char>(
                    ((v7 + acc) * 2 - v4 + v3) >> 4);
                acc += pr + v8;
                out[11] = static_cast<unsigned char>(
                    (acc * 2 - v5 - v4) >> 4);
            }
            in += stride;
            out += stride;
        }
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00801d44, nfs::video::Vp6FrameFilters::FilterBlockEdgesLow);
NFS_DIAGNOSTIC_CODE(0x00801d44, nfs::video::Vp6FrameFilters::FilterBlockEdgesLow);
