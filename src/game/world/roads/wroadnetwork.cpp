#include "game/ai/navigation/wroadsegment.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_spline_sampling.h"
#include "game/world/roads/road_segment_geometry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/roads/roadspline.h"
#include "game/math/legacy/linepoint.h"
#include "game/attrib/legacy/uspline.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL Construct_5d5ed0(void* self);;
using Construct_5d5ed0Fn = void* NFS_THISCALL(void* self);;
}  // namespace nfs::stl

namespace nfs::math {
bool SegmentsCrossXY(const void* firstStart, const void* firstEnd, const void* secondStart, const void* secondEnd);;
using SegmentsCrossXYFn = bool(const void* firstStart, const void* firstEnd, const void* secondStart, const void* secondEnd);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib
namespace nfs::memory {
}  // namespace nfs::memory
namespace nfs::world {
}  // namespace nfs::world



// WRoadNetwork, zWorld2.obj.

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

// 765770: two original stack words, incoming ECX unused, RET8.
__attribute__((naked)) void NFS_STDCALL BuildSegmentSpline_765770(
    [[maybe_unused]] void* segment, [[maybe_unused]] void* spline) {
    asm volatile("jmp %P[build]" : : [build] "i"(&RoadSegmentGeometry::BuildSpline));
}

}  // namespace nfs::world

// zWorld2.obj: whether a road segment crosses a barrier line.

namespace nfs::world {
namespace {

}  // namespace

// 76D7A0: two original stack words, AL result, RET8.
__attribute__((naked)) bool NFS_THISCALL SegmentCrossesBarrier_76d7a0(
    [[maybe_unused]] void* self, [[maybe_unused]] void* segment,
    [[maybe_unused]] const float* barrier) {
    asm volatile("jmp %P[crosses]" : : [crosses] "i"(&RoadSegmentGeometry::CrossesBarrier));
}

}  // namespace nfs::world

// zWorld2.obj: a point on a road segment's curve.

namespace nfs::world {

// 76E0D0: five original stack words, EAX=late output, RET20.
__attribute__((naked)) float* NFS_STDCALL EvaluateSegmentCurve_76e0d0(
    [[maybe_unused]] const float* start, [[maybe_unused]] const float* end,
    [[maybe_unused]] void* segment, [[maybe_unused]] float amount,
    [[maybe_unused]] float* output) {
    asm volatile("jmp %P[evaluate]" : : [evaluate] "i"(&RoadSplineSampling::EvaluateCurve));
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00773FB0, 30 bytes. The index becomes the 0x16-byte segment of the
// table pointed to by 0x009B38C0 and the tail jump to 0x0076DDA0 (stdcall,
// `ret 0x8`; the ecx the original loads there is overwritten before any
// read) answers with the output pointer. stdcall, `ret 0x8` by the callee.

float* NFS_STDCALL Forward_773fb0(int index, float* out) {
    unsigned char* const table = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments);
    return ai::WRoadSegment::ForwardDirection(
        reinterpret_cast<const ai::WRoadSegment*>(
            table + static_cast<unsigned>(index) * 0x16u),
        out);
}

}  // namespace nfs::world

namespace nfs::world {

// 77B810: four original stack words, no consumed scalar result, RET16.
__attribute__((naked)) void NFS_STDCALL PointAndVector_77b810(
    [[maybe_unused]] void* segment, [[maybe_unused]] float amount,
    [[maybe_unused]] float* point, [[maybe_unused]] float* direction) {
    asm volatile("jmp %P[sample]" : : [sample] "i"(&RoadSplineSampling::SamplePointAndTangent));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00765770, nfs::world::BuildSegmentSpline_765770);
NFS_DIAGNOSTIC_CODE(0x00765770, nfs::world::BuildSegmentSpline_765770);
NFS_BIND_CODE(0x0076d7a0, nfs::world::SegmentCrossesBarrier_76d7a0);
NFS_DIAGNOSTIC_CODE(0x0076d7a0, nfs::world::SegmentCrossesBarrier_76d7a0);
NFS_BIND_CODE(0x0076e0d0, nfs::world::EvaluateSegmentCurve_76e0d0);
NFS_DIAGNOSTIC_CODE(0x0076e0d0, nfs::world::EvaluateSegmentCurve_76e0d0);
NFS_BIND_CODE(0x00773fb0, nfs::world::Forward_773fb0);
NFS_DIAGNOSTIC_CODE(0x00773fb0, nfs::world::Forward_773fb0);
NFS_BIND_CODE(0x0077b810, nfs::world::PointAndVector_77b810);
NFS_DIAGNOSTIC_CODE(0x0077b810, nfs::world::PointAndVector_77b810);
