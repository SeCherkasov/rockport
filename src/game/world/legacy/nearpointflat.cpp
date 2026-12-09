#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

// NearPointFlat, zWorld2.obj.

namespace nfs::world {
// 0x00763F80, 109 bytes. The flat twin of 0x00763E80: the parameter takes
// only the z and x terms (z first), times the scale; the wide value is
// clamped from above against 1.0 (mask 0x5, `jp` at 0x00763FB0: not-less
// and unordered take 1.0) and the rounded slot (`fst` at 0x00763FA1) from
// below against 0.0 (mask 0x41, `je` at 0x00763FC5). Only out x and z are
// written; y is left alone. Cdecl, bare `ret`; eax is left on out.
float* NearPointFlat_763f80(const float* point, const float* origin,
                            float scale, const float* direction,
                            float* out) {
    long double dot = (static_cast<long double>(point[2]) - origin[2]) *
                      direction[2];
    dot += (static_cast<long double>(point[0]) - origin[0]) * direction[0];
    const long double wide = dot * scale;
    volatile float slot = static_cast<float>(wide);
    long double t;
    if (!(wide < 1.0L)) {
        t = 1.0L;
    } else {
        const float rounded = slot;
        t = rounded > 0.0f ? static_cast<long double>(rounded) : 0.0L;
    }
    out[0] = static_cast<float>(t * direction[0] + origin[0]);
    out[2] = static_cast<float>(t * direction[2] + origin[2]);
    return out;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00763f80, nfs::world::NearPointFlat_763f80);
NFS_DIAGNOSTIC_CODE(0x00763f80, nfs::world::NearPointFlat_763f80);
