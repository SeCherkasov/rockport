#include "game/video/vp6/vp6_saturation_table.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// FilterEdge, EA library unit 16.

namespace nfs::video {
// 0x00803ED8, 81 bytes. Smooths one block edge over eight lines: with
// p1,p0,q0,q1 the bytes +0..+3 of a line, the step table (fourth
// argument, int words) is read at ((q0 - p0) * 3 - q1 + p1 + 4) >> 3
// (arithmetic shift), and p0/q0 become the clamp table 0x009C6C00 at
// p0 + step and q0 - step. Lines advance by the third argument; the first
// word is not read. cdecl, `ret`.
void FilterEdge_803ed8(unsigned /*unused*/, unsigned char* line,
                       int stride, const int* steps) {
    const unsigned char* const clamp =
        ::nfs::video::Vp6SaturationCenter();
    for (unsigned count = 8u; count != 0u; --count) {
        const int q0 = line[2];
        const int p0 = line[1];
        const int q1 = line[3];
        const int p1 = line[0];
        const int step = steps[((q0 - p0) * 3 - q1 + p1 + 4) >> 3];
        line[1] = clamp[p0 + step];
        line[2] = clamp[q0 - step];
        line += stride;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00803ed8, nfs::video::FilterEdge_803ed8);
NFS_DIAGNOSTIC_CODE(0x00803ed8, nfs::video::FilterEdge_803ed8);
