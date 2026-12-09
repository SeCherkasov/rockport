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



// CurveStep, zWorld2.obj.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007741C0, 64 bytes. Curve point of a road segment: its two 16-bit
// node numbers at +0x0 and +0x2 pick 32-byte nodes of the table held at
// 0x009B38BC, which go with the segment, the parameter and the output to
// WRoadNetwork::GetSegmentCurveStep (0x0076E0D0, stdcall, `ret 0x14`).
// Stdcall, `ret 0xC`, EAX is position. The float parameter is forwarded
// as a raw word, without an x87 load/store in this wrapper.
using Curve7741c0Fn = float* NFS_STDCALL(const float* from, const float* to,
                                       void* segment, float t,
                                       float* position);

float* NFS_STDCALL CurveStep_7741c0(const unsigned short* segment, unsigned amountBits,
                                  float* position) {
    unsigned char* const nodes = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().nodes);
    return ::nfs::Named<Curve7741c0Fn>(&EvaluateSegmentCurve_76e0d0)(
        reinterpret_cast<const float*>(nodes + (static_cast<unsigned>(segment[0]) << 5)),
        reinterpret_cast<const float*>(nodes + (static_cast<unsigned>(segment[1]) << 5)),
        const_cast<unsigned short*>(segment), __builtin_bit_cast(float, amountBits),
        position);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007741c0, nfs::world::CurveStep_7741c0);
NFS_DIAGNOSTIC_CODE(0x007741c0, nfs::world::CurveStep_7741c0);
