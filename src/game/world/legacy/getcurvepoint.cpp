#include "core/field.h"
#include "game/world/roads/road_network_publication.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/roads/roadspline.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// GetCurvePoint, zWorld2.obj.

namespace nfs::world {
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

// 0x0077B990, 76 bytes. Point on road segment `index` (22-byte records at
// [0x009B38C0], its two node numbers the words +0x0/+0x2 into the 32-byte
// nodes at [0x009B38BC]) at the second word, written to the third
// (0x0076E0D0, stdcall, `ret 0x14`, answers its fifth). Stdcall,
// `ret 0xc`.
using Point77b990CurveFn = float* NFS_STDCALL(const float* start,
                                              const float* end,
                                              void* segment,
                                              float t, float* out);

float* NFS_STDCALL GetCurvePoint_77b990(unsigned index, unsigned t,
                                        float* out) {
    unsigned char* const segment =
        reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments) + index * 0x16;
    unsigned char* const nodes = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes);
    return ::nfs::Named<Point77b990CurveFn>(&EvaluateSegmentCurve_76e0d0)(
        reinterpret_cast<const float*>(nodes + At<unsigned short>(segment, 0x0) * 32u),
        reinterpret_cast<const float*>(nodes + At<unsigned short>(segment, 0x2) * 32u),
        segment, __builtin_bit_cast(float, t), out);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0077b990, nfs::world::GetCurvePoint_77b990);
NFS_DIAGNOSTIC_CODE(0x0077b990, nfs::world::GetCurvePoint_77b990);
